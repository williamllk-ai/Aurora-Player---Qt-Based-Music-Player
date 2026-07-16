#pragma once

#include "model/playbackstrategy.h"
#include "model/track.h"

#include <QObject>
#include <QSet>
#include <QVector>
#include <memory>

class Playlist : public QObject
{
    Q_OBJECT
public:
    enum class Mode { ListLoop, RepeatOne, Shuffle };
    Q_ENUM(Mode)

    explicit Playlist(QObject *parent = nullptr);

    const QVector<Track> &tracks() const;
    int count() const;
    int currentIndex() const;
    const Track *currentTrack() const;
    const Track *trackAt(int index) const;

    int indexOfPath(const QString &path) const;
    bool addTrack(const Track &track);
    int addTracks(const QVector<Track> &tracks);
    void replaceTracks(const QVector<Track> &tracks);
    bool removeTrack(const QString &path);
    void updateTrack(int index, const Track &track);
    void setCurrentIndex(int index);

    QVector<int> filteredIndices(const QString &query,
                                 const QSet<QString> &allowedPaths = {}) const;
    int nextIndex() const;
    int previousIndex() const;

    Mode mode() const;
    void setMode(Mode mode);
    void cycleMode();
    QString modeLabel() const;

signals:
    void changed();
    void currentChanged(int index);
    void modeChanged(Playlist::Mode mode);

private:
    void installStrategy();

    QVector<Track> m_tracks;
    int m_currentIndex = -1;
    Mode m_mode = Mode::ListLoop;
    std::unique_ptr<PlaybackStrategy> m_strategy;
};

