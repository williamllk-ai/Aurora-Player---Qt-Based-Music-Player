#pragma once

#include "lyrics/lrcparser.h"
#include "ui/lyricsrenderer.h"

#include <QElapsedTimer>
#include <QPointF>
#include <QTimer>
#include <QWidget>
#include <memory>

class LyricsWidget : public QWidget
{
    Q_OBJECT
public:
    enum class RenderMode { Classic, Karaoke };

    explicit LyricsWidget(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    void setDocument(const LyricsDocument &document);
    void setPosition(qint64 positionMs);
    void setUserOffset(qint64 offsetMs);
    qint64 userOffset() const;
    void setRenderMode(RenderMode mode);
    RenderMode renderMode() const;
    QString rendererName() const;
    void showBrowseForDemo(int lineDelta = 3);

signals:
    void seekRequested(qint64 positionMs);
    void browsingChanged(bool browsing);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void beginBrowsing();
    void scheduleReturn();
    void returnToPlayback();
    int selectedIndex() const;
    qreal currentLineProgress(int index) const;
    QRectF jumpButtonRect() const;

    LyricsDocument m_document;
    qint64 m_positionMs = 0;
    qint64 m_userOffsetMs = 0;
    int m_currentIndex = -1;
    bool m_browsing = false;
    bool m_dragging = false;
    qreal m_browseCenter = 0.0;
    QPointF m_pressPosition;
    QPointF m_lastPosition;
    std::unique_ptr<LyricsRenderer> m_renderer;
    RenderMode m_renderMode = RenderMode::Karaoke;
    QTimer m_returnTimer;
};
