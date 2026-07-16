#pragma once

#include <QAudioBuffer>
#include <QImage>
#include <QMediaPlayer>
#include <QObject>

class QAudioOutput;
class QAudioBufferOutput;

class PlayerController : public QObject
{
    Q_OBJECT
public:
    explicit PlayerController(QObject *parent = nullptr);

    void setVideoOutput(QObject *output);
    void load(const QString &path);
    QString sourcePath() const;

    qint64 position() const;
    qint64 duration() const;
    bool isPlaying() const;
    bool isSeekable() const;
    int volume() const;

public slots:
    void play();
    void pause();
    void togglePlayPause();
    void stop();
    void seek(qint64 positionMs);
    void setVolume(int percent);

signals:
    void positionChanged(qint64 positionMs);
    void durationChanged(qint64 durationMs);
    void playingChanged(bool playing);
    void mediaReady();
    void seekableChanged(bool seekable);
    void endReached();
    void errorOccurred(const QString &message);
    void metadataChanged(const QString &title, const QString &artist,
                         const QString &album, const QImage &cover);
    void videoAvailableChanged(bool available);
    void audioBufferReceived(const QAudioBuffer &buffer);

private:
    void publishMetadata();

    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
    QAudioBufferOutput *m_audioBufferOutput = nullptr;
    QString m_sourcePath;
};
