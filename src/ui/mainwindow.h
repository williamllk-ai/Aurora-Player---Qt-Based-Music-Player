#pragma once

#include "services/libraryrepository.h"

#include <QMainWindow>
#include <QSettings>

class Playlist;
class PlayerController;
class Transcoder;
class WaveformAnalyzer;
class LyricsWidget;
class WaveformWidget;
class TurntableWidget;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QPushButton;
class QSlider;
class QSplitter;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;
class QResizeEvent;
class QTimer;
class VideoSurfaceWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void importDirectory(const QString &directory);
    void startDemoPlayback(qint64 seekPositionMs = 15000);
    void pauseDemoPlayback();
    void showDemoLyricsBrowsing();
    void showDemoPlaylistPopup();
    void showDemoLibraryAwayFromCurrent();
    void showDemoMv();
    void startDemoTranscode(const QString &outputDirectory);
    bool saveScreenshot(const QString &path);
    bool saveDesktopScreenshot(const QString &path);
    bool uiContractValid() const;

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void chooseFolder();
    void rescanLibrary();
    void refreshTrackList();
    void playListItem(QListWidgetItem *item);
    void playTrack(int index, bool autoPlay = true);
    void playPrevious();
    void playNext();
    void playAutomaticNext();
    void onPositionChanged(qint64 positionMs);
    void onDurationChanged(qint64 durationMs);
    void onMetadataChanged(const QString &title, const QString &artist,
                           const QString &album, const QImage &cover);
    void toggleMediaVersion();
    void adjustLyrics(qint64 deltaMs);
    void showTranscodeDialog();
    void createPlaylist();
    void addSelectionToPlaylist();
    void moveSelectionToPlaylist();
    void removeSelectionFromPlaylist();
    void deleteCurrentPlaylist();
    void resetLibrary();
    void toggleTheme();
    void toggleLyricsRenderer();

private:
    void setupUi();
    void connectSignals();
    void loadLibrary();
    void persistLibrary();
    void restoreSession();
    void saveSession();
    void applyTheme(const QString &theme);
    void updateMediaIcons();
    void updateResponsiveLayout();
    void updateTrackListPlaybackState();
    void updateLocateCurrentButton();
    void locateCurrentTrack();
    void beginVideoReveal(const QString &sourcePath, bool resumePlayback);
    void revealVideo();
    void cancelVideoReveal();
    void updateModeButton();
    void updateLyricsOffsetLabel();
    void updateNowPlaying(const Track *track);
    void updateMediaVersionButton(const Track *track);
    void applyPendingMediaSwitch();
    void updatePlaylistSelector();
    QSet<QString> activeCollectionPaths() const;
    QStringList selectedTrackPaths() const;
    static QString formatTime(qint64 milliseconds);

    Playlist *m_playlist = nullptr;
    LibraryRepository *m_repository = nullptr;
    PlayerController *m_player = nullptr;
    Transcoder *m_transcoder = nullptr;
    WaveformAnalyzer *m_waveformAnalyzer = nullptr;
    LibraryData m_data;
    QSettings m_settings;
    bool m_loading = false;
    bool m_sliderDragging = false;
    bool m_playingMv = false;
    bool m_resumeAfterMediaSwitch = false;
    bool m_waitingForVideoFrame = false;
    bool m_videoRevealArmed = false;
    bool m_pauseAfterVideoReveal = false;
    qint64 m_restorePositionMs = -1;
    qint64 m_mediaSwitchPositionMs = -1;
    QString m_theme = "dark";
    QString m_videoRevealSource;

    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_playlistSelector = nullptr;
    QListWidget *m_trackList = nullptr;
    QLabel *m_libraryCountLabel = nullptr;
    QToolButton *m_locateCurrentButton = nullptr;
    TurntableWidget *m_turntableWidget = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistAlbumLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_lyricsOffsetLabel = nullptr;
    QLabel *m_transcodeStatusLabel = nullptr;
    QLabel *m_nowPlayingLabel = nullptr;
    QSplitter *m_splitter = nullptr;
    QVBoxLayout *m_playerLayout = nullptr;
    QStackedWidget *m_mediaStack = nullptr;
    VideoSurfaceWidget *m_videoWidget = nullptr;
    QWidget *m_videoLoadingPage = nullptr;
    QLabel *m_videoLoadingLabel = nullptr;
    QTimer *m_videoRevealTimer = nullptr;
    WaveformWidget *m_waveformWidget = nullptr;
    LyricsWidget *m_lyricsWidget = nullptr;
    QSlider *m_progressSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QComboBox *m_rpmSelector = nullptr;
    QToolButton *m_previousButton = nullptr;
    QToolButton *m_playButton = nullptr;
    QToolButton *m_stopButton = nullptr;
    QToolButton *m_nextButton = nullptr;
    QPushButton *m_modeButton = nullptr;
    QPushButton *m_mediaVersionButton = nullptr;
    QPushButton *m_rendererButton = nullptr;
    QPushButton *m_themeButton = nullptr;
    QPushButton *m_removeFromListButton = nullptr;
    QPushButton *m_deleteListButton = nullptr;
    QProgressBar *m_transcodeProgress = nullptr;
};
