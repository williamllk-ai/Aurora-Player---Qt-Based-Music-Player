#include "ui/mainwindow.h"

#include "lyrics/lrcparser.h"
#include "model/playlist.h"
#include "player/playercontroller.h"
#include "services/transcoder.h"
#include "services/waveformanalyzer.h"
#include "ui/lyricswidget.h"
#include "ui/waveformwidget.h"
#include "ui/turntablewidget.h"

#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QToolButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QVideoWidget>

namespace {
QFrame *panel(QWidget *parent = nullptr)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName("panel");
    return frame;
}

QToolButton *toolButton(QStyle::StandardPixmap icon, const QString &tooltip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setIcon(parent->style()->standardIcon(icon));
    button->setToolTip(tooltip);
    button->setIconSize(QSize(22, 22));
    button->setFixedSize(44, 44);
    return button;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_playlist(new Playlist(this)),
      m_repository(new LibraryRepository(this)),
      m_player(new PlayerController(this)),
      m_transcoder(new Transcoder(this)),
      m_waveformAnalyzer(new WaveformAnalyzer(this)),
      m_settings("SJTU", "AuroraPlayer")
{
    setupUi();
    connectSignals();
    loadLibrary();
    restoreSession();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setWindowTitle("Aurora Player");
    resize(1360, 820);
    setMinimumSize(1060, 680);

    auto *central = new QWidget(this);
    central->setObjectName("centralWidget");
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(14);

    auto *header = new QHBoxLayout;
    auto *brand = new QLabel("AURORA  /  MUSIC PLAYER", central);
    brand->setObjectName("brandLabel");
    header->addWidget(brand);
    header->addStretch();
    m_rendererButton = new QPushButton("Lyrics: Karaoke", central);
    m_rendererButton->setToolTip("Switch the polymorphic lyrics renderer");
    m_themeButton = new QPushButton("Light theme", central);
    header->addWidget(m_rendererButton);
    header->addWidget(m_themeButton);
    root->addLayout(header);

    auto *splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setChildrenCollapsible(false);

    auto *libraryPanel = panel(splitter);
    auto *libraryLayout = new QVBoxLayout(libraryPanel);
    libraryLayout->setContentsMargins(14, 14, 14, 14);
    auto *libraryHeader = new QHBoxLayout;
    auto *libraryTitle = new QLabel("LIBRARY", libraryPanel);
    libraryTitle->setObjectName("sectionLabel");
    m_libraryCountLabel = new QLabel("0 tracks", libraryPanel);
    m_libraryCountLabel->setObjectName("mutedLabel");
    libraryHeader->addWidget(libraryTitle);
    libraryHeader->addStretch();
    libraryHeader->addWidget(m_libraryCountLabel);
    libraryLayout->addLayout(libraryHeader);

    m_searchEdit = new QLineEdit(libraryPanel);
    m_searchEdit->setPlaceholderText("Search title, artist, album...");
    m_searchEdit->setClearButtonEnabled(true);
    libraryLayout->addWidget(m_searchEdit);

    m_playlistSelector = new QComboBox(libraryPanel);
    m_playlistSelector->setToolTip("Show the complete library or a custom playlist");
    m_playlistSelector->view()->setObjectName("playlistPopupView");
    m_playlistSelector->view()->window()->setObjectName("playlistPopupWindow");
    m_playlistSelector->view()->window()->setWindowFlag(Qt::NoDropShadowWindowHint, true);
    libraryLayout->addWidget(m_playlistSelector);

    m_trackList = new QListWidget(libraryPanel);
    m_trackList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_trackList->setAlternatingRowColors(false);
    m_trackList->setSpacing(3);
    m_trackList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    libraryLayout->addWidget(m_trackList, 1);

    auto *scanRow = new QHBoxLayout;
    auto *addFolder = new QPushButton("Add folder", libraryPanel);
    addFolder->setObjectName("accentButton");
    addFolder->setProperty("action", "addFolder");
    auto *rescan = new QPushButton("Rescan", libraryPanel);
    rescan->setProperty("action", "rescan");
    scanRow->addWidget(addFolder);
    scanRow->addWidget(rescan);
    libraryLayout->addLayout(scanRow);

    auto *listManageRow = new QHBoxLayout;
    auto *newList = new QPushButton("New list", libraryPanel);
    newList->setProperty("action", "newList");
    m_deleteListButton = new QPushButton("Delete list", libraryPanel);
    m_deleteListButton->setProperty("action", "deleteList");
    m_deleteListButton->setToolTip("Delete the current custom playlist without deleting media files");
    auto *resetButton = new QPushButton("Reset", libraryPanel);
    resetButton->setObjectName("dangerButton");
    resetButton->setProperty("action", "resetLibrary");
    resetButton->setToolTip("Clear the library and saved app state without deleting media files");
    listManageRow->addWidget(newList);
    listManageRow->addWidget(m_deleteListButton);
    listManageRow->addWidget(resetButton);
    libraryLayout->addLayout(listManageRow);

    auto *listActionRow = new QHBoxLayout;
    auto *addToList = new QPushButton("Add to...", libraryPanel);
    addToList->setProperty("action", "addToList");
    addToList->setToolTip("Copy selected tracks into a custom playlist");
    auto *moveToList = new QPushButton("Move to...", libraryPanel);
    moveToList->setProperty("action", "moveToList");
    moveToList->setToolTip("Move from a custom playlist; All library always keeps every track");
    m_removeFromListButton = new QPushButton("Remove", libraryPanel);
    m_removeFromListButton->setProperty("action", "removeFromList");
    m_removeFromListButton->setToolTip("Remove selected tracks from the current custom playlist only");
    listActionRow->addWidget(addToList);
    listActionRow->addWidget(moveToList);
    listActionRow->addWidget(m_removeFromListButton);
    libraryLayout->addLayout(listActionRow);

    auto *playerPanel = panel(splitter);
    auto *playerLayout = new QVBoxLayout(playerPanel);
    playerLayout->setContentsMargins(22, 18, 22, 18);
    playerLayout->setSpacing(10);
    auto *nowPlayingLabel = new QLabel("NOW PLAYING", playerPanel);
    nowPlayingLabel->setObjectName("sectionLabel");
    playerLayout->addWidget(nowPlayingLabel);

    m_mediaStack = new QStackedWidget(playerPanel);
    m_turntableWidget = new TurntableWidget(m_mediaStack);
    m_videoWidget = new QVideoWidget(m_mediaStack);
    m_mediaStack->addWidget(m_turntableWidget);
    m_mediaStack->addWidget(m_videoWidget);
    playerLayout->addWidget(m_mediaStack, 1);

    m_titleLabel = new QLabel("Choose a track", playerPanel);
    m_titleLabel->setObjectName("trackTitle");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setWordWrap(true);
    m_mediaVersionButton = new QPushButton("MV", playerPanel);
    m_mediaVersionButton->setObjectName("mvButton");
    m_mediaVersionButton->setProperty("action", "toggleMv");
    m_mediaVersionButton->setFixedHeight(28);
    m_mediaVersionButton->setToolTip("Play the paired music video");
    m_mediaVersionButton->hide();
    m_artistAlbumLabel = new QLabel("Your persisted library will appear on the left", playerPanel);
    m_artistAlbumLabel->setObjectName("mutedLabel");
    m_artistAlbumLabel->setAlignment(Qt::AlignCenter);
    auto *titleRow = new QHBoxLayout;
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(8);
    titleRow->addStretch();
    titleRow->addWidget(m_titleLabel);
    titleRow->addWidget(m_mediaVersionButton);
    titleRow->addStretch();
    playerLayout->addLayout(titleRow);
    playerLayout->addWidget(m_artistAlbumLabel);

    m_waveformWidget = new WaveformWidget(playerPanel);
    playerLayout->addWidget(m_waveformWidget);

    m_progressSlider = new QSlider(Qt::Horizontal, playerPanel);
    m_progressSlider->setRange(0, 1000);
    playerLayout->addWidget(m_progressSlider);
    m_timeLabel = new QLabel("00:00 / 00:00", playerPanel);
    m_timeLabel->setObjectName("timeLabel");
    m_timeLabel->setAlignment(Qt::AlignCenter);
    playerLayout->addWidget(m_timeLabel);

    auto *controls = new QHBoxLayout;
    controls->setAlignment(Qt::AlignCenter);
    auto *previousButton = toolButton(QStyle::SP_MediaSkipBackward, "Previous", playerPanel);
    previousButton->setProperty("action", "previous");
    m_playButton = toolButton(QStyle::SP_MediaPlay, "Play / pause", playerPanel);
    m_playButton->setObjectName("playButton");
    m_playButton->setFixedSize(54, 54);
    auto *stopButton = toolButton(QStyle::SP_MediaStop, "Stop", playerPanel);
    stopButton->setProperty("action", "stop");
    auto *nextButton = toolButton(QStyle::SP_MediaSkipForward, "Next", playerPanel);
    nextButton->setProperty("action", "next");
    controls->addWidget(previousButton);
    controls->addWidget(m_playButton);
    controls->addWidget(stopButton);
    controls->addWidget(nextButton);
    playerLayout->addLayout(controls);

    auto *settingsRow = new QHBoxLayout;
    m_modeButton = new QPushButton("List loop", playerPanel);
    m_modeButton->setToolTip("Cycle list loop, repeat one and shuffle");
    auto *volumeLabel = new QLabel("Volume", playerPanel);
    volumeLabel->setObjectName("mutedLabel");
    m_volumeSlider = new QSlider(Qt::Horizontal, playerPanel);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(m_player->volume());
    m_volumeSlider->setMaximumWidth(130);
    m_volumeSlider->setMinimumHeight(28);
    auto *transcodeButton = new QPushButton("Batch transcode", playerPanel);
    transcodeButton->setObjectName("accentButton");
    transcodeButton->setProperty("action", "transcode");
    settingsRow->addWidget(m_modeButton);
    settingsRow->addStretch();
    settingsRow->addWidget(volumeLabel);
    settingsRow->addWidget(m_volumeSlider);
    settingsRow->addWidget(transcodeButton);
    playerLayout->addLayout(settingsRow);

    m_transcodeProgress = new QProgressBar(playerPanel);
    m_transcodeProgress->setRange(0, 100);
    m_transcodeProgress->setValue(0);
    m_transcodeProgress->setTextVisible(false);
    m_transcodeProgress->hide();
    m_transcodeStatusLabel = new QLabel(playerPanel);
    m_transcodeStatusLabel->setObjectName("mutedLabel");
    m_transcodeStatusLabel->setAlignment(Qt::AlignCenter);
    m_transcodeStatusLabel->hide();
    playerLayout->addWidget(m_transcodeProgress);
    playerLayout->addWidget(m_transcodeStatusLabel);

    auto *lyricsPanel = panel(splitter);
    auto *lyricsLayout = new QVBoxLayout(lyricsPanel);
    lyricsLayout->setContentsMargins(10, 14, 10, 12);
    auto *lyricsHeader = new QHBoxLayout;
    auto *lyricsTitle = new QLabel("LYRICS", lyricsPanel);
    lyricsTitle->setObjectName("sectionLabel");
    auto *minusButton = new QPushButton("-0.5 s", lyricsPanel);
    minusButton->setProperty("action", "lyricsMinus");
    auto *plusButton = new QPushButton("+0.5 s", lyricsPanel);
    plusButton->setProperty("action", "lyricsPlus");
    m_lyricsOffsetLabel = new QLabel("Offset 0.0 s", lyricsPanel);
    m_lyricsOffsetLabel->setObjectName("mutedLabel");
    lyricsHeader->addWidget(lyricsTitle);
    lyricsHeader->addStretch();
    lyricsHeader->addWidget(minusButton);
    lyricsHeader->addWidget(plusButton);
    lyricsLayout->addLayout(lyricsHeader);
    lyricsLayout->addWidget(m_lyricsOffsetLabel);
    m_lyricsWidget = new LyricsWidget(lyricsPanel);
    lyricsLayout->addWidget(m_lyricsWidget, 1);
    auto *lyricsHint = new QLabel("Drag or scroll to browse. Use the center play button to seek.", lyricsPanel);
    lyricsHint->setObjectName("hintLabel");
    lyricsHint->setAlignment(Qt::AlignCenter);
    lyricsHint->setWordWrap(true);
    lyricsLayout->addWidget(lyricsHint);

    splitter->addWidget(libraryPanel);
    splitter->addWidget(playerPanel);
    splitter->addWidget(lyricsPanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 5);
    splitter->setStretchFactor(2, 4);
    splitter->setSizes({310, 520, 430});
    root->addWidget(splitter, 1);
    setCentralWidget(central);

    m_player->setVideoOutput(m_videoWidget);

    connect(addFolder, &QPushButton::clicked, this, &MainWindow::chooseFolder);
    connect(rescan, &QPushButton::clicked, this, &MainWindow::rescanLibrary);
    connect(newList, &QPushButton::clicked, this, &MainWindow::createPlaylist);
    connect(addToList, &QPushButton::clicked, this, &MainWindow::addSelectionToPlaylist);
    connect(moveToList, &QPushButton::clicked, this, &MainWindow::moveSelectionToPlaylist);
    connect(m_removeFromListButton, &QPushButton::clicked,
            this, &MainWindow::removeSelectionFromPlaylist);
    connect(m_deleteListButton, &QPushButton::clicked,
            this, &MainWindow::deleteCurrentPlaylist);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetLibrary);
    connect(previousButton, &QToolButton::clicked, this, &MainWindow::playPrevious);
    connect(m_playButton, &QToolButton::clicked, m_player, &PlayerController::togglePlayPause);
    connect(stopButton, &QToolButton::clicked, m_player, &PlayerController::stop);
    connect(nextButton, &QToolButton::clicked, this, &MainWindow::playNext);
    connect(m_mediaVersionButton, &QPushButton::clicked,
            this, &MainWindow::toggleMediaVersion);
    connect(transcodeButton, &QPushButton::clicked, this, &MainWindow::showTranscodeDialog);
    connect(minusButton, &QPushButton::clicked, this, [this] { adjustLyrics(-500); });
    connect(plusButton, &QPushButton::clicked, this, [this] { adjustLyrics(500); });
}

