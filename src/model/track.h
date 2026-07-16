#pragma once

#include <QJsonObject>
#include <QString>

class Track
{
public:
    QString path;
    QString title;
    QString artist;
    QString album;
    QString mvPath;
    qint64 durationMs = 0;
    bool video = false;

    QString displayTitle() const;
    QString displaySubtitle() const;
    bool hasPairedVideo() const;
    bool isValid() const;

    QJsonObject toJson() const;
    static Track fromJson(const QJsonObject &object);
    static Track fromPath(const QString &filePath);
};
