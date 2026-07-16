#include "ui/videosurfacewidget.h"

#include <QPainter>
#include <QVideoFrame>
#include <QVideoSink>

VideoSurfaceWidget::VideoSurfaceWidget(QWidget *parent)
    : QWidget(parent), m_videoSink(new QVideoSink(this))
{
    setObjectName("videoSurface");
    setMinimumSize(160, 90);
    connect(m_videoSink, &QVideoSink::videoFrameChanged, this,
            [this](const QVideoFrame &frame) {
                if (!frame.isValid())
                    return;
                const QImage image = frame.toImage();
                if (image.isNull())
                    return;
                m_frame = image;
                update();
                emit frameReady(frame.startTime() >= 0 ? frame.startTime() / 1000 : -1);
            });
}

QVideoSink *VideoSurfaceWidget::videoSink() const
{
    return m_videoSink;
}

void VideoSurfaceWidget::clearFrame()
{
    m_frame = {};
    update();
}

void VideoSurfaceWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#090A0E"));
    if (m_frame.isNull())
        return;

    const QSizeF fitted = m_frame.size().scaled(size(), Qt::KeepAspectRatio);
    const QRectF target(QPointF((width() - fitted.width()) / 2.0,
                                (height() - fitted.height()) / 2.0),
                        fitted);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(target, m_frame);
}
