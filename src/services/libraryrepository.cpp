#include "services/libraryrepository.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>
#include <utility>

namespace {
const QSet<QString> &audioExtensions()
{
    static const QSet<QString> extensions = {
        "mp3", "flac", "wav", "m4a", "aac", "ogg", "opus", "wma"
    };
    return extensions;
}

const QSet<QString> &videoExtensions()
{
    static const QSet<QString> extensions = {
        "mp4", "mkv", "mov", "m4v", "webm"
    };
    return extensions;
}

bool isAudioFile(const QString &path)
{
    return audioExtensions().contains(QFileInfo(path).suffix().toLower());
}

bool isVideoFile(const QString &path)
{
    return videoExtensions().contains(QFileInfo(path).suffix().toLower());
}

bool isPackagedSampleRoot(const QString &path)
{
    const QFileInfo rootInfo(QDir::cleanPath(path));
    if (rootInfo.fileName().compare("Sample Music", Qt::CaseInsensitive) != 0)
        return false;
    return QFileInfo(rootInfo.absolutePath()).fileName()
        .startsWith("AuroraPlayer-Portable", Qt::CaseInsensitive);
}

bool isPackagedSampleTrack(const QString &path)
{
    const QFileInfo mediaInfo(path);
    return mediaInfo.completeBaseName().compare("Aurora Test Signal",
                                                 Qt::CaseInsensitive) == 0
        && mediaInfo.suffix().compare("wav", Qt::CaseInsensitive) == 0
        && isPackagedSampleRoot(mediaInfo.absolutePath());
}

QString normalizedStem(const QString &path, bool removeVideoSuffix)
{
    QString stem = QFileInfo(path).completeBaseName().toCaseFolded().normalized(QString::NormalizationForm_KC);
    stem.replace(QRegularExpression("[\\s._-]+"), " ");
    stem = stem.simplified();
    if (removeVideoSuffix) {
        static const QRegularExpression videoSuffix(
            R"(\s*(?:\(|\[)?(?:official\s*)?(?:music\s*)?(?:video|mv)(?:\)|\])?\s*$)",
            QRegularExpression::CaseInsensitiveOption);
        stem.remove(videoSuffix);
    }
    return stem.simplified();
}

QString pairingKey(const QString &path, bool removeVideoSuffix)
{
    const QFileInfo info(path);
    return info.absolutePath().toCaseFolded() + "\n" + normalizedStem(path, removeVideoSuffix);
}

quint32 syncSafeInteger(const char *bytes)
{
    return (static_cast<quint8>(bytes[0]) << 21)
         | (static_cast<quint8>(bytes[1]) << 14)
         | (static_cast<quint8>(bytes[2]) << 7)
         | static_cast<quint8>(bytes[3]);
}

quint32 bigEndianInteger(const char *bytes)
{
    return (static_cast<quint8>(bytes[0]) << 24)
         | (static_cast<quint8>(bytes[1]) << 16)
         | (static_cast<quint8>(bytes[2]) << 8)
         | static_cast<quint8>(bytes[3]);
}

QString cleanTagText(QString text)
{
    text.replace(QChar::Null, " / ");
    return text.simplified();
}

QString decodeUtf16(const QByteArray &bytes, bool defaultBigEndian)
{
    if (bytes.size() < 2)
        return {};
    bool bigEndian = defaultBigEndian;
    qsizetype offset = 0;
    const quint8 first = static_cast<quint8>(bytes.at(0));
    const quint8 second = static_cast<quint8>(bytes.at(1));
    if (first == 0xFE && second == 0xFF) {
        bigEndian = true;
        offset = 2;
    } else if (first == 0xFF && second == 0xFE) {
        bigEndian = false;
        offset = 2;
    }

    QString result;
    result.reserve((bytes.size() - offset) / 2);
    for (qsizetype index = offset; index + 1 < bytes.size(); index += 2) {
        const quint8 high = static_cast<quint8>(bytes.at(index));
        const quint8 low = static_cast<quint8>(bytes.at(index + 1));
        const ushort value = bigEndian ? static_cast<ushort>((high << 8) | low)
                                       : static_cast<ushort>((low << 8) | high);
        result.append(QChar(value));
    }
    return cleanTagText(result);
}

QString decodeId3Text(const QByteArray &payload)
{
    if (payload.isEmpty())
        return {};
    const quint8 encoding = static_cast<quint8>(payload.at(0));
    const QByteArray text = payload.mid(1);
    switch (encoding) {
    case 0:
        return cleanTagText(QString::fromLatin1(text));
    case 1:
        return decodeUtf16(text, false);
    case 2:
        return decodeUtf16(text, true);
    case 3:
        return cleanTagText(QString::fromUtf8(text));
    default:
        return {};
    }
}

void assignTextFrame(Track &track, const QByteArray &frameId, const QByteArray &payload)
{
    const QString value = decodeId3Text(payload);
    if (value.isEmpty())
        return;
    if (frameId == "TIT2" || frameId == "TT2")
        track.title = value;
    else if (frameId == "TPE1" || frameId == "TPE2"
             || frameId == "TP1" || frameId == "TP2") {
        if (track.artist.isEmpty())
            track.artist = value;
    } else if (frameId == "TALB" || frameId == "TAL") {
        track.album = value;
    }
}

void readId3v1(QFile &file, Track &track)
{
    if (file.size() < 128 || !file.seek(file.size() - 128))
        return;
    const QByteArray tag = file.read(128);
    if (tag.size() != 128 || tag.left(3) != "TAG")
        return;
    const auto field = [&tag](int offset, int length) {
        QByteArray value = tag.mid(offset, length);
        while (!value.isEmpty() && (value.endsWith('\0') || value.endsWith(' ')))
            value.chop(1);
        return QString::fromLatin1(value).trimmed();
    };
    if (track.title.isEmpty())
        track.title = field(3, 30);
    if (track.artist.isEmpty())
        track.artist = field(33, 30);
    if (track.album.isEmpty())
        track.album = field(63, 30);
}

void readMp3Metadata(const QString &path, Track &track)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QByteArray header = file.read(10);
    if (header.size() == 10 && header.left(3) == "ID3") {
        const int version = static_cast<quint8>(header.at(3));
        const quint8 flags = static_cast<quint8>(header.at(5));
        const quint32 declaredSize = syncSafeInteger(header.constData() + 6);
        const qsizetype tagSize = qMin<quint32>(declaredSize, 16U * 1024U * 1024U);
        QByteArray tag = file.read(tagSize);
        qsizetype offset = 0;
        if ((flags & 0x40) && tag.size() >= 4) {
            const quint32 extendedSize = version == 4
                ? syncSafeInteger(tag.constData())
                : bigEndianInteger(tag.constData()) + 4;
            offset = qMin<qsizetype>(extendedSize, tag.size());
        }

        while (offset < tag.size()) {
            QByteArray frameId;
            quint32 frameSize = 0;
            qsizetype headerSize = 0;
            if (version == 2) {
                if (offset + 6 > tag.size())
                    break;
                frameId = tag.mid(offset, 3);
                frameSize = (static_cast<quint8>(tag.at(offset + 3)) << 16)
                          | (static_cast<quint8>(tag.at(offset + 4)) << 8)
                          | static_cast<quint8>(tag.at(offset + 5));
                headerSize = 6;
            } else {
                if (offset + 10 > tag.size())
                    break;
                frameId = tag.mid(offset, 4);
                frameSize = version == 4
                    ? syncSafeInteger(tag.constData() + offset + 4)
                    : bigEndianInteger(tag.constData() + offset + 4);
                headerSize = 10;
            }
            if (frameId.trimmed().isEmpty() || frameSize == 0)
                break;
            const qsizetype payloadOffset = offset + headerSize;
            if (frameSize > static_cast<quint32>(tag.size() - payloadOffset))
                break;
            if (frameId.startsWith('T'))
                assignTextFrame(track, frameId, tag.mid(payloadOffset, frameSize));
            offset = payloadOffset + frameSize;
            if (!track.title.isEmpty() && !track.artist.isEmpty() && !track.album.isEmpty())
                break;
        }
    }
    readId3v1(file, track);
}

