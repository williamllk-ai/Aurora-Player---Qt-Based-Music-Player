#pragma once

#include <QVideoWidget>

class QVideoSink;

// Keep decoded frames in Qt's native video renderer. Converting hardware-backed
// YUV frames to QImage here can produce corrupted green frames on Windows.
class VideoSurfaceWidget : public QVideoWidget
{
    Q_OBJECT

public:
    explicit VideoSurfaceWidget(QWidget *parent = nullptr);

signals:
    void frameReady(qint64 startTimeMs);

private:
    QVideoSink *m_videoSink = nullptr;
};