void MainWindow::connectSignals()
{
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshTrackList);
    connect(m_playlistSelector, &QComboBox::currentTextChanged, this, &MainWindow::refreshTrackList);
    connect(m_trackList, &QListWidget::itemDoubleClicked, this, &MainWindow::playListItem);
    connect(m_playlist, &Playlist::changed, this, [this] {
        if (!m_loading) {
            m_data.tracks = m_playlist->tracks();
            persistLibrary();
        }
        refreshTrackList();
    });
    connect(m_playlist, &Playlist::currentChanged, this, &MainWindow::refreshTrackList);
    connect(m_playlist, &Playlist::modeChanged, this, [this] {
        updateModeButton();
        m_settings.setValue("playbackMode", static_cast<int>(m_playlist->mode()));
    });
    connect(m_modeButton, &QPushButton::clicked, m_playlist, &Playlist::cycleMode);

    connect(m_player, &PlayerController::positionChanged, this, &MainWindow::onPositionChanged);
    connect(m_player, &PlayerController::durationChanged, this, &MainWindow::onDurationChanged);
    connect(m_player, &PlayerController::mediaReady,
            this, &MainWindow::applyPendingMediaSwitch);
    connect(m_player, &PlayerController::seekableChanged, this, [this](bool seekable) {
        if (!seekable)
            return;
        applyPendingMediaSwitch();
        if (m_restorePositionMs >= 0)
            onDurationChanged(m_player->duration());
    });
    connect(m_player, &PlayerController::playingChanged, this, [this](bool playing) {
        m_playButton->setIcon(style()->standardIcon(playing ? QStyle::SP_MediaPause : QStyle::SP_MediaPlay));
        const Track *track = m_playlist->currentTrack();
        m_turntableWidget->setPlaying(playing && !m_playingMv && track && !track->video);
        m_waveformWidget->setPlaying(playing);
    });
    connect(m_player, &PlayerController::endReached, this, &MainWindow::playAutomaticNext);
    connect(m_player, &PlayerController::errorOccurred, this, [this](const QString &message) {
        statusBar()->showMessage("Playback error: " + message, 8000);
    });
    connect(m_player, &PlayerController::metadataChanged,
            this, &MainWindow::onMetadataChanged);
    connect(m_player, &PlayerController::videoAvailableChanged, this, [this](bool available) {
        const Track *track = m_playlist->currentTrack();
        const bool videoMode = m_playingMv || (track && track->video);
        m_mediaStack->setCurrentWidget(videoMode && available
            ? static_cast<QWidget *>(m_videoWidget)
            : static_cast<QWidget *>(m_turntableWidget));
        if (videoMode && available)
            statusBar()->showMessage(m_playingMv ? "Paired MV video stream active."
                                                 : "Video stream active.",
                                     5000);
    });

    connect(m_progressSlider, &QSlider::sliderPressed, this, [this] { m_sliderDragging = true; });
    connect(m_progressSlider, &QSlider::sliderReleased, this, [this] {
        m_sliderDragging = false;
        if (m_player->duration() > 0)
            m_player->seek(m_player->duration() * m_progressSlider->value() / 1000);
    });
    connect(m_volumeSlider, &QSlider::valueChanged, m_player, &PlayerController::setVolume);
    connect(m_waveformWidget, &WaveformWidget::seekRequested, this, [this](qreal ratio) {
        if (m_player->duration() > 0)
            m_player->seek(qRound64(m_player->duration() * ratio));
    });
    connect(m_waveformAnalyzer, &WaveformAnalyzer::waveformReady,
            m_waveformWidget, &WaveformWidget::setWaveform);
    connect(m_waveformAnalyzer, &WaveformAnalyzer::analysisProgressChanged,
            m_waveformWidget, &WaveformWidget::setAnalysisProgress);
    connect(m_player, &PlayerController::audioBufferReceived,
            m_waveformAnalyzer, &WaveformAnalyzer::acceptPlaybackBuffer);
    connect(m_waveformAnalyzer, &WaveformAnalyzer::spectrumReady,
            m_waveformWidget, &WaveformWidget::setSpectrum);
    connect(m_lyricsWidget, &LyricsWidget::seekRequested, this, [this](qint64 position) {
        m_player->seek(position);
        m_player->play();
    });

    connect(m_transcoder, &Transcoder::batchStarted, this, [this](int count) {
        m_transcodeProgress->setValue(0);
        m_transcodeProgress->show();
        m_transcodeStatusLabel->setText(QString("Starting %1 file(s)...").arg(count));
        m_transcodeStatusLabel->show();
    });
    connect(m_transcoder, &Transcoder::progressChanged, this,
            [this](int overall, int, const QString &status) {
                m_transcodeProgress->setValue(overall);
                m_transcodeStatusLabel->setText(status);
            });
    connect(m_transcoder, &Transcoder::batchFinished, this,
            [this](bool success, const QString &message) {
                m_transcodeProgress->setValue(success ? 100 : m_transcodeProgress->value());
                m_transcodeStatusLabel->setText(message);
                statusBar()->showMessage(message, 10000);
            });

    connect(m_themeButton, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    connect(m_rendererButton, &QPushButton::clicked, this, &MainWindow::toggleLyricsRenderer);
}

