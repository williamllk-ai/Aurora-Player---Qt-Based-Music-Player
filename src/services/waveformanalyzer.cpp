#include "services/waveformanalyzer.h"

#include <QAudioDecoder>
#include <QAudioFormat>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <complex>

namespace {
constexpr int targetFftSampleRate = 11025;
constexpr int fftSize = 2048;
constexpr double pi = 3.14159265358979323846;

qreal monoFrameValue(const QAudioBuffer &buffer, qsizetype frame)
{
    const QAudioFormat format = buffer.format();
    const int channels = format.channelCount();
    const int bytesPerSample = format.bytesPerSample();
    const char *data = buffer.constData<char>();
    if (channels <= 0)
        return 0.0;

    // A signed average can erase anti-phase stereo content. One stable channel
    // preserves the real envelope and frequency distribution without adding
    // phase-cancellation artefacts to the visualization.
    const qsizetype sampleIndex = frame * channels;
    return format.normalizedSampleValue(data + sampleIndex * bytesPerSample);
}

void fftInPlace(QVector<std::complex<double>> &values)
{
    const int size = values.size();
    for (int i = 1, j = 0; i < size; ++i) {
        int bit = size >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(values[i], values[j]);
    }

    for (int length = 2; length <= size; length <<= 1) {
        const double angle = -2.0 * pi / length;
        const std::complex<double> step(std::cos(angle), std::sin(angle));
        for (int offset = 0; offset < size; offset += length) {
            std::complex<double> weight(1.0, 0.0);
            for (int i = 0; i < length / 2; ++i) {
                const std::complex<double> even = values[offset + i];
                const std::complex<double> odd = values[offset + i + length / 2] * weight;
                values[offset + i] = even + odd;
                values[offset + i + length / 2] = even - odd;
                weight *= step;
            }
        }
    }
}
}

WaveformAnalyzer::WaveformAnalyzer(QObject *parent)
    : QObject(parent), m_decoder(new QAudioDecoder(this))
{
    connect(m_decoder, &QAudioDecoder::bufferReady,
            this, &WaveformAnalyzer::readBuffer);
    connect(m_decoder, &QAudioDecoder::finished,
            this, &WaveformAnalyzer::finishAnalysis);
    connect(m_decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error), this,
            [this](QAudioDecoder::Error) { emit analysisFailed(m_decoder->errorString()); });
}

void WaveformAnalyzer::analyze(const QString &path)
{
    m_decoder->stop();
    m_windowEnergy.clear();
    m_fftSamples.clear();
    m_sourceSampleRate = 0;
    m_fftSampleRate = 0;
    m_downsampleStride = 1;
    m_energyWindowFrames = 1;
    m_totalSourceFrames = 0;
    m_windowFrameCount = 0;
    m_windowSquareSum = 0.0;
    m_windowPeak = 0.0;
    m_lastProgress = -1;
    m_lastPreviewProgress = -5;
    m_liveSamples.clear();
    m_liveSampleRate = 0;
    emit analysisProgressChanged(0);
    m_decoder->setAudioFormat(QAudioFormat());
    m_decoder->setSource(QUrl::fromLocalFile(path));
    m_decoder->start();
}

void WaveformAnalyzer::readBuffer()
{
    const QAudioBuffer buffer = m_decoder->read();
    if (!buffer.isValid() || !buffer.format().isValid())
        return;

    const QAudioFormat format = buffer.format();
    if (m_sourceSampleRate <= 0) {
        m_sourceSampleRate = format.sampleRate();
        m_downsampleStride = qMax(1, qRound(m_sourceSampleRate / static_cast<qreal>(targetFftSampleRate)));
        m_fftSampleRate = qMax(1, m_sourceSampleRate / m_downsampleStride);
        m_energyWindowFrames = qMax(64, m_sourceSampleRate / 40);
        const qint64 durationMs = m_decoder->duration();
        if (durationMs > 0)
            m_fftSamples.reserve(static_cast<qsizetype>(durationMs * m_fftSampleRate / 1000));
    }

    for (qsizetype frame = 0; frame < buffer.frameCount(); ++frame) {
        const qreal sample = monoFrameValue(buffer, frame);
        const qreal absolute = std::abs(sample);
        m_windowSquareSum += sample * sample;
        m_windowPeak = qMax(m_windowPeak, absolute);
        ++m_windowFrameCount;
        if (m_windowFrameCount >= m_energyWindowFrames)
            appendEnergyWindow();

        if (m_totalSourceFrames % m_downsampleStride == 0)
            m_fftSamples.push_back(static_cast<float>(sample));
        ++m_totalSourceFrames;
    }

    const qint64 durationMs = m_decoder->duration();
    const qint64 positionMs = m_decoder->position();
    if (durationMs > 0) {
        const int progress = qBound(0, qRound(positionMs * 100.0 / durationMs), 99);
        if (progress != m_lastProgress) {
            m_lastProgress = progress;
            emit analysisProgressChanged(progress);
            if (progress >= m_lastPreviewProgress + 5 && m_windowEnergy.size() >= 80) {
                m_lastPreviewProgress = progress;
                const int completedPoints = qBound(1, qCeil(progress * 3.6), 359);
                QVector<qreal> preview = normalizeAndResample(m_windowEnergy, completedPoints);
                const qsizetype analyzedPoints = preview.size();
                preview.resize(360);
                std::fill(preview.begin() + analyzedPoints, preview.end(), -1.0);
                emit waveformReady(preview);
            }
        }
    }
}

