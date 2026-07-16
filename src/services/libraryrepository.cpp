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
        if (track.isValid())
            data.tracks.push_back(track);
    }
    for (const QJsonValue &value : root.value("roots").toArray())
        data.roots.push_back(value.toString());

    const QJsonObject playlists = root.value("playlists").toObject();
    for (auto it = playlists.constBegin(); it != playlists.constEnd(); ++it) {
        QStringList paths;
        for (const QJsonValue &value : it.value().toArray())
            paths.push_back(value.toString());
        data.customPlaylists.insert(it.key(), paths);
    }

    const QJsonObject offsets = root.value("lyricOffsets").toObject();
    for (auto it = offsets.constBegin(); it != offsets.constEnd(); ++it)
        data.lyricOffsets.insert(it.key(), static_cast<qint64>(it.value().toDouble()));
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
            audioTracks.push_back(Track::fromPath(path));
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
            standaloneVideos.push_back(Track::fromPath(videoPath));
    }

    QVector<Track> result = audioTracks;
    result += standaloneVideos;
    std::sort(result.begin(), result.end(), [](const Track &a, const Track &b) {
        return a.displayTitle().localeAwareCompare(b.displayTitle()) < 0;
    });
    return result;
}
