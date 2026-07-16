#include "ui/lyricsrenderer.h"

#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QTextOption>

namespace {
QFont lyricFont(bool active, bool translation = false)
{
    QFont font("Segoe UI");
    font.setPixelSize(translation ? (active ? 15 : 13) : (active ? 20 : 15));
    font.setWeight(!translation && active ? QFont::DemiBold : QFont::Normal);
    return font;
}

QFont fittedFont(const QFont &source, const QString &text, qreal width)
{
    QFont font = source;
    while (font.pixelSize() > 12 && QFontMetrics(font).horizontalAdvance(text) > width)
        font.setPixelSize(font.pixelSize() - 1);
    return font;
}

void drawCenteredText(QPainter &painter, const QRectF &rect, const QString &text)
{
    QTextOption option(Qt::AlignCenter);
    option.setWrapMode(QTextOption::NoWrap);
    painter.drawText(rect, text, option);
}

struct BilingualLayout
{
    QRectF primary;
    QRectF translation;
};

BilingualLayout lineLayout(const LyricPaintContext &context)
{
    if (context.translation.isEmpty())
        return {context.rect, {}};
    const qreal primaryHeight = context.rect.height() * 0.56;
    return {
        QRectF(context.rect.left(), context.rect.top(), context.rect.width(), primaryHeight),
        QRectF(context.rect.left(), context.rect.top() + primaryHeight - 2.0,
               context.rect.width(), context.rect.height() - primaryHeight + 2.0)
    };
}

void drawKaraokeOverlay(QPainter &painter, const QRectF &rect, const QString &text,
                        const QFont &font, qreal progress, const QBrush &brush)
{
    if (text.isEmpty())
        return;
    painter.save();
    painter.setFont(font);
    const QFontMetricsF metrics(font);
    const qreal textWidth = qMin<qreal>(rect.width(), metrics.horizontalAdvance(text));
    const qreal textLeft = rect.center().x() - textWidth / 2.0;
    painter.setClipRect(QRectF(textLeft, rect.top(), textWidth * progress, rect.height()));
    painter.setPen(QPen(brush, 1.0));
    drawCenteredText(painter, rect, text);
    painter.restore();
}
}

void ClassicLyricsRenderer::drawLine(QPainter &painter, const LyricPaintContext &context) const
{
    painter.save();
    painter.setOpacity(context.opacity);
    const BilingualLayout layout = lineLayout(context);
    const bool active = context.current || context.selected;
    painter.setFont(fittedFont(lyricFont(active), context.text, layout.primary.width()));
    painter.setPen(context.current ? QColor("#B8A7FF")
                                   : context.selected ? QColor("#FFFFFF")
                                                      : QColor("#9194A7"));
    drawCenteredText(painter, layout.primary, context.text);
    if (!context.translation.isEmpty()) {
        painter.setFont(fittedFont(lyricFont(active, true), context.translation,
                                   layout.translation.width()));
        painter.setPen(context.current ? QColor("#A590FA")
                                       : context.selected ? QColor("#D9D7E4")
                                                          : QColor("#6F7284"));
        drawCenteredText(painter, layout.translation, context.translation);
    }
    painter.restore();
}

QString ClassicLyricsRenderer::name() const { return "Classic"; }

void KaraokeLyricsRenderer::drawLine(QPainter &painter, const LyricPaintContext &context) const
{
    painter.save();
    painter.setOpacity(context.opacity);
    const BilingualLayout layout = lineLayout(context);
    const bool active = context.current || context.selected;
    const QFont primaryFont = fittedFont(lyricFont(active), context.text, layout.primary.width());
    const QFont translationFont = fittedFont(lyricFont(active, true), context.translation,
                                             layout.translation.width());
    painter.setFont(primaryFont);
    painter.setPen(context.current ? QColor("#5D6071")
                                   : context.selected ? QColor("#FFFFFF")
                                                      : QColor("#85889B"));
    drawCenteredText(painter, layout.primary, context.text);
    if (!context.translation.isEmpty()) {
        painter.setFont(translationFont);
        painter.setPen(context.current ? QColor("#505365")
                                       : context.selected ? QColor("#D9D7E4")
                                                          : QColor("#666979"));
        drawCenteredText(painter, layout.translation, context.translation);
    }

    if (context.current) {
        const qreal progress = qBound<qreal>(0.0, context.progress, 1.0);
        QLinearGradient gradient(context.rect.topLeft(), context.rect.topRight());
        gradient.setColorAt(0.0, QColor("#7C5CFC"));
        gradient.setColorAt(0.55, QColor("#D16BA5"));
        gradient.setColorAt(1.0, QColor("#FFB86C"));
        drawKaraokeOverlay(painter, layout.primary, context.text, primaryFont,
                            progress, QBrush(gradient));
        drawKaraokeOverlay(painter, layout.translation, context.translation, translationFont,
                            progress, QBrush(gradient));
    }
    painter.restore();
}

QString KaraokeLyricsRenderer::name() const { return "Karaoke"; }