void MainWindow::loadLibrary()
{
    m_loading = true;
    QString error;
    m_data = m_repository->load(&error);
    m_playlist->replaceTracks(m_data.tracks);
    m_loading = false;
    updatePlaylistSelector();
    refreshTrackList();
    if (!error.isEmpty())
        statusBar()->showMessage("Library load warning: " + error, 8000);
}

void MainWindow::persistLibrary()
{
    if (m_loading)
        return;
    m_data.tracks = m_playlist->tracks();
    QString error;
    if (!m_repository->save(m_data, &error))
        statusBar()->showMessage("Could not save library: " + error, 8000);
}

void MainWindow::restoreSession()
{
    const int mode = m_settings.value("playbackMode", 0).toInt();
    m_playlist->setMode(static_cast<Playlist::Mode>(qBound(0, mode, 2)));
    m_theme = m_settings.value("theme", "dark").toString();
    applyTheme(m_theme);
    const bool classic = m_settings.value("classicLyrics", false).toBool();
    m_lyricsWidget->setRenderMode(classic ? LyricsWidget::RenderMode::Classic
                                          : LyricsWidget::RenderMode::Karaoke);
    m_rendererButton->setText("Lyrics: " + m_lyricsWidget->rendererName());
    m_volumeSlider->setValue(m_settings.value("volume", 72).toInt());

    const QString lastPath = m_settings.value("lastTrack").toString();
    const int index = m_playlist->indexOfPath(lastPath);
    if (index >= 0) {
        m_restorePositionMs = m_settings.value("lastPositionMs", 0).toLongLong();
        playTrack(index, false);
    }
    updateModeButton();
}

