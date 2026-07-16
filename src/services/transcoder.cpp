#include "services/transcoder.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

Transcoder::Transcoder(QObject *parent)
    : QObject(parent), m_process(new QProcess(this))
{
    m_process->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_process, &QProcess::readyReadStandardError,
            this, &Transcoder::consumeProgress);
    connect(m_process, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus status) {
                const Job job = m_jobs.isEmpty() ? Job{} : m_jobs.dequeue();
                const bool success = status == QProcess::NormalExit && exitCode == 0 && !m_cancelled;
                m_failed = m_failed || !success;
                emit fileFinished(job.output, success,
                                  success ? "Completed" : QString::fromUtf8(m_process->readAllStandardError()));
                ++m_completed;
                startNext();
            });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart || m_jobs.isEmpty())
            return;
        const Job job = m_jobs.dequeue();
        m_failed = true;
        ++m_completed;
        emit fileFinished(job.output, false, m_process->errorString());
        startNext();
    });
}

QString Transcoder::ffmpegPath()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString configured = qEnvironmentVariable("AURORA_FFMPEG");
    if (!configured.isEmpty() && QFileInfo::exists(configured))
        return configured;
    const QStringList localCandidates = {
        QDir(appDir).filePath("ffmpeg.exe"),
        QDir(appDir).filePath("tools/ffmpeg.exe"),
        QDir(appDir).filePath("ffmpeg"),
        QDir(appDir).filePath("tools/ffmpeg"),
        QDir::current().filePath("ffmpeg.exe"),
        QDir::current().filePath("tools/ffmpeg.exe"),
        QDir(appDir).filePath("../../ffmpeg.exe"),
        QDir(appDir).filePath("../../../ffmpeg.exe")
    };
    for (const QString &candidate : localCandidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }
    return QStandardPaths::findExecutable("ffmpeg");
}

bool Transcoder::isRunning() const
{
    return m_process->state() != QProcess::NotRunning || !m_jobs.isEmpty();
}

void Transcoder::startBatch(const QStringList &inputPaths, const QString &outputDirectory,
                            const TranscodeOptions &options)
{
    if (isRunning() || inputPaths.isEmpty())
        return;
    m_jobs.clear();
    QDir().mkpath(outputDirectory);
    for (const QString &input : inputPaths) {
        const QFileInfo info(input);
        QString output = QDir(outputDirectory).filePath(info.completeBaseName() + "." + options.format);
        if (QFileInfo(output).absoluteFilePath().compare(info.absoluteFilePath(), Qt::CaseInsensitive) == 0)
            output = QDir(outputDirectory).filePath(info.completeBaseName() + "_converted." + options.format);
        m_jobs.enqueue({input, output});
    }
    m_total = m_jobs.size();
    m_completed = 0;
    m_failed = false;
    m_cancelled = false;
    m_durationSeconds = 0.0;
    m_progressBuffer.clear();
    m_process->setProperty("format", options.format);
    m_process->setProperty("bitrate", options.audioBitrateKbps);
    m_process->setProperty("sampleRate", options.sampleRate);
    emit batchStarted(m_total);
    startNext();
}

void Transcoder::cancel()
{
    if (!isRunning())
        return;
    m_cancelled = true;
    m_jobs.clear();
    if (m_process->state() != QProcess::NotRunning)
        m_process->kill();
}

void Transcoder::startNext()
{
    if (m_jobs.isEmpty()) {
        const bool success = !m_failed && !m_cancelled;
        emit batchFinished(success, m_cancelled ? "Cancelled" : (success ? "All files completed" : "One or more files failed"));
        return;
    }

    const QString executable = ffmpegPath();
    if (executable.isEmpty()) {
        m_failed = true;
        m_jobs.clear();
        emit batchFinished(false, "FFmpeg was not found. See README.md for setup instructions.");
        return;
    }

    const Job &job = m_jobs.head();
    const int bitrate = m_process->property("bitrate").toInt();
    const int sampleRate = m_process->property("sampleRate").toInt();
    QStringList arguments = {
        "-y", "-i", job.input,
        "-vn", "-b:a", QString::number(bitrate) + "k",
        "-ar", QString::number(sampleRate), job.output
    };
    m_durationSeconds = 0.0;
    m_progressBuffer.clear();
    emit fileStarted(job.input, job.output, m_completed + 1, m_total);
    m_process->start(executable, arguments);
}

double Transcoder::parseClockSeconds(const QString &clock)
{
    const QStringList parts = clock.split(':');
    if (parts.size() != 3)
        return 0.0;
    return parts.at(0).toDouble() * 3600.0 + parts.at(1).toDouble() * 60.0 + parts.at(2).toDouble();
}

void Transcoder::consumeProgress()
{
    m_progressBuffer += QString::fromUtf8(m_process->readAllStandardError());
    const QString output = m_progressBuffer;
    static const QRegularExpression durationPattern(R"(Duration:\s*(\d\d:\d\d:\d\d(?:\.\d+)?))");
    static const QRegularExpression timePattern(R"(time=(\d\d:\d\d:\d\d(?:\.\d+)?))");
    const auto durationMatch = durationPattern.match(output);
    if (durationMatch.hasMatch())
        m_durationSeconds = parseClockSeconds(durationMatch.captured(1));

    int filePercent = 0;
    auto iterator = timePattern.globalMatch(output);
    while (iterator.hasNext()) {
        const auto match = iterator.next();
        if (m_durationSeconds > 0.0)
            filePercent = qBound(0, qRound(parseClockSeconds(match.captured(1)) * 100.0 / m_durationSeconds), 100);
    }
    const int overall = m_total > 0
        ? qBound(0, qRound((m_completed * 100.0 + filePercent) / m_total), 100)
        : 0;
    emit progressChanged(overall, filePercent,
                         QString("File %1/%2 - %3%").arg(m_completed + 1).arg(m_total).arg(filePercent));
    if (m_progressBuffer.size() > 8192)
        m_progressBuffer = m_progressBuffer.right(4096);
}