void WaveformAnalyzer::appendEnergyWindow()
{
    if (m_windowFrameCount <= 0)
        return;
    const qreal rms = std::sqrt(m_windowSquareSum / m_windowFrameCount);
    m_windowEnergy.push_back(rms * 0.72 + m_windowPeak * 0.28);
    m_windowFrameCount = 0;
    m_windowSquareSum = 0.0;
    m_windowPeak = 0.0;
}

void WaveformAnalyzer::finishAnalysis()
{
    appendEnergyWindow();
    if (m_windowEnergy.isEmpty()) {
        emit analysisFailed("No audio samples were decoded");
        return;
    }
    emit waveformReady(normalizeAndResample(m_windowEnergy, 360));
    emit analysisProgressChanged(100);
}

void WaveformAnalyzer::acceptPlaybackBuffer(const QAudioBuffer &buffer)
{
    if (!buffer.isValid() || !buffer.format().isValid())
        return;
    const QAudioFormat format = buffer.format();
    if (format.sampleRate() != m_liveSampleRate) {
        m_liveSamples.clear();
        m_liveSampleRate = format.sampleRate();
    }
    for (qsizetype frame = 0; frame < buffer.frameCount(); ++frame)
        m_liveSamples.push_back(static_cast<float>(monoFrameValue(buffer, frame)));

    constexpr int retainedSamples = fftSize * 2;
    if (m_liveSamples.size() > retainedSamples)
        m_liveSamples.remove(0, m_liveSamples.size() - retainedSamples);
    if (m_liveSamples.size() >= fftSize) {
        const qint64 endPositionMs = m_liveSamples.size() * 1000LL / m_liveSampleRate;
        emit spectrumReady(spectrumFromSamples(m_liveSamples, m_liveSampleRate,
                                               endPositionMs, 28));
    }
}

bool WaveformAnalyzer::hasSpectrumData() const
{
    return m_fftSampleRate > 0 && m_fftSamples.size() >= fftSize;
}

QVector<qreal> WaveformAnalyzer::spectrumAt(qint64 positionMs, int bandCount) const
{
    return spectrumFromSamples(m_fftSamples, m_fftSampleRate, positionMs, bandCount);
}

QVector<qreal> WaveformAnalyzer::envelopeFromSamples(const QVector<float> &samples,
                                                     int sampleRate, int targetPoints)
{
    if (samples.isEmpty() || sampleRate <= 0 || targetPoints <= 0)
        return {};
    const int windowFrames = qMax(32, sampleRate / 40);
    QVector<qreal> energy;
    energy.reserve(samples.size() / windowFrames + 1);
    for (int start = 0; start < samples.size(); start += windowFrames) {
        const int end = qMin(start + windowFrames, samples.size());
        double squares = 0.0;
        qreal peak = 0.0;
        for (int i = start; i < end; ++i) {
            const qreal value = samples.at(i);
            squares += value * value;
            peak = qMax(peak, std::abs(value));
        }
        const qreal rms = std::sqrt(squares / qMax(1, end - start));
        energy.push_back(rms * 0.72 + peak * 0.28);
    }
    return normalizeAndResample(energy, targetPoints);
}

