#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QRectF>
#include <QTimer>
#include <QWidget>

class QPropertyAnimation;
class QMouseEvent;
class QWheelEvent;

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
    void setLightTheme(bool lightTheme);
    void setRotationSpeedRpm(qreal rpm);
    bool isPlaying() const;
    bool isLightTheme() const;

    qreal rotationAngle() const;
    qreal armProgress() const;
    qreal rotationSpeedRpm() const;
    void setArmProgress(qreal progress);

signals:
    void rotationSpeedChanged(qreal rpm);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void advanceRotation();
    void cycleRotationSpeed(int direction = 1);
    QRectF rpmControlRect() const;
    QString rpmLabel() const;
    void drawRecord(QPainter &painter, const QPointF &center, qreal radius);
    void drawTonearm(QPainter &painter, const QPointF &recordCenter, qreal recordRadius);

    QImage m_cover;
    QString m_fallbackText = "AURORA";
    QTimer m_rotationTimer;
    QElapsedTimer m_elapsed;
    QPropertyAnimation *m_armAnimation = nullptr;
    qreal m_rotationAngle = 0.0;
    qreal m_armProgress = 0.0;
    qreal m_rotationSpeedRpm = 3.0;
    bool m_playing = false;
    bool m_lightTheme = false;
};
