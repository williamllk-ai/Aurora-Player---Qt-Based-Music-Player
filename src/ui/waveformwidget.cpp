#include "ui/waveformwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <cmath>

WaveformWidget::WaveformWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(108);
    setCursor(Qt::PointingHandCursor);
    m_animationTimer = new QTimer(this);
    m_animationTimer->setInterval(30);
    connect(m_animationTimer, &QTimer::timeout,
            this, &WaveformWidget::animateSpectrum);
    m_animationTimer->start();
}

QSize WaveformWidget::sizeHint() const { return {500, 112}; }

void WaveformWidget::setWaveform(const QVector<qreal> &peaks)
{
    m_peaks = peaks;
    update();
}

void WaveformWidget::setSpectrum(const QVector<qreal> &bands)
{
    m_spectrumTarget = bands;
    if (m_spectrumDisplay.size() != bands.size()) {
        m_spectrumDisplay.fill(0.0, bands.size());
        m_spectrumHold.fill(0.0, bands.size());
    }
}

void WaveformWidget::setPlaying(bool playing)
{
    m_playing = playing;
    if (!playing)
        m_spectrumTarget.fill(0.0, m_spectrumDisplay.size());
}

void WaveformWidget::setAnalysisProgress(int percent)
{
    m_analysisProgress = qBound(0, percent, 100);
    update();
}

void WaveformWidget::setProgress(qreal ratio)
{
    m_progress = qBound<qreal>(0.0, ratio, 1.0);
    update();
}

void WaveformWidget::animateSpectrum()
{
    bool changed = false;
    for (qsizetype i = 0; i < m_spectrumDisplay.size(); ++i) {
        const qreal target = m_playing && i < m_spectrumTarget.size()
            ? m_spectrumTarget.at(i) : 0.0;
        qreal &display = m_spectrumDisplay[i];
        const qreal factor = target > display ? 0.46 : 0.12;
        const qreal next = display + (target - display) * factor;
        changed = changed || std::abs(next - display) > 0.001;
        display = next < 0.004 ? 0.0 : next;
        if (display >= m_spectrumHold.at(i))
            m_spectrumHold[i] = display;
        else
            m_spectrumHold[i] = qMax<qreal>(0.0, m_spectrumHold.at(i) - 0.018);
    }
    if (changed || !m_spectrumDisplay.isEmpty())
        update();
}

void WaveformWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF panel = rect().adjusted(4, 3, -4, -3);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 16));
    painter.drawRoundedRect(panel, 10, 10);

    const QRectF waveArea(panel.left() + 8, panel.top() + 8,
                          panel.width() - 16, panel.height() * 0.50);
    const QRectF spectrumArea(panel.left() + 8, waveArea.bottom() + 7,
                              panel.width() - 16, panel.bottom() - waveArea.bottom() - 14);

    QColor secondary = palette().color(QPalette::Text);
    secondary.setAlpha(70);
    QColor guide = palette().color(QPalette::Text);
    guide.setAlpha(28);
    painter.setPen(QPen(guide, 1));
    painter.drawLine(waveArea.left(), waveArea.center().y(),
                     waveArea.right(), waveArea.center().y());
    painter.setPen(Qt::NoPen);

    const int count = m_peaks.isEmpty() ? 96 : m_peaks.size();
    const qreal step = waveArea.width() / count;
    for (int i = 0; i < count; ++i) {
        const qreal synthetic = 0.16 + 0.09 * std::sin(i * 0.71) * std::sin(i * 0.19);
        const qreal sourcePeak = m_peaks.isEmpty() ? synthetic : m_peaks.at(i);
        const bool pending = sourcePeak < 0.0;
        const qreal peak = pending ? 0.035 : sourcePeak;
        const qreal height = qMax<qreal>(2.0, peak * (waveArea.height() - 2.0));
        const QRectF bar(waveArea.left() + i * step + step * 0.12,
                         waveArea.center().y() - height / 2.0,
                         qMax<qreal>(1.0, step * 0.76), height);
        const qreal xRatio = (i + 0.5) / count;
        QColor barColor = xRatio <= m_progress ? QColor("#8B68FF") : secondary;
        if (pending)
            barColor.setAlpha(24);
        painter.setBrush(barColor);
        painter.drawRoundedRect(bar, 1.5, 1.5);
    }

    if (m_analysisProgress > 0 && m_analysisProgress < 100) {
        QColor progressColor = palette().color(QPalette::Text);
        progressColor.setAlpha(115);
        painter.setPen(progressColor);
        painter.drawText(waveArea.adjusted(0, 0, -4, 0), Qt::AlignTop | Qt::AlignRight,
                         QString("PCM %1%").arg(m_analysisProgress));
        painter.setPen(Qt::NoPen);
    }

    if (!m_spectrumDisplay.isEmpty() && spectrumArea.height() > 5) {
        const int bandCount = m_spectrumDisplay.size();
        const qreal bandStep = spectrumArea.width() / bandCount;
        QLinearGradient gradient(spectrumArea.bottomLeft(), spectrumArea.topLeft());
        gradient.setColorAt(0.0, QColor("#6D50EF"));
        gradient.setColorAt(1.0, QColor("#EE7CFF"));
        painter.setBrush(gradient);
        for (int band = 0; band < bandCount; ++band) {
            const qreal value = qBound<qreal>(0.0, m_spectrumDisplay.at(band), 1.0);
            const qreal height = qMax<qreal>(1.0, value * spectrumArea.height());
            const QRectF bar(spectrumArea.left() + band * bandStep + bandStep * 0.18,
                             spectrumArea.bottom() - height,
                             qMax<qreal>(1.0, bandStep * 0.64), height);
            painter.drawRoundedRect(bar, 1.5, 1.5);

            const qreal holdY = spectrumArea.bottom()
                - qBound<qreal>(0.0, m_spectrumHold.at(band), 1.0) * spectrumArea.height();
            painter.fillRect(QRectF(bar.left(), holdY, bar.width(), 1.2), QColor("#FFD8FF"));
        }
    }
}

void WaveformWidget::seekAt(qreal x)
{
    emit seekRequested(qBound<qreal>(0.0, x / qMax(1, width()), 1.0));
}

void WaveformWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        seekAt(event->position().x());
}

void WaveformWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
        seekAt(event->position().x());
}
