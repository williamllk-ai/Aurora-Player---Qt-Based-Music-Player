#pragma once

#include <QString>

class PlaybackStrategy
{
public:
    virtual ~PlaybackStrategy() = default;
    virtual int nextIndex(int current, int count) const = 0;
    virtual QString label() const = 0;
};

class ListLoopStrategy final : public PlaybackStrategy
{
public:
    int nextIndex(int current, int count) const override;
    QString label() const override;
};

class RepeatOneStrategy final : public PlaybackStrategy
{
public:
    int nextIndex(int current, int count) const override;
    QString label() const override;
};

class ShuffleStrategy final : public PlaybackStrategy
{
public:
    int nextIndex(int current, int count) const override;
    QString label() const override;
};

