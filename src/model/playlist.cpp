#include "model/playlist.h"

#include <QFileInfo>

Playlist::Playlist(QObject *parent)
    : QObject(parent)
{
    installStrategy();
}

const QVector<Track> &Playlist::tracks() const { return m_tracks; }
int Playlist::count() const { return m_tracks.size(); }
int Playlist::currentIndex() const { return m_currentIndex; }

const Track *Playlist::currentTrack() const
{
    return trackAt(m_currentIndex);
}

const Track *Playlist::trackAt(int index) const
{
    if (index < 0 || index >= m_tracks.size())
        return nullptr;
    return &m_tracks.at(index);
}

int Playlist::indexOfPath(const QString &path) const
{
    const QString wanted = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (QFileInfo(m_tracks.at(i).path).absoluteFilePath().compare(wanted, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}

bool Playlist::addTrack(const Track &track)
{
    if (!track.isValid() || indexOfPath(track.path) >= 0)
        return false;
    m_tracks.push_back(track);
    emit changed();
    return true;
}

int Playlist::addTracks(const QVector<Track> &tracks)
{
    int added = 0;
    bool anyChanged = false;
    for (const Track &track : tracks) {
        if (!track.isValid())
            continue;
        const int existingIndex = indexOfPath(track.path);
        if (existingIndex < 0) {
            m_tracks.push_back(track);
            ++added;
            anyChanged = true;
        } else if (!track.mvPath.isEmpty() && m_tracks.at(existingIndex).mvPath != track.mvPath) {
            m_tracks[existingIndex].mvPath = track.mvPath;
            anyChanged = true;
        }
    }
    if (anyChanged)
        emit changed();
    return added;
}

void Playlist::replaceTracks(const QVector<Track> &tracks)
{
    m_tracks = tracks;
    m_currentIndex = m_tracks.isEmpty() ? -1 : qBound(0, m_currentIndex, m_tracks.size() - 1);
    emit changed();
    emit currentChanged(m_currentIndex);
}

bool Playlist::removeTrack(const QString &path)
{
    const int index = indexOfPath(path);
    if (index < 0)
        return false;
    m_tracks.removeAt(index);
    if (m_tracks.isEmpty())
        m_currentIndex = -1;
    else if (m_currentIndex >= m_tracks.size())
        m_currentIndex = m_tracks.size() - 1;
    emit changed();
    emit currentChanged(m_currentIndex);
    return true;
}

void Playlist::updateTrack(int index, const Track &track)
{
    if (index < 0 || index >= m_tracks.size())
        return;
    m_tracks[index] = track;
    emit changed();
}

void Playlist::setCurrentIndex(int index)
{
    if (index < -1 || index >= m_tracks.size() || m_currentIndex == index)
        return;
    m_currentIndex = index;
    emit currentChanged(index);
}

QVector<int> Playlist::filteredIndices(const QString &query, const QSet<QString> &allowedPaths) const
{
    QVector<int> result;
    const QString needle = query.trimmed();
    for (int i = 0; i < m_tracks.size(); ++i) {
        const Track &track = m_tracks.at(i);
        if (!allowedPaths.isEmpty() && !allowedPaths.contains(track.path))
            continue;
        const QString haystack = track.displayTitle() + " " + track.artist + " "
                               + track.album + " " + QFileInfo(track.path).fileName()
                               + " " + QFileInfo(track.mvPath).fileName();
        if (needle.isEmpty() || haystack.contains(needle, Qt::CaseInsensitive))
            result.push_back(i);
    }
    return result;
}

int Playlist::nextIndex() const
{
    return m_strategy->nextIndex(m_currentIndex, m_tracks.size());
}

int Playlist::previousIndex() const
{
    if (m_tracks.isEmpty())
        return -1;
    if (m_mode == Mode::RepeatOne)
        return qMax(0, m_currentIndex);
    return (m_currentIndex - 1 + m_tracks.size()) % m_tracks.size();
}

Playlist::Mode Playlist::mode() const { return m_mode; }

void Playlist::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    installStrategy();
    emit modeChanged(mode);
}

void Playlist::cycleMode()
{
    switch (m_mode) {
    case Mode::ListLoop: setMode(Mode::RepeatOne); break;
    case Mode::RepeatOne: setMode(Mode::Shuffle); break;
    case Mode::Shuffle: setMode(Mode::ListLoop); break;
    }
}

QString Playlist::modeLabel() const { return m_strategy->label(); }

void Playlist::installStrategy()
{
    switch (m_mode) {
    case Mode::ListLoop: m_strategy = std::make_unique<ListLoopStrategy>(); break;
    case Mode::RepeatOne: m_strategy = std::make_unique<RepeatOneStrategy>(); break;
    case Mode::Shuffle: m_strategy = std::make_unique<ShuffleStrategy>(); break;
    }
}
