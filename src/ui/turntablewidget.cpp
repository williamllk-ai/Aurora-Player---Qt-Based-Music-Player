#include "ui/turntablewidget.h"

#include <QConicalGradient>
#include <QEasingCurve>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QRadialGradient>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>

namespace {
constexpr qreal millisecondsPerMinute = 60000.0;
constexpr qreal rpmSpeeds[] = {1.5, 3.0, 6.0};
}

TurntableWidget::TurntableWidget(QWidget *parent)
    : QWidget(parent), m_armAnimation(new QPropertyAnimation(this, "armProgress", this))
{
    setMinimumHeight(160);
    setToolTip("Visual rotation speed only; click the RPM label or use the player selector");
    m_rotationTimer.setInterval(16);
    m_rotationTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_rotationTimer, &QTimer::timeout, this, &TurntableWidget::advanceRotation);

    m_armAnimation->setDuration(520);
    m_armAnimation->setEasingCurve(QEasingCurve::InOutCubic);
}

QSize TurntableWidget::sizeHint() const { return {520, 320}; }

void TurntableWidget::setCoverImage(const QImage &image)
{
    m_cover = image;
    update();
}

void TurntableWidget::setFallbackText(const QString &text)
{
    m_fallbackText = text.trimmed().isEmpty() ? "AURORA" : text.trimmed();
    update();
}

void TurntableWidget::setPlaying(bool playing)
{
    if (m_playing == playing)
        return;
    m_playing = playing;
    m_armAnimation->stop();
    m_armAnimation->setStartValue(m_armProgress);
    m_armAnimation->setEndValue(playing ? 1.0 : 0.0);
    m_armAnimation->start();
    if (playing) {
        m_elapsed.restart();
        m_rotationTimer.start();
    } else {
        m_rotationTimer.stop();
    }
    update();
}

void TurntableWidget::setLightTheme(bool lightTheme)
{
    if (m_lightTheme == lightTheme)
        return;
    m_lightTheme = lightTheme;
    update();
}

void TurntableWidget::setRotationSpeedRpm(qreal rpm)
{
    const qreal bounded = qBound<qreal>(0.5, rpm, 12.0);
    if (qFuzzyCompare(m_rotationSpeedRpm, bounded))
        return;
    m_rotationSpeedRpm = bounded;
    if (m_playing)
        m_elapsed.restart();
    update();
    emit rotationSpeedChanged(m_rotationSpeedRpm);
}

bool TurntableWidget::isPlaying() const { return m_playing; }
bool TurntableWidget::isLightTheme() const { return m_lightTheme; }
qreal TurntableWidget::rotationAngle() const { return m_rotationAngle; }
qreal TurntableWidget::armProgress() const { return m_armProgress; }
qreal TurntableWidget::rotationSpeedRpm() const { return m_rotationSpeedRpm; }

void TurntableWidget::setArmProgress(qreal progress)
{
    m_armProgress = qBound<qreal>(0.0, progress, 1.0);
    update();
}

void TurntableWidget::advanceRotation()
{
    const qint64 elapsedMs = m_elapsed.restart();
    if (elapsedMs <= 0)
        return;
    const qreal degreesPerMillisecond = m_rotationSpeedRpm * 360.0 / millisecondsPerMinute;
    m_rotationAngle = std::fmod(m_rotationAngle + elapsedMs * degreesPerMillisecond, 360.0);
    update();
}

void TurntableWidget::cycleRotationSpeed(int direction)
{
    int nearest = 0;
    qreal smallestDistance = std::abs(m_rotationSpeedRpm - rpmSpeeds[0]);
    for (int index = 1; index < 3; ++index) {
        const qreal distance = std::abs(m_rotationSpeedRpm - rpmSpeeds[index]);
        if (distance < smallestDistance) {
            smallestDistance = distance;
            nearest = index;
        }
    }
    const int next = (nearest + (direction >= 0 ? 1 : 2)) % 3;
    setRotationSpeedRpm(rpmSpeeds[next]);
}

QRectF TurntableWidget::rpmControlRect() const
{
    const QRectF surface = rect().adjusted(2, 2, -2, -2);
    return QRectF(surface.left() + 12, surface.bottom() - 32, 178, 24);
}

QString TurntableWidget::rpmLabel() const
{
    return QString("%1 RPM").arg(m_rotationSpeedRpm, 0, 'f',
                                 std::fmod(m_rotationSpeedRpm, 1.0) == 0.0 ? 0 : 1);
}

void TurntableWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && rpmControlRect().contains(event->position())) {
        cycleRotationSpeed();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TurntableWidget::wheelEvent(QWheelEvent *event)
{
    if (rpmControlRect().contains(event->position())) {
        cycleRotationSpeed(event->angleDelta().y() >= 0 ? 1 : -1);
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}

void TurntableWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    const QRectF surface = rect().adjusted(2, 2, -2, -2);
    QLinearGradient deckGradient(surface.topLeft(), surface.bottomRight());
    if (m_lightTheme) {
        deckGradient.setColorAt(0.0, QColor("#F2EFFA"));
        deckGradient.setColorAt(0.52, QColor("#E8E4F1"));
        deckGradient.setColorAt(1.0, QColor("#F8EDF3"));
        painter.setPen(QPen(QColor("#D4CEE0"), 1));
    } else {
        deckGradient.setColorAt(0.0, QColor("#211E35"));
        deckGradient.setColorAt(0.46, QColor("#14151D"));
        deckGradient.setColorAt(1.0, QColor("#2B1B2D"));
        painter.setPen(QPen(QColor(255, 255, 255, 28), 1));
    }
    painter.setBrush(deckGradient);
    painter.drawRoundedRect(surface, 20, 20);

    const qreal captionHeight = surface.height() >= 190.0 ? 30.0 : 20.0;
    const QRectF recordArea = surface.adjusted(10, 8, -10, -captionHeight);
    const qreal radius = qMax<qreal>(24.0,
        qMin(recordArea.height() * 0.47, recordArea.width() * 0.32));
    const QPointF center(recordArea.center());
    drawRecord(painter, center, radius);
    drawTonearm(painter, center, radius);

    painter.setPen(m_lightTheme ? QColor(72, 65, 90, 150)
                                : QColor(255, 255, 255, 92));
    QFont caption("Segoe UI");
    caption.setPixelSize(surface.height() >= 190.0 ? 10 : 9);
    caption.setLetterSpacing(QFont::AbsoluteSpacing, 1.6);
    painter.setFont(caption);
    painter.drawText(rpmControlRect(),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     rpmLabel() + (m_playing ? "  ▾  /  PLAYING" : "  ▾  /  PAUSED"));
}

void TurntableWidget::drawRecord(QPainter &painter, const QPointF &center, qreal radius)
{
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 90));
    painter.drawEllipse(center + QPointF(7, 9), radius + 5, radius + 5);

    QRadialGradient vinyl(center - QPointF(radius * 0.24, radius * 0.30), radius * 1.35);
    vinyl.setColorAt(0.0, QColor("#383A43"));
    vinyl.setColorAt(0.28, QColor("#17181D"));
    vinyl.setColorAt(0.72, QColor("#08090B"));
    vinyl.setColorAt(1.0, QColor("#202127"));
    painter.setBrush(vinyl);
    painter.setPen(QPen(QColor(255, 255, 255, 35), 1));
    painter.drawEllipse(center, radius, radius);

    for (int groove = 0; groove < 18; ++groove) {
        const qreal grooveRadius = radius * (0.58 + groove * 0.0205);
        painter.setPen(QPen(QColor(255, 255, 255, groove % 3 == 0 ? 22 : 10), 0.7));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, grooveRadius, grooveRadius);
    }

    QConicalGradient sheen(center, -25.0);
    sheen.setColorAt(0.00, QColor(255, 255, 255, 0));
    sheen.setColorAt(0.08, QColor(255, 255, 255, 34));
    sheen.setColorAt(0.16, QColor(255, 255, 255, 0));
    sheen.setColorAt(0.50, QColor(255, 255, 255, 0));
    sheen.setColorAt(0.61, QColor(255, 255, 255, 22));
    sheen.setColorAt(0.70, QColor(255, 255, 255, 0));
    sheen.setColorAt(1.00, QColor(255, 255, 255, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(sheen);
    painter.drawEllipse(center, radius * 0.98, radius * 0.98);

    const qreal labelRadius = radius * 0.49;
    painter.translate(center);
    painter.rotate(m_rotationAngle);
    QPainterPath labelClip;
    labelClip.addEllipse(QPointF(0, 0), labelRadius, labelRadius);
    painter.setClipPath(labelClip);
    if (!m_cover.isNull()) {
        const QRectF target(-labelRadius, -labelRadius, labelRadius * 2, labelRadius * 2);
        const QImage square = m_cover.size().width() == m_cover.size().height()
            ? m_cover
            : m_cover.copy(QRect((m_cover.width() - qMin(m_cover.width(), m_cover.height())) / 2,
                                 (m_cover.height() - qMin(m_cover.width(), m_cover.height())) / 2,
                                 qMin(m_cover.width(), m_cover.height()),
                                 qMin(m_cover.width(), m_cover.height())));
        painter.drawImage(target, square);
    } else {
        QRadialGradient fallback(QPointF(-labelRadius * 0.25, -labelRadius * 0.28), labelRadius * 1.4);
        fallback.setColorAt(0.0, QColor("#9A7CFF"));
        fallback.setColorAt(0.55, QColor("#6D4BD4"));
        fallback.setColorAt(1.0, QColor("#D16BA5"));
        painter.fillPath(labelClip, fallback);
        painter.setPen(Qt::white);
        QFont titleFont("Segoe UI");
        titleFont.setPixelSize(qMax(10, qRound(labelRadius * 0.16)));
        titleFont.setWeight(QFont::DemiBold);
        painter.setFont(titleFont);
        painter.drawText(QRectF(-labelRadius * 0.85, -labelRadius * 0.30,
                                labelRadius * 1.7, labelRadius * 0.60),
                         Qt::AlignCenter, m_fallbackText.left(18));
    }
    painter.setClipping(false);
    painter.setPen(QPen(QColor(255, 255, 255, 80), 1));
    painter.setBrush(QColor("#101116"));
    painter.drawEllipse(QPointF(0, 0), labelRadius * 0.095, labelRadius * 0.095);
    painter.setBrush(QColor("#D7D7DF"));
    painter.drawEllipse(QPointF(0, 0), labelRadius * 0.035, labelRadius * 0.035);
    painter.restore();
}

void TurntableWidget::drawTonearm(QPainter &painter, const QPointF &recordCenter, qreal recordRadius)
{
    painter.save();
    const QPointF pivot = recordCenter + QPointF(recordRadius * 1.04, -recordRadius * 0.78);
    const qreal armLength = recordRadius * 1.23;
    const qreal angle = -9.0 + m_armProgress * 36.0;

    painter.translate(pivot);
    painter.rotate(angle);
    QPainterPath armPath;
    armPath.moveTo(0, 0);
    armPath.lineTo(0, armLength * 0.18);
    armPath.cubicTo(0, armLength * 0.38, -5, armLength * 0.62, -4, armLength * 0.88);
    armPath.lineTo(-4, armLength);
    painter.setPen(QPen(QColor(0, 0, 0, 110), 10, Qt::SolidLine, Qt::RoundCap));
    painter.drawPath(armPath);
    QLinearGradient metal(-4, 0, 5, 0);
    metal.setColorAt(0.0, QColor("#767985"));
    metal.setColorAt(0.46, QColor("#F0F0F4"));
    metal.setColorAt(1.0, QColor("#8B8E99"));
    painter.setPen(QPen(QBrush(metal), 5, Qt::SolidLine, Qt::RoundCap));
    painter.drawPath(armPath);

    painter.translate(-4, armLength);
    painter.setPen(QPen(QColor(255, 255, 255, 45), 1));
    painter.setBrush(QColor("#252832"));
    painter.drawRoundedRect(QRectF(-8, -7, 16, 27), 3, 3);
    painter.setPen(QPen(QColor("#D3A4FF"), 1.5));
    painter.drawLine(QPointF(0, 19), QPointF(0, 27));
    painter.restore();

    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 80));
    painter.drawEllipse(pivot + QPointF(3, 4), recordRadius * 0.22, recordRadius * 0.22);
    QRadialGradient base(pivot - QPointF(4, 5), recordRadius * 0.28);
    base.setColorAt(0.0, QColor("#F5F5F8"));
    base.setColorAt(0.30, QColor("#A5A7B0"));
    base.setColorAt(0.72, QColor("#343741"));
    base.setColorAt(1.0, QColor("#15171D"));
    painter.setBrush(base);
    painter.setPen(QPen(QColor(255, 255, 255, 45), 1));
    painter.drawEllipse(pivot, recordRadius * 0.20, recordRadius * 0.20);
    painter.setBrush(QColor("#292B33"));
    painter.drawEllipse(pivot, recordRadius * 0.09, recordRadius * 0.09);
    painter.restore();
}
