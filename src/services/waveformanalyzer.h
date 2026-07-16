#pragma once

#include <QAudioBuffer>
#include <QObject>
#include <QVector>

class QAudioDecoder;

class WaveformAnalyzer : public QObject
{
    Q_OBJECT
public:
    explicit WaveformAnalyzer(QObject *parent = nullptr);

    void analyze(const QString &path);
    void acceptPlaybackBuffer(const QAudioBuffer &buffer);
    QVector<qreal> spectrumAt(qint64 positionMs, int bandCount = 28) const;
    bool hasSpectrumData() const;

    static QVector<qreal> envelopeFromSamples(const QVector<float> &samples,
                                              int sampleRate, int targetPoints = 360);
    static QVector<qreal> spectrumFromSamples(const QVector<float> &samples,
                                              int sampleRate, qint64 positionMs,
                                              int bandCount = 28);

signals:
    void waveformReady(const QVector<qreal> &peaks);
    void analysisProgressChanged(int percent);
    void analysisFailed(const QString &message);
    void spectrumReady(const QVector<qreal> &bands);

private:
    void readBuffer();
    void finishAnalysis();
    void appendEnergyWindow();
    static QVector<qreal> normalizeAndResample(const QVector<qreal> &energy,
                                               int targetPoints);

    QAudioDecoder *m_decoder = nullptr;
    QVector<qreal> m_windowEnergy;
    QVector<float> m_fftSamples;
    int m_sourceSampleRate = 0;
    int m_fftSampleRate = 0;
    int m_downsampleStride = 1;
    int m_energyWindowFrames = 1;
    qint64 m_totalSourceFrames = 0;
    int m_windowFrameCount = 0;
    double m_windowSquareSum = 0.0;
    qreal m_windowPeak = 0.0;
    int m_lastProgress = -1;
    int m_lastPreviewProgress = -5;
    QVector<float> m_liveSamples;
    int m_liveSampleRate = 0;
};
