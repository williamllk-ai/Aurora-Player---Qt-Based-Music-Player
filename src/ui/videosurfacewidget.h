#pragma once

#include <QImage>
#include <QWidget>

class QVideoSink;

class VideoSurfaceWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VideoSurfaceWidget(QWidget *parent = nullptr);

    QVideoSink *videoSink() const;
    void clearFrame();

signals:
    void frameReady(qint64 startTimeMs);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVideoSink *m_videoSink = nullptr;
    QImage m_frame;
};
