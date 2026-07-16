#pragma once

#include <QObject>
#include <QProcess>
#include <QQueue>

struct TranscodeOptions
{
    QString format = "mp3";
    int audioBitrateKbps = 192;
    int sampleRate = 44100;
};

class Transcoder : public QObject
{
    Q_OBJECT
public:
    explicit Transcoder(QObject *parent = nullptr);

    static QString ffmpegPath();
    bool isRunning() const;
    void startBatch(const QStringList &inputPaths, const QString &outputDirectory,
                    const TranscodeOptions &options);

public slots:
    void cancel();

signals:
    void batchStarted(int fileCount);
    void fileStarted(const QString &inputPath, const QString &outputPath, int index, int total);
    void progressChanged(int overallPercent, int filePercent, const QString &status);
    void fileFinished(const QString &outputPath, bool success, const QString &message);
    void batchFinished(bool success, const QString &message);

private:
    struct Job { QString input; QString output; };
    void startNext();
    void consumeProgress();
    static double parseClockSeconds(const QString &clock);

    QProcess *m_process = nullptr;
    QQueue<Job> m_jobs;
    int m_total = 0;
    int m_completed = 0;
    double m_durationSeconds = 0.0;
    QString m_progressBuffer;
    bool m_failed = false;
    bool m_cancelled = false;
};
