#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QTimer>
#include <QWidget>

class QPropertyAnimation;

class TurntableWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal armProgress READ armProgress WRITE setArmProgress)

public:
    explicit TurntableWidget(QWidget *parent = nullptr);
    QSize sizeHint() const override;

    void setCoverImage(const QImage &image);
    void setFallbackText(const QString &text);
    void setPlaying(bool playing);
    bool isPlaying() const;

    qreal rotationAngle() const;
    qreal armProgress() const;
    void setArmProgress(qreal progress);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void advanceRotation();
    void drawRecord(QPainter &painter, const QPointF &center, qreal radius);
    void drawTonearm(QPainter &painter, const QPointF &recordCenter, qreal recordRadius);

    QImage m_cover;
    QString m_fallbackText = "AURORA";
    QTimer m_rotationTimer;
    QElapsedTimer m_elapsed;
    QPropertyAnimation *m_armAnimation = nullptr;
    qreal m_rotationAngle = 0.0;
    qreal m_armProgress = 0.0;
    bool m_playing = false;
};

