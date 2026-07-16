#include "ui/lyricswidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <cmath>

namespace {
constexpr qreal lineSpacing = 68.0;
constexpr int returnDelayMs = 3000;
}

LyricsWidget::LyricsWidget(QWidget *parent)
    : QWidget(parent), m_renderer(std::make_unique<KaraokeLyricsRenderer>())
{
    setMinimumSize(250, 300);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_returnTimer.setSingleShot(true);
    m_returnTimer.setInterval(returnDelayMs);
    connect(&m_returnTimer, &QTimer::timeout, this, &LyricsWidget::returnToPlayback);
}

QSize LyricsWidget::sizeHint() const { return {430, 590}; }

void LyricsWidget::setDocument(const LyricsDocument &document)
{
    m_document = document;
    m_currentIndex = m_document.lineIndexAt(m_positionMs, m_userOffsetMs);
    m_browsing = false;
    m_browseCenter = qMax(0, m_currentIndex);
    update();
}

void LyricsWidget::setPosition(qint64 positionMs)
{
    m_positionMs = positionMs;
    const int index = m_document.lineIndexAt(positionMs, m_userOffsetMs);
    if (index != m_currentIndex || m_renderMode == RenderMode::Karaoke) {
        m_currentIndex = index;
        if (!m_browsing)
            m_browseCenter = qMax(0, index);
        update();
    }
}

void LyricsWidget::setUserOffset(qint64 offsetMs)
{
    m_userOffsetMs = offsetMs;
    m_currentIndex = m_document.lineIndexAt(m_positionMs, m_userOffsetMs);
    if (!m_browsing)
        m_browseCenter = qMax(0, m_currentIndex);
    update();
}

qint64 LyricsWidget::userOffset() const { return m_userOffsetMs; }

void LyricsWidget::setRenderMode(RenderMode mode)
{
    if (m_renderMode == mode)
        return;
    m_renderMode = mode;
    if (mode == RenderMode::Classic)
        m_renderer = std::make_unique<ClassicLyricsRenderer>();
    else
        m_renderer = std::make_unique<KaraokeLyricsRenderer>();
    update();
}

LyricsWidget::RenderMode LyricsWidget::renderMode() const { return m_renderMode; }
QString LyricsWidget::rendererName() const { return m_renderer->name(); }

void LyricsWidget::showBrowseForDemo(int lineDelta)
{
    if (m_document.lines.isEmpty())
        return;
    beginBrowsing();
    m_browseCenter = qBound<qreal>(0.0, qMax(0, m_currentIndex) + lineDelta,
                                  m_document.lines.size() - 1);
    update();
}

int LyricsWidget::selectedIndex() const
{
    if (m_document.lines.isEmpty())
        return -1;
    return qBound(0, qRound(m_browseCenter), m_document.lines.size() - 1);
}

qreal LyricsWidget::currentLineProgress(int index) const
{
    if (index < 0 || index >= m_document.lines.size())
        return 0.0;
    const qint64 start = m_document.effectiveTime(index, m_userOffsetMs);
    const qint64 end = index + 1 < m_document.lines.size()
        ? m_document.effectiveTime(index + 1, m_userOffsetMs)
        : start + 5000;
    if (end <= start)
        return 1.0;
    return qBound<qreal>(0.0, (m_positionMs - start) / static_cast<qreal>(end - start), 1.0);
}

QRectF LyricsWidget::jumpButtonRect() const
{
    return QRectF(width() - 58.0, height() / 2.0 - 20.0, 40.0, 40.0);
}

void LyricsWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().color(QPalette::Window));

    if (m_document.lines.isEmpty()) {
        painter.setPen(QColor("#777B8D"));
        QFont font("Segoe UI");
        font.setPixelSize(16);
        painter.setFont(font);
        painter.drawText(rect().adjusted(30, 30, -30, -30), Qt::AlignCenter,
                         "No matching .lrc file\nPlace lyrics next to the media file");
        return;
    }

    const qreal center = m_browsing ? m_browseCenter : qMax(0, m_currentIndex);
    const int first = qMax(0, static_cast<int>(std::floor(center - height() / lineSpacing / 2.0 - 1)));
    const int last = qMin(m_document.lines.size() - 1,
                          static_cast<int>(std::ceil(center + height() / lineSpacing / 2.0 + 1)));
    const int selected = selectedIndex();
    for (int i = first; i <= last; ++i) {
        const qreal y = height() / 2.0 + (i - center) * lineSpacing;
        const qreal distance = std::abs(y - height() / 2.0) / (height() / 2.0);
        LyricPaintContext context;
        context.rect = QRectF(26, y - lineSpacing / 2.0, width() - 90, lineSpacing);
        context.text = m_document.lines.at(i).text;
        context.translation = m_document.lines.at(i).translation;
        context.current = i == m_currentIndex;
        context.selected = m_browsing && i == selected;
        context.progress = currentLineProgress(i);
        context.opacity = qBound<qreal>(0.20, 1.0 - distance * 0.68, 1.0);
        m_renderer->drawLine(painter, context);
    }

    if (m_browsing) {
        painter.setPen(QPen(QColor(255, 255, 255, 28), 1));
        painter.drawLine(18, height() / 2.0, width() - 72, height() / 2.0);
        const QRectF button = jumpButtonRect();
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#7C5CFC"));
        painter.drawEllipse(button);
        QPainterPath triangle;
        triangle.moveTo(button.left() + 15, button.top() + 11);
        triangle.lineTo(button.left() + 15, button.bottom() - 11);
        triangle.lineTo(button.right() - 10, button.center().y());
        triangle.closeSubpath();
        painter.setBrush(Qt::white);
        painter.drawPath(triangle);
    }
}

void LyricsWidget::beginBrowsing()
{
    if (!m_browsing) {
        m_browsing = true;
        m_browseCenter = qBound<qreal>(0.0, qMax(0, m_currentIndex), qMax(0, m_document.lines.size() - 1));
        emit browsingChanged(true);
    }
    m_returnTimer.stop();
}

void LyricsWidget::scheduleReturn()
{
    if (m_browsing)
        m_returnTimer.start();
}

void LyricsWidget::returnToPlayback()
{
    m_browsing = false;
    m_dragging = false;
    m_browseCenter = qMax(0, m_currentIndex);
    emit browsingChanged(false);
    update();
}

void LyricsWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_document.lines.isEmpty())
        return;
    beginBrowsing();
    m_dragging = true;
    m_pressPosition = event->position();
    m_lastPosition = event->position();
    update();
}

void LyricsWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging)
        return;
    const qreal delta = event->position().y() - m_lastPosition.y();
    m_browseCenter = qBound<qreal>(0.0, m_browseCenter - delta / lineSpacing,
                                  qMax(0, m_document.lines.size() - 1));
    m_lastPosition = event->position();
    update();
}

void LyricsWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_dragging || event->button() != Qt::LeftButton)
        return;
    m_dragging = false;
    const bool wasClick = (event->position() - m_pressPosition).manhattanLength() < 7.0;
    if (wasClick && jumpButtonRect().contains(event->position())) {
        const int index = selectedIndex();
        if (index >= 0)
            emit seekRequested(m_document.effectiveTime(index, m_userOffsetMs));
        returnToPlayback();
    } else {
        scheduleReturn();
    }
}

void LyricsWidget::wheelEvent(QWheelEvent *event)
{
    if (m_document.lines.isEmpty())
        return;
    beginBrowsing();
    m_browseCenter = qBound<qreal>(0.0,
                                  m_browseCenter - event->angleDelta().y() / 120.0 * 1.6,
                                  qMax(0, m_document.lines.size() - 1));
    scheduleReturn();
    update();
    event->accept();
}

void LyricsWidget::leaveEvent(QEvent *)
{
    if (m_browsing && !m_dragging)
        scheduleReturn();
}
