#pragma once

#include <QColor>
#include <QRectF>
#include <QString>

class QPainter;

struct LyricPaintContext
{
    QRectF rect;
    QString text;
    QString translation;
    bool current = false;
    bool selected = false;
    qreal progress = 0.0;
    qreal opacity = 1.0;
};

class LyricsRenderer
{
public:
    virtual ~LyricsRenderer() = default;
    virtual void drawLine(QPainter &painter, const LyricPaintContext &context) const = 0;
    virtual QString name() const = 0;
};

class ClassicLyricsRenderer final : public LyricsRenderer
{
public:
    void drawLine(QPainter &painter, const LyricPaintContext &context) const override;
    QString name() const override;
};

class KaraokeLyricsRenderer final : public LyricsRenderer
{
public:
    void drawLine(QPainter &painter, const LyricPaintContext &context) const override;
    QString name() const override;
};
