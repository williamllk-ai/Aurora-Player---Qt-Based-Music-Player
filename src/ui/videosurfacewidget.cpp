#include "ui/videosurfacewidget.h"

#include <QVideoFrame>
#include <QVideoSink>

VideoSurfaceWidget::VideoSurfaceWidget(QWidget *parent)
    : QVideoWidget(parent), m_videoSink(videoSink())
{
    setObjectName("videoSurface");
    setMinimumSize(160, 90);
    setAspectRatioMode(Qt::KeepAspectRatio);

    connect(m_videoSink, &QVideoSink::videoFrameChanged, this,
            [this](const QVideoFrame &frame) {
                if (!frame.isValid())
                    return;
                emit frameReady(frame.startTime() >= 0 ? frame.startTime() / 1000 : -1);
            });
}
