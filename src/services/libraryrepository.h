#pragma once

#include "model/track.h"

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVector>

struct LibraryData
{
    QVector<Track> tracks;
    QStringList roots;
    QHash<QString, QStringList> customPlaylists;
    QHash<QString, qint64> lyricOffsets;
};

class LibraryRepository : public QObject
{
    Q_OBJECT
public:
    explicit LibraryRepository(QObject *parent = nullptr);

    LibraryData load(QString *error = nullptr) const;
    bool save(const LibraryData &data, QString *error = nullptr) const;
    QString storagePath() const;

    static QVector<Track> scanDirectory(const QString &directory);
    static bool isSupportedMedia(const QString &filePath);
};