void MainWindow::saveSession()
{
    m_settings.setValue("theme", m_theme);
    m_settings.setValue("volume", m_volumeSlider->value());
    m_settings.setValue("classicLyrics", m_lyricsWidget->renderMode() == LyricsWidget::RenderMode::Classic);
    if (m_playlist->currentTrack()) {
        m_settings.setValue("lastTrack", m_playlist->currentTrack()->path);
        m_settings.setValue("lastPositionMs", m_player->position());
    }
    m_settings.sync();
    persistLibrary();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSession();
    QMainWindow::closeEvent(event);
}

void MainWindow::chooseFolder()
{
    const QString directory = QFileDialog::getExistingDirectory(this, "Add music folder");
    if (!directory.isEmpty())
        importDirectory(directory);
}

void MainWindow::importDirectory(const QString &directory)
{
    if (!QDir(directory).exists())
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const QVector<Track> found = LibraryRepository::scanDirectory(directory);
    const int added = m_playlist->addTracks(found);
    if (!m_data.roots.contains(QDir(directory).absolutePath(), Qt::CaseInsensitive))
        m_data.roots.push_back(QDir(directory).absolutePath());
    m_data.tracks = m_playlist->tracks();
    persistLibrary();
    QApplication::restoreOverrideCursor();
    statusBar()->showMessage(QString("Scan complete: %1 found, %2 added").arg(found.size()).arg(added), 6000);
}

