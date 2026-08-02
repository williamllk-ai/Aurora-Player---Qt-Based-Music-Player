#include "ui/mainwindow.h"
#include "services/transcoder.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QSettings>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName("SJTU");
    QCoreApplication::setApplicationName("AuroraPlayer");
    QCoreApplication::setApplicationVersion("1.1.1");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    application.setStyle("Fusion");

    QFont font("Segoe UI");
    font.setPointSize(10);
    application.setFont(font);

    const QStringList arguments = application.arguments();
    const int transcodeIndex = arguments.indexOf("--transcode-smoke");
    if (transcodeIndex >= 0 && transcodeIndex + 2 < arguments.size()) {
        Transcoder transcoder;
        QObject::connect(&transcoder, &Transcoder::batchFinished, &application,
                         [&application](bool success, const QString &) { application.exit(success ? 0 : 2); });
        QTimer::singleShot(30000, &application, [&application] { application.exit(3); });
        transcoder.startBatch({arguments.at(transcodeIndex + 1)}, arguments.at(transcodeIndex + 2), {});
        return application.exec();
    }

    MainWindow window;
    const QString requestedWindowSize = qEnvironmentVariable("AURORA_WINDOW_SIZE").trimmed();
    const QStringList sizeParts = requestedWindowSize.toLower().split('x');
    if (sizeParts.size() == 2) {
        bool widthOk = false;
        bool heightOk = false;
        const int requestedWidth = sizeParts.at(0).toInt(&widthOk);
        const int requestedHeight = sizeParts.at(1).toInt(&heightOk);
        if (widthOk && heightOk)
            window.resize(qMax(window.minimumWidth(), requestedWidth),
                          qMax(window.minimumHeight(), requestedHeight));
    }
    const QString demoDirectory = qEnvironmentVariable("AURORA_DEMO_DIR");
    if (!demoDirectory.isEmpty())
        window.importDirectory(demoDirectory);
    window.show();

    if (!demoDirectory.isEmpty() && qEnvironmentVariableIsSet("AURORA_DEMO_AUTOPLAY")) {
        bool seekOk = false;
        const qint64 requestedSeek = qEnvironmentVariableIntValue("AURORA_DEMO_SEEK_MS", &seekOk);
        window.startDemoPlayback(seekOk ? requestedSeek : 15000);
    }
    if (qEnvironmentVariableIsSet("AURORA_DEMO_BROWSE"))
        QTimer::singleShot(1700, &window, [&window] { window.showDemoLyricsBrowsing(); });
    if (qEnvironmentVariableIsSet("AURORA_DEMO_PLAYLIST_POPUP"))
        QTimer::singleShot(1500, &window, [&window] { window.showDemoPlaylistPopup(); });
    if (qEnvironmentVariableIsSet("AURORA_DEMO_SCROLL_LIBRARY"))
        QTimer::singleShot(1500, &window, [&window] { window.showDemoLibraryAwayFromCurrent(); });
    if (qEnvironmentVariableIsSet("AURORA_DEMO_PAUSE_BEFORE_MV"))
        QTimer::singleShot(1500, &window, [&window] { window.pauseDemoPlayback(); });
    if (qEnvironmentVariableIsSet("AURORA_DEMO_MV"))
        QTimer::singleShot(1900, &window, [&window] { window.showDemoMv(); });
    const QString demoTranscodeDirectory = qEnvironmentVariable("AURORA_DEMO_TRANSCODE_DIR");
    if (!demoTranscodeDirectory.isEmpty())
        QTimer::singleShot(300, &window, [&window, demoTranscodeDirectory] {
            window.startDemoTranscode(demoTranscodeDirectory);
        });
    if (qEnvironmentVariableIsSet("AURORA_DEMO_PAUSE"))
        QTimer::singleShot(2100, &window, [&window] { window.pauseDemoPlayback(); });
    if (arguments.contains("--smoke-test")) {
        if (!window.uiContractValid())
            return 4;
        QTimer::singleShot(900, &application, &QApplication::quit);
    }
    const int screenshotIndex = arguments.indexOf("--screenshot");
    if (screenshotIndex >= 0 && screenshotIndex + 1 < arguments.size()) {
        const QString outputPath = QDir::current().absoluteFilePath(arguments.at(screenshotIndex + 1));
        bool delayOk = false;
        const int requestedDelay = qEnvironmentVariableIntValue("AURORA_SCREENSHOT_DELAY_MS", &delayOk);
        const int screenshotDelay = delayOk ? qBound(1000, requestedDelay, 30000) : 3200;
        QTimer::singleShot(screenshotDelay, &application, [&window, outputPath, &application] {
            if (qEnvironmentVariableIsSet("AURORA_SCREENSHOT_DESKTOP"))
                window.saveDesktopScreenshot(outputPath);
            else
                window.saveScreenshot(outputPath);
            application.quit();
        });
    }
    return application.exec();
}