QVector<qreal> WaveformAnalyzer::normalizeAndResample(const QVector<qreal> &energy,
                                                      int targetPoints)
{
    if (energy.isEmpty() || targetPoints <= 0)
        return {};
    QVector<qreal> sorted = energy;
    std::sort(sorted.begin(), sorted.end());
    const qreal floor = sorted.at(qBound(0, sorted.size() / 20, sorted.size() - 1));
    qreal ceiling = sorted.at(qBound(0, sorted.size() * 19 / 20, sorted.size() - 1));
    if (ceiling - floor < 0.015) {
        ceiling = sorted.last();
        if (ceiling - floor < 0.005)
            ceiling = qMax<qreal>(0.01, ceiling);
    }

    QVector<qreal> normalized;
    normalized.reserve(energy.size());
    const qreal range = qMax<qreal>(0.005, ceiling - floor);
    for (qreal value : energy) {
        const qreal scaled = qBound<qreal>(0.0, (value - floor) / range, 1.0);
        normalized.push_back(0.035 + std::pow(scaled, 0.58) * 0.965);
    }

    const int outputCount = qMin(targetPoints, normalized.size());
    QVector<qreal> result;
    result.reserve(outputCount);
    for (int i = 0; i < outputCount; ++i) {
        const int begin = i * normalized.size() / outputCount;
        const int end = qMax(begin + 1, (i + 1) * normalized.size() / outputCount);
        qreal peak = 0.0;
        qreal sum = 0.0;
        for (int j = begin; j < qMin(end, normalized.size()); ++j) {
            peak = qMax(peak, normalized.at(j));
            sum += normalized.at(j);
        }
        const qreal average = sum / qMax(1, qMin(end, normalized.size()) - begin);
        result.push_back(peak * 0.68 + average * 0.32);
    }

    if (result.size() > 2) {
        QVector<qreal> smoothed = result;
        for (int i = 1; i + 1 < result.size(); ++i)
            smoothed[i] = result[i] * 0.64 + (result[i - 1] + result[i + 1]) * 0.18;
        result = smoothed;
    }
    return result;
}

QVector<qreal> WaveformAnalyzer::spectrumFromSamples(const QVector<float> &samples,
                                                     int sampleRate, qint64 positionMs,
                                                     int bandCount)
{
    if (samples.size() < fftSize || sampleRate <= 0 || bandCount <= 0)
        return {};
    const qint64 center = qBound<qint64>(0, positionMs * sampleRate / 1000, samples.size() - 1);
    const qint64 start = center - fftSize / 2;
    QVector<std::complex<double>> values(fftSize);
    double timeDomainSquares = 0.0;
    for (int i = 0; i < fftSize; ++i) {
        const qint64 sourceIndex = start + i;
        const double sample = sourceIndex >= 0 && sourceIndex < samples.size()
            ? samples.at(sourceIndex) : 0.0;
        timeDomainSquares += sample * sample;
        const double window = 0.5 - 0.5 * std::cos(2.0 * pi * i / (fftSize - 1));
        values[i] = std::complex<double>(sample * window, 0.0);
    }
    if (std::sqrt(timeDomainSquares / fftSize) < 0.0005)
        return QVector<qreal>(bandCount, 0.0);
    fftInPlace(values);

    QVector<qreal> result;
    result.reserve(bandCount);
    const double minimumFrequency = 35.0;
    const double maximumFrequency = sampleRate * 0.48;
    const double ratio = maximumFrequency / minimumFrequency;
    for (int band = 0; band < bandCount; ++band) {
        const double lowFrequency = minimumFrequency * std::pow(ratio, band / static_cast<double>(bandCount));
        const double highFrequency = minimumFrequency * std::pow(ratio, (band + 1) / static_cast<double>(bandCount));
        const int lowBin = qBound(1, static_cast<int>(std::floor(lowFrequency * fftSize / sampleRate)), fftSize / 2 - 1);
        const int highBin = qBound(lowBin + 1, static_cast<int>(std::ceil(highFrequency * fftSize / sampleRate)), fftSize / 2);
        double squareSum = 0.0;
        double peak = 0.0;
        for (int bin = lowBin; bin < highBin; ++bin) {
            const double magnitude = std::abs(values.at(bin)) * 2.0 / fftSize;
            squareSum += magnitude * magnitude;
            peak = qMax(peak, magnitude);
        }
        const double rms = std::sqrt(squareSum / qMax(1, highBin - lowBin));
        const double amplitude = peak * 0.74 + rms * 0.26;
        const double compressed = std::log1p(amplitude * 32.0) / std::log1p(32.0);
        result.push_back(qBound<qreal>(0.0, std::pow(compressed, 0.66), 1.0));
    }
    const qreal frameMaximum = *std::max_element(result.cbegin(), result.cend());
    if (frameMaximum > 0.0) {
        for (qreal &value : result)
            value = 0.96 * std::pow(value / frameMaximum, 0.72);
    }
    return result;
}