Track trackFromMediaPath(const QString &path)
{
    Track track = Track::fromPath(path);
    if (QFileInfo(path).suffix().compare("mp3", Qt::CaseInsensitive) == 0)
        readMp3Metadata(path, track);
    return track;
}
}

LibraryRepository::LibraryRepository(QObject *parent)
    : QObject(parent)
{
}

QString LibraryRepository::storagePath() const
{
    const QString overrideDirectory = qEnvironmentVariable("AURORA_DATA_DIR");
    const QString base = overrideDirectory.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        : overrideDirectory;
    return QDir(base).filePath("library.json");
}

LibraryData LibraryRepository::load(QString *error) const
{
    LibraryData data;
    bool removedPackagedSample = false;
    QFile file(storagePath());
    if (!file.exists())
        return data;
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return data;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error)
            *error = parseError.errorString();
        return data;
    }

    const QJsonObject root = document.object();
    for (const QJsonValue &value : root.value("tracks").toArray()) {
        const Track track = Track::fromJson(value.toObject());
        if (track.isValid() && !isPackagedSampleTrack(track.path))
            data.tracks.push_back(track);
        else if (isPackagedSampleTrack(track.path))
            removedPackagedSample = true;
    }
    for (const QJsonValue &value : root.value("roots").toArray()) {
        const QString path = value.toString();
        if (!isPackagedSampleRoot(path))
            data.roots.push_back(path);
        else
            removedPackagedSample = true;
    }

    const QJsonObject playlists = root.value("playlists").toObject();
    for (auto it = playlists.constBegin(); it != playlists.constEnd(); ++it) {
        QStringList paths;
        for (const QJsonValue &value : it.value().toArray()) {
            const QString path = value.toString();
            if (!isPackagedSampleTrack(path))
                paths.push_back(path);
            else
                removedPackagedSample = true;
        }
        data.customPlaylists.insert(it.key(), paths);
    }

    const QJsonObject offsets = root.value("lyricOffsets").toObject();
    for (auto it = offsets.constBegin(); it != offsets.constEnd(); ++it) {
        if (!isPackagedSampleTrack(it.key()))
            data.lyricOffsets.insert(it.key(), static_cast<qint64>(it.value().toDouble()));
        else
            removedPackagedSample = true;
    }
    if (removedPackagedSample) {
        // The in-memory migration must always take effect. Persist it when the
        // library is writable, but do not show an alarming startup warning for
        // a harmless best-effort cleanup (for example on a read-only copy).
        save(data);
    }
    return data;
}

