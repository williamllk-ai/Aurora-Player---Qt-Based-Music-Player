#include "lyrics/lrcparser.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#include <QStringConverter>
#include <algorithm>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
QString decodeLegacyChinese(const QByteArray &bytes)
{
#ifdef Q_OS_WIN
    for (const UINT codePage : {54936U, 936U}) {
        const int size = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS,
                                             bytes.constData(), bytes.size(), nullptr, 0);
        if (size <= 0)
            continue;
        QString result(size, Qt::Uninitialized);
        const int written = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS,
                                                bytes.constData(), bytes.size(),
                                                reinterpret_cast<wchar_t *>(result.data()), size);
        if (written == size)
            return result;
    }
#endif
    QStringDecoder decoder("GB18030");
    return decoder.isValid() ? decoder.decode(bytes) : QString();
}

LyricLine makeLyricLine(qint64 time, const QString &content)
{
    LyricLine line;
    line.timeMs = time;
    const QString trimmed = content.trimmed();
    static const QRegularExpression bilingualSeparator(R"([\t \x{3000}]{2,})");
    const QRegularExpressionMatch separator = bilingualSeparator.match(trimmed);
    if (separator.hasMatch()) {
        line.text = trimmed.left(separator.capturedStart()).trimmed();
        line.translation = trimmed.mid(separator.capturedEnd()).trimmed();
    } else {
        line.text = trimmed;
    }
    if (line.text.isEmpty())
        line.text = "...";
    return line;
}
}

bool LyricsDocument::isEmpty() const
{
    return lines.isEmpty();
}

qint64 LyricsDocument::effectiveTime(int index, qint64 userOffsetMs) const
{
    if (index < 0 || index >= lines.size())
        return 0;
    return qMax<qint64>(0, lines.at(index).timeMs + fileOffsetMs + userOffsetMs);
}

int LyricsDocument::lineIndexAt(qint64 playbackMs, qint64 userOffsetMs) const
{
    if (lines.isEmpty())
        return -1;
    int low = 0;
    int high = lines.size() - 1;
    int result = -1;
    while (low <= high) {
        const int mid = low + (high - low) / 2;
        if (effectiveTime(mid, userOffsetMs) <= playbackMs) {
            result = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return result;
}

LyricsDocument LrcParser::parseText(const QString &text)
{
    LyricsDocument document;
    static const QRegularExpression timestamp(
        R"(\[(\d{1,3}):(\d{1,2})(?:[\.:](\d{1,3}))?\])");
    static const QRegularExpression metadata(R"(^\[([A-Za-z]+):(.*)\]\s*$)");

    const QStringList sourceLines = text.split(QRegularExpression("\\r?\\n"));
    for (const QString &sourceLine : sourceLines) {
        const QRegularExpressionMatch meta = metadata.match(sourceLine.trimmed());
        if (meta.hasMatch()) {
            const QString key = meta.captured(1).toLower();
            const QString value = meta.captured(2).trimmed();
            if (key == "ti")
                document.title = value;
            else if (key == "ar")
                document.artist = value;
            else if (key == "offset") {
                bool ok = false;
                const qint64 offset = value.toLongLong(&ok);
                if (ok)
                    document.fileOffsetMs = offset;
            }
            continue;
        }

        QVector<qint64> times;
        auto iterator = timestamp.globalMatch(sourceLine);
        int textStart = 0;
        while (iterator.hasNext()) {
            const QRegularExpressionMatch match = iterator.next();
            const int minutes = match.captured(1).toInt();
            const int seconds = match.captured(2).toInt();
            QString fraction = match.captured(3);
            int milliseconds = 0;
            if (fraction.size() == 1)
                milliseconds = fraction.toInt() * 100;
            else if (fraction.size() == 2)
                milliseconds = fraction.toInt() * 10;
            else if (fraction.size() >= 3)
                milliseconds = fraction.left(3).toInt();
            times.push_back((minutes * 60LL + seconds) * 1000LL + milliseconds);
            textStart = match.capturedEnd();
        }
        if (times.isEmpty())
            continue;
        const QString lyric = sourceLine.mid(textStart).trimmed();
        for (qint64 time : times)
            document.lines.push_back(makeLyricLine(time, lyric));
    }

    std::stable_sort(document.lines.begin(), document.lines.end(),
                     [](const LyricLine &a, const LyricLine &b) { return a.timeMs < b.timeMs; });

    QVector<LyricLine> merged;
    for (const LyricLine &line : document.lines) {
        if (!merged.isEmpty() && merged.last().timeMs == line.timeMs) {
            LyricLine &previous = merged.last();
            if (previous.translation.isEmpty())
                previous.translation = line.text;
            else
                previous.translation += " / " + line.text;
        } else {
            merged.push_back(line);
        }
    }
    document.lines = merged;
    return document;
}

LyricsDocument LrcParser::parseFile(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return {};
    }
    const QByteArray bytes = file.readAll();
    QStringDecoder utf8(QStringDecoder::Utf8);
    QString decoded = utf8.decode(bytes);
    if (utf8.hasError()) {
        decoded = decodeLegacyChinese(bytes);
        if (decoded.isEmpty() && error)
            *error = "Unable to decode lyrics as UTF-8 or GB18030";
    }
    if (!decoded.isEmpty() && decoded.front() == QChar::ByteOrderMark)
        decoded.remove(0, 1);
    return parseText(decoded);
}

QString LrcParser::matchingLrcPath(const QString &mediaPath)
{
    const QFileInfo info(mediaPath);
    return info.dir().filePath(info.completeBaseName() + ".lrc");
}
