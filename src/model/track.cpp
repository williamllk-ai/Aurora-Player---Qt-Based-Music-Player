#include "model/track.h"

#include <QFileInfo>
#include <QJsonValue>
#include <QSet>

QString Track::displayTitle() const
{
    if (!title.trimmed().isEmpty())
        return title.trimmed();
    return QFileInfo(path).completeBaseName();
}

QString Track::displaySubtitle() const
{
    QStringList parts;
    if (!artist.trimmed().isEmpty())
        parts << artist.trimmed();
    if (!album.trimmed().isEmpty())
        parts << album.trimmed();
    return parts.join(" - ");
}

bool Track::isValid() const
{
    return !path.isEmpty();
}

bool Track::hasPairedVideo() const
{
    return !video && !mvPath.trimmed().isEmpty();
}

QJsonObject Track::toJson() const
{
    return {
        {"path", path},
        {"title", title},
        {"artist", artist},
        {"album", album},
        {"mvPath", mvPath},
        {"durationMs", static_cast<double>(durationMs)},
        {"video", video}
    };
}

Track Track::fromJson(const QJsonObject &object)
{
    Track track;
    track.path = object.value("path").toString();
    track.title = object.value("title").toString();
    track.artist = object.value("artist").toString();
    track.album = object.value("album").toString();
    track.mvPath = object.value("mvPath").toString();
    track.durationMs = static_cast<qint64>(object.value("durationMs").toDouble());
    track.video = object.value("video").toBool(false);
    return track;
}

Track Track::fromPath(const QString &filePath)
{
    static const QSet<QString> videoExtensions = {"mp4", "mkv", "mov", "m4v", "webm"};
    QFileInfo info(filePath);
    Track track;
    track.path = info.absoluteFilePath();
    track.title = info.completeBaseName();
    track.video = videoExtensions.contains(info.suffix().toLower());
    return track;
}
