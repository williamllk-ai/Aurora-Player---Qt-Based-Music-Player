#include "lyrics/lrcparser.h"
#include "ui/lyricswidget.h"
#include "ui/turntablewidget.h"
#include "ui/videosurfacewidget.h"

#include <QSignalSpy>
#include <QVideoWidget>
#include <QtTest>
#include <cmath>

class LyricsWidgetTests : public QObject
{
    Q_OBJECT
private slots:
    void dragShowsBrowserAndCenterButtonSeeks();
    void browserReturnsToPlaybackAfterTimeout();
    void turntableRotatesAndMovesTonearmWithPlayback();
    void turntableRpmMatchesRotationAndThemeChangesDeck();
    void videoSurfaceUsesNativeVideoWidget();
};

namespace {
LyricsDocument demoDocument()
{
    LyricsDocument document;
    document.lines = {
        {0, "Line zero", {}},
        {1000, "Line one", {}},
        {2000, "Line two", "Translated line two"},
        {3000, "Line three", {}},
        {4000, "Line four", {}},
        {5000, "Line five", {}}
    };
    return document;
}

void dragUp(LyricsWidget &widget)
{
    const QPoint start(widget.width() / 2, widget.height() / 2 + 60);
    const QPoint end(widget.width() / 2, widget.height() / 2 - 60);
    QTest::mousePress(&widget, Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(&widget, end, 30);
    QTest::mouseRelease(&widget, Qt::LeftButton, Qt::NoModifier, end);
}
}

void LyricsWidgetTests::dragShowsBrowserAndCenterButtonSeeks()
{
    LyricsWidget widget;
    widget.resize(430, 560);
    widget.setDocument(demoDocument());
    widget.setPosition(2100);
    widget.show();
    QCoreApplication::processEvents();

    QSignalSpy browsingSpy(&widget, &LyricsWidget::browsingChanged);
    QSignalSpy seekSpy(&widget, &LyricsWidget::seekRequested);
    dragUp(widget);
    QCOMPARE(browsingSpy.count(), 1);
    QCOMPARE(browsingSpy.first().first().toBool(), true);

    const QPoint centerButton(widget.width() - 38, widget.height() / 2);
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, centerButton);
    QCOMPARE(seekSpy.count(), 1);
    QVERIFY(seekSpy.first().first().toLongLong() >= 3000);
    QCOMPARE(browsingSpy.last().first().toBool(), false);
}

void LyricsWidgetTests::browserReturnsToPlaybackAfterTimeout()
{
    LyricsWidget widget;
    widget.resize(430, 560);
    widget.setDocument(demoDocument());
    widget.setPosition(2100);
    widget.show();
    QCoreApplication::processEvents();

    QSignalSpy browsingSpy(&widget, &LyricsWidget::browsingChanged);
    dragUp(widget);
    QCOMPARE(browsingSpy.count(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(browsingSpy.count() >= 2, 3800);
    QCOMPARE(browsingSpy.last().first().toBool(), false);
}

void LyricsWidgetTests::turntableRotatesAndMovesTonearmWithPlayback()
{
    TurntableWidget turntable;
    turntable.resize(520, 320);
    turntable.show();
    QCoreApplication::processEvents();

    turntable.setPlaying(true);
    QTest::qWait(220);
    QVERIFY(turntable.rotationAngle() > 0.5);
    QVERIFY(turntable.armProgress() > 0.05);
    QTRY_VERIFY_WITH_TIMEOUT(turntable.armProgress() > 0.95, 800);

    turntable.setPlaying(false);
    const qreal pausedAngle = turntable.rotationAngle();
    QTest::qWait(160);
    QVERIFY(std::abs(turntable.rotationAngle() - pausedAngle) < 0.05);
    QTRY_VERIFY_WITH_TIMEOUT(turntable.armProgress() < 0.05, 800);
}

void LyricsWidgetTests::turntableRpmMatchesRotationAndThemeChangesDeck()
{
    TurntableWidget turntable;
    turntable.resize(520, 320);
    turntable.setRotationSpeedRpm(6.0);
    QCOMPARE(turntable.rotationSpeedRpm(), 6.0);
    turntable.show();
    QCoreApplication::processEvents();

    turntable.setPlaying(true);
    QTest::qWait(220);
    const qreal expectedDegrees = 6.0 * 360.0 * 0.220 / 60.0;
    QVERIFY(std::abs(turntable.rotationAngle() - expectedDegrees) < 2.0);
    turntable.setPlaying(false);

    QImage dark(turntable.size(), QImage::Format_ARGB32_Premultiplied);
    dark.fill(Qt::transparent);
    turntable.render(&dark);
    turntable.setLightTheme(true);
    QImage light(turntable.size(), QImage::Format_ARGB32_Premultiplied);
    light.fill(Qt::transparent);
    turntable.render(&light);
    QVERIFY(qGray(light.pixel(16, 16)) > qGray(dark.pixel(16, 16)) + 70);
}

void LyricsWidgetTests::videoSurfaceUsesNativeVideoWidget()
{
    VideoSurfaceWidget surface;
    QVERIFY(qobject_cast<QVideoWidget *>(&surface) != nullptr);
    QVERIFY(surface.videoSink() != nullptr);
}

QTEST_MAIN(LyricsWidgetTests)
#include "test_lyricswidget.moc"
