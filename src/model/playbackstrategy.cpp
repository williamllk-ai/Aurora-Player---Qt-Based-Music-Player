#include "model/playbackstrategy.h"

#include <QRandomGenerator>

int ListLoopStrategy::nextIndex(int current, int count) const
{
    if (count <= 0)
        return -1;
    return (current + 1 + count) % count;
}

QString ListLoopStrategy::label() const
{
    return "List loop";
}

int RepeatOneStrategy::nextIndex(int current, int count) const
{
    return count > 0 ? qBound(0, current, count - 1) : -1;
}

QString RepeatOneStrategy::label() const
{
    return "Repeat one";
}

int ShuffleStrategy::nextIndex(int current, int count) const
{
    if (count <= 0)
        return -1;
    if (count == 1)
        return 0;
    int candidate = current;
    while (candidate == current)
        candidate = QRandomGenerator::global()->bounded(count);
    return candidate;
}

QString ShuffleStrategy::label() const
{
    return "Shuffle";
}

