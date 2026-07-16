#pragma once

#include <QString>
#include <QVector>

struct LyricLine
{
    qint64 timeMs = 0;
    QString text;
    QString translation;

    bool isBilingual() const { return !translation.trimmed().isEmpty(); }
};

class LyricsDocument
{
public:
    QVector<LyricLine> lines;
    QString title;
    QString artist;
    qint64 fileOffsetMs = 0;

    bool isEmpty() const;
    int lineIndexAt(qint64 playbackMs, qint64 userOffsetMs = 0) const;
    qint64 effectiveTime(int index, qint64 userOffsetMs = 0) const;
};

class LrcParser
{
public:
    static LyricsDocument parseText(const QString &text);
    static LyricsDocument parseFile(const QString &path, QString *error = nullptr);
    static QString matchingLrcPath(const QString &mediaPath);
};
