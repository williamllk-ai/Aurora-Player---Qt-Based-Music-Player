#include "services/libraryrepository.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>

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
    root.insert("schemaVersion", 1);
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
    static const QSet<QString> extensions = {
        "mp3", "flac", "wav", "m4a", "aac", "ogg", "opus", "wma",
        "mp4", "mkv", "mov", "m4v", "webm"
    };
    return extensions.contains(QFileInfo(filePath).suffix().toLower());
}

QVector<Track> LibraryRepository::scanDirectory(const QString &directory)
{
    QVector<Track> result;
    QDirIterator iterator(directory, QDir::Files | QDir::Readable | QDir::NoSymLinks,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString path = iterator.next();
        if (isSupportedMedia(path))
            result.push_back(Track::fromPath(path));
    }
    std::sort(result.begin(), result.end(), [](const Track &a, const Track &b) {
        return a.displayTitle().localeAwareCompare(b.displayTitle()) < 0;
    });
    return result;
}