void MainWindow::rescanLibrary()
{
    if (m_data.roots.isEmpty()) {
        chooseFolder();
        return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QVector<Track> scanned;
    for (const QString &root : m_data.roots) {
        for (Track track : LibraryRepository::scanDirectory(root)) {
            const int oldIndex = m_playlist->indexOfPath(track.path);
            if (const Track *oldTrack = m_playlist->trackAt(oldIndex)) {
                track.title = oldTrack->title;
                track.artist = oldTrack->artist;
                track.album = oldTrack->album;
                track.durationMs = oldTrack->durationMs;
            }
            bool duplicate = false;
            for (const Track &existing : scanned) {
                if (existing.path.compare(track.path, Qt::CaseInsensitive) == 0) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
                scanned.push_back(track);
        }
    }
    m_playlist->replaceTracks(scanned);
    m_data.tracks = scanned;
    persistLibrary();
    QApplication::restoreOverrideCursor();
    statusBar()->showMessage(QString("Rescan complete: %1 track(s)").arg(scanned.size()), 6000);
}

QSet<QString> MainWindow::activeCollectionPaths() const
{
    if (!m_playlistSelector || m_playlistSelector->currentIndex() <= 0)
        return {};
    const QString name = m_playlistSelector->currentText();
    const QStringList paths = m_data.customPlaylists.value(name);
    return QSet<QString>(paths.cbegin(), paths.cend());
}

void MainWindow::refreshTrackList()
{
    if (!m_trackList)
        return;
    const bool customCollection = m_playlistSelector->currentIndex() > 0;
    m_removeFromListButton->setEnabled(customCollection);
    m_deleteListButton->setEnabled(customCollection);
    const QSet<QString> allowed = activeCollectionPaths();
    const QVector<int> indices = customCollection && allowed.isEmpty()
        ? QVector<int>{}
        : m_playlist->filteredIndices(m_searchEdit->text(), allowed);
    m_trackList->clear();
    for (int index : indices) {
        const Track *track = m_playlist->trackAt(index);
        if (!track)
            continue;
        QString text = track->displayTitle();
        if (track->hasPairedVideo())
            text += "  · MV";
        else if (track->video)
            text += "  · VIDEO";
        const QString subtitle = track->displaySubtitle();
        if (!subtitle.isEmpty())
            text += "\n" + subtitle;
        auto *item = new QListWidgetItem(text, m_trackList);
        item->setData(Qt::UserRole, index);
        QString tooltip = track->video ? "Video: " : "Audio: ";
        tooltip += track->path;
        if (track->hasPairedVideo())
            tooltip += "\nMV: " + track->mvPath;
        item->setToolTip(tooltip);
        item->setSizeHint(QSize(0, subtitle.isEmpty() ? 42 : 56));
        if (index == m_playlist->currentIndex()) {
            item->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
            item->setSelected(true);
        }
    }
    m_libraryCountLabel->setText(QString("%1 / %2 tracks").arg(indices.size()).arg(m_playlist->count()));
}

void MainWindow::playListItem(QListWidgetItem *item)
{
    if (item)
        playTrack(item->data(Qt::UserRole).toInt());
}

void MainWindow::playTrack(int index, bool autoPlay)
{
    const Track *track = m_playlist->trackAt(index);
    if (!track)
        return;
    m_playingMv = false;
    m_mediaSwitchPositionMs = -1;
    m_resumeAfterMediaSwitch = false;
    m_playlist->setCurrentIndex(index);
    m_player->load(track->path);
    updateNowPlaying(track);
    updateMediaVersionButton(track);

    const QString lrcPath = LrcParser::matchingLrcPath(track->path);
    LyricsDocument lyrics;
    if (QFileInfo::exists(lrcPath)) {
        QString error;
        lyrics = LrcParser::parseFile(lrcPath, &error);
        if (!error.isEmpty())
            statusBar()->showMessage("Lyrics warning: " + error, 5000);
    }
    m_lyricsWidget->setUserOffset(m_data.lyricOffsets.value(track->path, 0));
    m_lyricsWidget->setDocument(lyrics);
    updateLyricsOffsetLabel();
    m_waveformWidget->setWaveform({});
    m_waveformWidget->setSpectrum({});
    m_waveformAnalyzer->analyze(track->path);
    m_mediaStack->setCurrentWidget(track->video ? static_cast<QWidget *>(m_videoWidget)
                                                : static_cast<QWidget *>(m_turntableWidget));
    if (autoPlay)
        m_player->play();
    refreshTrackList();
}

void MainWindow::playPrevious()
{
    playTrack(m_playlist->previousIndex());
}

void MainWindow::playNext()
{
    if (m_playlist->mode() == Playlist::Mode::RepeatOne && m_playlist->count() > 0)
        playTrack((m_playlist->currentIndex() + 1 + m_playlist->count()) % m_playlist->count());
    else
        playTrack(m_playlist->nextIndex());
}

void MainWindow::playAutomaticNext()
{
    playTrack(m_playlist->nextIndex());
}

void MainWindow::onPositionChanged(qint64 positionMs)
{
    const qint64 duration = m_player->duration();
    if (!m_sliderDragging && duration > 0)
        m_progressSlider->setValue(static_cast<int>(positionMs * 1000 / duration));
    m_timeLabel->setText(formatTime(positionMs) + " / " + formatTime(duration));
    m_waveformWidget->setProgress(duration > 0 ? positionMs / static_cast<qreal>(duration) : 0.0);
    m_lyricsWidget->setPosition(positionMs);
}

void MainWindow::onDurationChanged(qint64 durationMs)
{
    if (!m_playingMv) {
        if (Track *track = const_cast<Track *>(m_playlist->currentTrack())) {
            if (durationMs > 0 && track->durationMs != durationMs) {
                Track updated = *track;
                updated.durationMs = durationMs;
                m_playlist->updateTrack(m_playlist->currentIndex(), updated);
            }
        }
    }
    applyPendingMediaSwitch();
    if (m_restorePositionMs >= 0 && durationMs > 0 && m_player->isSeekable()) {
        const qint64 position = qMin(m_restorePositionMs, qMax<qint64>(0, durationMs - 1000));
        m_restorePositionMs = -1;
        m_player->seek(position);
        const QString source = m_player->sourcePath();
        QTimer::singleShot(160, this, [this, position, source] {
            if (m_player->sourcePath() == source)
                m_player->seek(position);
        });
    }
    onPositionChanged(m_player->position());
}

void MainWindow::onMetadataChanged(const QString &title, const QString &artist,
                                   const QString &album, const QImage &cover)
{
    if (m_playingMv)
        return;
    const int index = m_playlist->currentIndex();
    const Track *current = m_playlist->trackAt(index);
    if (!current)
        return;
    Track updated = *current;
    if (!title.trimmed().isEmpty())
        updated.title = title.trimmed();
    updated.artist = artist.trimmed();
    updated.album = album.trimmed();
    m_playlist->updateTrack(index, updated);
    updateNowPlaying(&updated);
    if (!cover.isNull()) {
        m_turntableWidget->setCoverImage(cover);
    }
}

void MainWindow::toggleMediaVersion()
{
    const Track *track = m_playlist->currentTrack();
    if (!track || !track->hasPairedVideo())
        return;
    if (!QFileInfo::exists(track->mvPath)) {
        statusBar()->showMessage("The paired MV file is missing. Use Rescan to refresh the library.", 7000);
        updateMediaVersionButton(track);
        return;
    }

    m_resumeAfterMediaSwitch = m_player->isPlaying();
    m_mediaSwitchPositionMs = m_player->position();
    m_playingMv = !m_playingMv;
    m_player->load(m_playingMv ? track->mvPath : track->path);
    m_mediaStack->setCurrentWidget(m_playingMv
        ? static_cast<QWidget *>(m_videoWidget)
        : static_cast<QWidget *>(m_turntableWidget));
    m_turntableWidget->setPlaying(!m_playingMv && m_resumeAfterMediaSwitch);
    updateMediaVersionButton(track);
    statusBar()->showMessage(m_playingMv
        ? "Switched to the paired MV at the current position."
        : "Switched back to the audio turntable at the current position.",
        5000);
}

void MainWindow::updateMediaVersionButton(const Track *track)
{
    const bool available = track && track->hasPairedVideo() && QFileInfo::exists(track->mvPath);
    m_mediaVersionButton->setVisible(available);
    if (!available) {
        m_playingMv = false;
        return;
    }
    m_mediaVersionButton->setText(m_playingMv ? "Audio" : "MV");
    m_mediaVersionButton->setToolTip(m_playingMv
        ? "Switch back to the audio track and rotating turntable"
        : "Play the paired music video at the current position");
    m_mediaVersionButton->setProperty("mvActive", m_playingMv);
    m_mediaVersionButton->style()->unpolish(m_mediaVersionButton);
    m_mediaVersionButton->style()->polish(m_mediaVersionButton);
}

void MainWindow::applyPendingMediaSwitch()
{
    if (m_mediaSwitchPositionMs < 0 || m_player->duration() <= 0 || !m_player->isSeekable())
        return;
    const qint64 position = qMin(m_mediaSwitchPositionMs,
                                 qMax<qint64>(0, m_player->duration() - 250));
    const bool resume = m_resumeAfterMediaSwitch;
    m_mediaSwitchPositionMs = -1;
    m_resumeAfterMediaSwitch = false;
    m_player->seek(position);
    if (resume)
        m_player->play();
    const QString source = m_player->sourcePath();
    QTimer::singleShot(160, this, [this, position, source] {
        if (m_player->sourcePath() == source)
            m_player->seek(position);
    });
}

void MainWindow::updateNowPlaying(const Track *track)
{
    if (!track)
        return;
    m_titleLabel->setText(track->displayTitle());
    const QString subtitle = track->displaySubtitle();
    m_artistAlbumLabel->setText(subtitle.isEmpty() ? QFileInfo(track->path).fileName() : subtitle);
    m_turntableWidget->setCoverImage({});
    m_turntableWidget->setFallbackText(track->displayTitle());
}

void MainWindow::adjustLyrics(qint64 deltaMs)
{
    const Track *track = m_playlist->currentTrack();
    if (!track)
        return;
    const qint64 offset = qBound<qint64>(-30000LL, m_lyricsWidget->userOffset() + deltaMs, 30000LL);
    m_lyricsWidget->setUserOffset(offset);
    m_data.lyricOffsets.insert(track->path, offset);
    persistLibrary();
    updateLyricsOffsetLabel();
}

void MainWindow::updateLyricsOffsetLabel()
{
    m_lyricsOffsetLabel->setText(QString("Offset %1 s (saved per track)")
                                 .arg(m_lyricsWidget->userOffset() / 1000.0, 0, 'f', 1));
}

void MainWindow::showTranscodeDialog()
{
    QStringList inputs = selectedTrackPaths();
    if (inputs.isEmpty() && m_playlist->currentTrack())
        inputs << m_playlist->currentTrack()->path;
    if (inputs.isEmpty()) {
        QMessageBox::information(this, "Transcode", "Select one or more tracks first.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Batch transcode");
    auto *layout = new QFormLayout(&dialog);
    auto *format = new QComboBox(&dialog);
    format->addItems({"mp3", "flac", "ogg", "wav"});
    auto *bitrate = new QComboBox(&dialog);
    bitrate->addItems({"128", "192", "256", "320"});
    bitrate->setCurrentText("192");
    auto *sampleRate = new QComboBox(&dialog);
    sampleRate->addItems({"44100", "48000"});
    auto *output = new QLineEdit(QDir::homePath(), &dialog);
    auto *browse = new QPushButton("Browse...", &dialog);
    auto *outputRow = new QHBoxLayout;
    outputRow->addWidget(output, 1);
    outputRow->addWidget(browse);
    layout->addRow("Files", new QLabel(QString::number(inputs.size()), &dialog));
    layout->addRow("Format", format);
    layout->addRow("Bitrate (kbps)", bitrate);
    layout->addRow("Sample rate", sampleRate);
    layout->addRow("Output folder", outputRow);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addRow(buttons);
    connect(browse, &QPushButton::clicked, &dialog, [&] {
        const QString chosen = QFileDialog::getExistingDirectory(&dialog, "Output folder", output->text());
        if (!chosen.isEmpty())
            output->setText(chosen);
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    TranscodeOptions options;
    options.format = format->currentText();
    options.audioBitrateKbps = bitrate->currentText().toInt();
    options.sampleRate = sampleRate->currentText().toInt();
    m_transcoder->startBatch(inputs, output->text(), options);
}

QStringList MainWindow::selectedTrackPaths() const
{
    QStringList paths;
    for (QListWidgetItem *item : m_trackList->selectedItems()) {
        if (const Track *track = m_playlist->trackAt(item->data(Qt::UserRole).toInt()))
            paths << track->path;
    }
    paths.removeDuplicates();
    return paths;
}

void MainWindow::createPlaylist()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, "New playlist", "Playlist name:",
                                               QLineEdit::Normal, {}, &ok).trimmed();
    if (!ok || name.isEmpty())
        return;
    if (m_data.customPlaylists.contains(name)) {
        QMessageBox::warning(this, "New playlist", "A playlist with that name already exists.");
        return;
    }
    m_data.customPlaylists.insert(name, {});
    updatePlaylistSelector();
    m_playlistSelector->setCurrentText(name);
    persistLibrary();
}

void MainWindow::addSelectionToPlaylist()
{
    const QStringList paths = selectedTrackPaths();
    if (paths.isEmpty()) {
        QMessageBox::information(this, "Playlist", "Select tracks to add first.");
        return;
    }
    QStringList names = m_data.customPlaylists.keys();
    names.sort(Qt::CaseInsensitive);
    if (names.isEmpty()) {
        createPlaylist();
        if (m_playlistSelector->currentIndex() <= 0)
            return;
        names = m_data.customPlaylists.keys();
    }
    const int suggested = qMax(0, names.indexOf(m_playlistSelector->currentText()));
    bool ok = false;
    const QString name = QInputDialog::getItem(this, "Add to playlist", "Destination:",
                                                names, suggested, false, &ok);
    if (!ok || name.isEmpty())
        return;
    QStringList &entries = m_data.customPlaylists[name];
    int added = 0;
    for (const QString &path : paths) {
        if (!entries.contains(path)) {
            entries.push_back(path);
            ++added;
        }
    }
    persistLibrary();
    refreshTrackList();
    statusBar()->showMessage(QString("Added %1 track(s) to %2").arg(added).arg(name), 4000);
}

void MainWindow::moveSelectionToPlaylist()
{
    const QStringList paths = selectedTrackPaths();
    if (paths.isEmpty()) {
        QMessageBox::information(this, "Playlist", "Select tracks to move first.");
        return;
    }

    const QString source = m_playlistSelector->currentIndex() > 0
        ? m_playlistSelector->currentText() : QString();
    QStringList destinations = m_data.customPlaylists.keys();
    destinations.removeAll(source);
    destinations.sort(Qt::CaseInsensitive);
    if (destinations.isEmpty()) {
        QMessageBox::information(this, "Move tracks",
                                 source.isEmpty()
                                     ? "Create a custom playlist first."
                                     : "Create another custom playlist first.");
        return;
    }

    bool ok = false;
    const QString destination = QInputDialog::getItem(this, "Move tracks", "Destination:",
                                                       destinations, 0, false, &ok);
    if (!ok || destination.isEmpty())
        return;

    QStringList &destinationEntries = m_data.customPlaylists[destination];
    int moved = 0;
    for (const QString &path : paths) {
        if (!destinationEntries.contains(path))
            destinationEntries.push_back(path);
        if (!source.isEmpty())
            m_data.customPlaylists[source].removeAll(path);
        ++moved;
    }
    persistLibrary();
    refreshTrackList();
    const QString action = source.isEmpty() ? "Added" : "Moved";
    statusBar()->showMessage(QString("%1 %2 track(s) to %3")
                             .arg(action).arg(moved).arg(destination), 5000);
}

void MainWindow::removeSelectionFromPlaylist()
{
    if (m_playlistSelector->currentIndex() <= 0) {
        QMessageBox::information(this, "Playlist", "Choose a custom playlist first.");
        return;
    }
    const QString name = m_playlistSelector->currentText();
    QStringList &entries = m_data.customPlaylists[name];
    for (const QString &path : selectedTrackPaths())
        entries.removeAll(path);
    persistLibrary();
    refreshTrackList();
}

void MainWindow::deleteCurrentPlaylist()
{
    if (m_playlistSelector->currentIndex() <= 0)
        return;
    const QString name = m_playlistSelector->currentText();
    if (QMessageBox::question(this, "Delete playlist", "Delete '" + name + "'?") != QMessageBox::Yes)
        return;
    m_data.customPlaylists.remove(name);
    updatePlaylistSelector();
    persistLibrary();
}

void MainWindow::resetLibrary()
{
    const QString message =
        "Reset the library, custom playlists, lyric offsets and saved playback settings?\n\n"
        "Music and video files on disk will not be deleted.";
    if (QMessageBox::question(this, "Reset Aurora Player", message,
                              QMessageBox::Yes | QMessageBox::Cancel,
                              QMessageBox::Cancel) != QMessageBox::Yes) {
        return;
    }

    m_player->stop();
    m_player->load({});
    m_loading = true;
    m_data = LibraryData{};
    m_playlist->replaceTracks({});
    m_playlist->setMode(Playlist::Mode::ListLoop);
    m_loading = false;
    m_restorePositionMs = -1;
    m_mediaSwitchPositionMs = -1;
    m_resumeAfterMediaSwitch = false;
    m_playingMv = false;

    m_settings.clear();
    m_settings.sync();
    m_theme = "dark";
    applyTheme(m_theme);
    m_volumeSlider->setValue(72);
    m_searchEdit->clear();
    m_lyricsWidget->setRenderMode(LyricsWidget::RenderMode::Karaoke);
    m_lyricsWidget->setUserOffset(0);
    m_lyricsWidget->setDocument({});
    m_rendererButton->setText("Lyrics: " + m_lyricsWidget->rendererName());
    updateLyricsOffsetLabel();
    updateModeButton();

    m_titleLabel->setText("Choose a track");
    m_artistAlbumLabel->setText("Your persisted library will appear on the left");
    m_mediaVersionButton->hide();
    m_turntableWidget->setPlaying(false);
    m_turntableWidget->setCoverImage({});
    m_turntableWidget->setFallbackText("AURORA");
    m_mediaStack->setCurrentWidget(m_turntableWidget);
    m_waveformWidget->setWaveform({});
    m_waveformWidget->setSpectrum({});
    m_waveformWidget->setAnalysisProgress(0);
    m_waveformWidget->setProgress(0.0);
    m_progressSlider->setValue(0);
    m_timeLabel->setText("00:00 / 00:00");
    m_transcodeProgress->hide();
    m_transcodeStatusLabel->hide();

    updatePlaylistSelector();
    refreshTrackList();
    persistLibrary();
    statusBar()->showMessage("Application state reset. Media files were not deleted.", 7000);
}

void MainWindow::updatePlaylistSelector()
{
    const QString previous = m_playlistSelector->currentText();
    m_playlistSelector->blockSignals(true);
    m_playlistSelector->clear();
    m_playlistSelector->addItem("All library");
    QStringList names = m_data.customPlaylists.keys();
    names.sort(Qt::CaseInsensitive);
    m_playlistSelector->addItems(names);
    const int index = m_playlistSelector->findText(previous);
    m_playlistSelector->setCurrentIndex(index >= 0 ? index : 0);
    m_playlistSelector->blockSignals(false);
}

void MainWindow::toggleTheme()
{
    m_theme = m_theme == "dark" ? "light" : "dark";
    applyTheme(m_theme);
    m_settings.setValue("theme", m_theme);
}

void MainWindow::applyTheme(const QString &theme)
{
    QFile file(theme == "light" ? ":/styles/light.qss" : ":/styles/dark.qss");
    if (file.open(QIODevice::ReadOnly))
        qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
    m_themeButton->setText(theme == "dark" ? "Light theme" : "Dark theme");
}

void MainWindow::toggleLyricsRenderer()
{
    const auto mode = m_lyricsWidget->renderMode() == LyricsWidget::RenderMode::Karaoke
        ? LyricsWidget::RenderMode::Classic
        : LyricsWidget::RenderMode::Karaoke;
    m_lyricsWidget->setRenderMode(mode);
    m_rendererButton->setText("Lyrics: " + m_lyricsWidget->rendererName());
    m_settings.setValue("classicLyrics", mode == LyricsWidget::RenderMode::Classic);
}

void MainWindow::updateModeButton()
{
    m_modeButton->setText(m_playlist->modeLabel());
}

QString MainWindow::formatTime(qint64 milliseconds)
{
    const qint64 totalSeconds = qMax<qint64>(0, milliseconds) / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;
    return hours > 0
        ? QString("%1:%2:%3").arg(hours, 2, 10, QChar('0')).arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'))
        : QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));
}

bool MainWindow::saveScreenshot(const QString &path)
{
    return grab().save(path);
}

bool MainWindow::saveDesktopScreenshot(const QString &path)
{
    QPixmap composed = grab();
    QWidget *popup = m_playlistSelector->view()->window();
    if (popup && popup->isVisible()) {
        const QPoint popupPosition = mapFromGlobal(popup->mapToGlobal(QPoint(0, 0)));
        QPainter painter(&composed);
        painter.drawPixmap(popupPosition, popup->grab());
    }
    return composed.save(path);
}

bool MainWindow::uiContractValid() const
{
    const auto hasAction = [this](const char *action) {
        for (const QPushButton *button : findChildren<QPushButton *>()) {
            if (button->property("action").toByteArray() == action)
                return true;
        }
        return false;
    };
    const bool framelessPopup = m_playlistSelector
        && m_playlistSelector->view()->window()->objectName() == "playlistPopupWindow"
        && m_playlistSelector->view()->window()->windowFlags().testFlag(Qt::NoDropShadowWindowHint);
    return hasAction("addToList")
        && hasAction("moveToList")
        && hasAction("removeFromList")
        && hasAction("resetLibrary")
        && hasAction("toggleMv")
        && m_volumeSlider
        && m_volumeSlider->minimumHeight() >= 28
        && m_removeFromListButton
        && !m_removeFromListButton->isEnabled()
        && m_deleteListButton
        && !m_deleteListButton->isEnabled()
        && framelessPopup;
}

void MainWindow::startDemoPlayback(qint64 seekPositionMs)
{
    if (m_playlist->count() <= 0)
        return;
    m_restorePositionMs = qMax<qint64>(0, seekPositionMs);
    playTrack(0, true);
}

void MainWindow::pauseDemoPlayback()
{
    m_player->pause();
}

void MainWindow::showDemoLyricsBrowsing()
{
    m_lyricsWidget->showBrowseForDemo(4);
}

void MainWindow::showDemoPlaylistPopup()
{
    raise();
    activateWindow();
    m_playlistSelector->showPopup();
}

void MainWindow::showDemoMv()
{
    if (!m_playingMv)
        toggleMediaVersion();
}

void MainWindow::startDemoTranscode(const QString &outputDirectory)
{
    const Track *track = m_playlist->currentTrack();
    if (!track)
        return;
    TranscodeOptions options;
    options.format = "mp3";
    options.audioBitrateKbps = 192;
    options.sampleRate = 44100;
    m_transcoder->startBatch({track->path}, outputDirectory, options);
}
