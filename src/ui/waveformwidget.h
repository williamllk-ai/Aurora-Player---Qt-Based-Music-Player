#pragma once

#include <QVector>
#include <QWidget>

class QTimer;

class WaveformWidget : public QWidget
{
    Q_OBJECT
public:
    explicit WaveformWidget(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    void setWaveform(const QVector<qreal> &peaks);
    void setSpectrum(const QVector<qreal> &bands);
    void setPlaying(bool playing);
    void setAnalysisProgress(int percent);
    void setProgress(qreal ratio);

signals:
    void seekRequested(qreal ratio);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    void seekAt(qreal x);
    void animateSpectrum();
    QVector<qreal> m_peaks;
    QVector<qreal> m_spectrumTarget;
    QVector<qreal> m_spectrumDisplay;
    QVector<qreal> m_spectrumHold;
    QTimer *m_animationTimer = nullptr;
    qreal m_progress = 0.0;
    int m_analysisProgress = 0;
    bool m_playing = false;
};
