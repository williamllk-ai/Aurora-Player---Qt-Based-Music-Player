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
    qint64 durationMs = 0;
    bool video = false;

    QString displayTitle() const;
    QString displaySubtitle() const;
    bool isValid() const;

    QJsonObject toJson() const;
    static Track fromJson(const QJsonObject &object);
    static Track fromPath(const QString &filePath);
};

