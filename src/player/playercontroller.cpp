#include "player/playercontroller.h"

#include <QAudioOutput>
#include <QMediaMetaData>
#include <QUrl>

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QAudioBufferOutput>
#endif

PlayerController::PlayerController(QObject *parent)
    : QObject(parent),
      m_player(new QMediaPlayer(this)),
      m_audio(new QAudioOutput(this)),
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
      m_audioBufferOutput(new QAudioBufferOutput(this))
#else
      m_audioBufferOutput(nullptr)
#endif
{
    m_player->setAudioOutput(m_audio);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    m_player->setAudioBufferOutput(m_audioBufferOutput);
#endif
    m_audio->setVolume(0.72f);

    connect(m_player, &QMediaPlayer::positionChanged,
            this, &PlayerController::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged,
            this, &PlayerController::durationChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState state) {
                emit playingChanged(state == QMediaPlayer::PlayingState);
            });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::LoadedMedia
                    || status == QMediaPlayer::BufferedMedia) {
                    emit mediaReady();
                }
                if (status == QMediaPlayer::EndOfMedia)
                    emit endReached();
            });
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &message) {
                emit errorOccurred(message);
            });
    connect(m_player, &QMediaPlayer::metaDataChanged,
            this, &PlayerController::publishMetadata);
    connect(m_player, &QMediaPlayer::hasVideoChanged,
            this, &PlayerController::videoAvailableChanged);
    connect(m_player, &QMediaPlayer::seekableChanged,
            this, &PlayerController::seekableChanged);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    connect(m_audioBufferOutput, &QAudioBufferOutput::audioBufferReceived,
            this, &PlayerController::audioBufferReceived);
#endif
}

void PlayerController::setVideoOutput(QObject *output)
{
    m_player->setVideoOutput(output);
}

void PlayerController::load(const QString &path)
{
    m_sourcePath = path;
    m_player->setSource(QUrl::fromLocalFile(path));
}

QString PlayerController::sourcePath() const { return m_sourcePath; }
qint64 PlayerController::position() const { return m_player->position(); }
qint64 PlayerController::duration() const { return m_player->duration(); }
bool PlayerController::isPlaying() const { return m_player->playbackState() == QMediaPlayer::PlayingState; }
bool PlayerController::isSeekable() const { return m_player->isSeekable(); }
int PlayerController::volume() const { return qRound(m_audio->volume() * 100.0f); }

void PlayerController::play() { m_player->play(); }
void PlayerController::pause() { m_player->pause(); }
void PlayerController::togglePlayPause() { isPlaying() ? pause() : play(); }
void PlayerController::stop() { m_player->stop(); }

void PlayerController::seek(qint64 positionMs)
{
    if (!m_player->isSeekable() || duration() <= 0)
        return;
    const qint64 target = qBound<qint64>(0, positionMs, duration());
    if (qAbs(m_player->position() - target) < 80)
        return;
    m_player->setPosition(target);
}

void PlayerController::setVolume(int percent)
{
    m_audio->setVolume(qBound(0, percent, 100) / 100.0f);
}

void PlayerController::publishMetadata()
{
    const QMediaMetaData metadata = m_player->metaData();
    QString title = metadata.stringValue(QMediaMetaData::Title);
    QString artist = metadata.stringValue(QMediaMetaData::ContributingArtist);
    if (artist.isEmpty())
        artist = metadata.stringValue(QMediaMetaData::AlbumArtist);
    if (artist.isEmpty())
        artist = metadata.stringValue(QMediaMetaData::Author);
    const QString album = metadata.stringValue(QMediaMetaData::AlbumTitle);

    QImage cover = metadata.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (cover.isNull())
        cover = metadata.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    emit metadataChanged(title, artist, album, cover);
}