bool LibraryRepository::save(const LibraryData &data, QString *error) const
{
    QJsonArray tracks;
    for (const Track &track : data.tracks)
        tracks.append(track.toJson());

    QJsonArray roots;
    for (const QString &path : data.roots)
        roots.append(path);

    QJsonObject playlists;
    for (auto it = data.customPlaylists.constBegin(); it != data.customPlaylists.constEnd(); ++it) {
        QJsonArray paths;
        for (const QString &path : it.value())
            paths.append(path);
        playlists.insert(it.key(), paths);
    }

    QJsonObject offsets;
    for (auto it = data.lyricOffsets.constBegin(); it != data.lyricOffsets.constEnd(); ++it)
        offsets.insert(it.key(), static_cast<double>(it.value()));

    QJsonObject root;
    root.insert("schemaVersion", 2);
    root.insert("tracks", tracks);
    root.insert("roots", roots);
    root.insert("playlists", playlists);
    root.insert("lyricOffsets", offsets);

    const QFileInfo info(storagePath());
    QDir().mkpath(info.absolutePath());
    QSaveFile file(storagePath());
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool LibraryRepository::isSupportedMedia(const QString &filePath)
{
    return isAudioFile(filePath) || isVideoFile(filePath);
}

QVector<Track> LibraryRepository::scanDirectory(const QString &directory)
{
    QVector<Track> audioTracks;
    QStringList videoPaths;
    QDirIterator iterator(directory, QDir::Files | QDir::Readable | QDir::NoSymLinks,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString path = iterator.next();
        if (isAudioFile(path))
            audioTracks.push_back(trackFromMediaPath(path));
        else if (isVideoFile(path))
            videoPaths.push_back(QFileInfo(path).absoluteFilePath());
    }

    QHash<QString, QVector<int>> audioByKey;
    for (int i = 0; i < audioTracks.size(); ++i)
        audioByKey[pairingKey(audioTracks.at(i).path, false)].push_back(i);

    QVector<Track> standaloneVideos;
    for (const QString &videoPath : std::as_const(videoPaths)) {
        QVector<int> matches = audioByKey.value(pairingKey(videoPath, false));
        if (matches.isEmpty())
            matches = audioByKey.value(pairingKey(videoPath, true));

        int selectedAudio = -1;
        for (int index : std::as_const(matches)) {
            if (audioTracks.at(index).mvPath.isEmpty()) {
                selectedAudio = index;
                break;
            }
        }
        if (selectedAudio >= 0)
            audioTracks[selectedAudio].mvPath = videoPath;
        else
            standaloneVideos.push_back(trackFromMediaPath(videoPath));
    }

    QVector<Track> result = audioTracks;
    result += standaloneVideos;
    std::sort(result.begin(), result.end(), [](const Track &a, const Track &b) {
        return a.displayTitle().localeAwareCompare(b.displayTitle()) < 0;
    });
    return result;
}
