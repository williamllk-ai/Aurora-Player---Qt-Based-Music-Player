#include "lyrics/lrcparser.h"
#include "model/playlist.h"
#include "model/track.h"
#include "services/libraryrepository.h"
#include "services/waveformanalyzer.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class CoreTests : public QObject
{
    Q_OBJECT
private slots:
    void trackJsonRoundTrip();
    void parsesLrcMetadataMultipleTimestampsAndOffset();
    void findsCurrentLyricWithUserOffset();
    void parsesBilingualLyricsAsSynchronizedBlocks();
    void playlistDeduplicatesFiltersAndCyclesModes();
    void scannerRecursesAndAcceptsSupportedFormats();
    void scannerReadsMp3MetadataBeforePlayback();
    void scannerPairsAudioAndMvWithoutDuplicateTrack();
    void libraryPersistenceRoundTrip();
    void libraryPersistenceCanBeReset();
    void libraryLoadRemovesObsoletePackagedSample();
    void pcmEnvelopeTracksQuietAndLoudSections();
    void fftSpectrumLocatesLowAndHighTones();
    void playbackBufferProducesRealtimeSpectrum();
};

void CoreTests::trackJsonRoundTrip()
{
    Track original;
    original.path = "C:/music/demo.mp3";
    original.title = "Demo";
    original.artist = "Artist";
    original.album = "Album";
    original.mvPath = "C:/music/demo-MV.mp4";
    original.durationMs = 123456;
    const Track restored = Track::fromJson(original.toJson());
    QCOMPARE(restored.path, original.path);
    QCOMPARE(restored.title, original.title);
    QCOMPARE(restored.mvPath, original.mvPath);
    QCOMPARE(restored.durationMs, original.durationMs);
}

void CoreTests::parsesLrcMetadataMultipleTimestampsAndOffset()
{
    const QString source =
        "[ti:Test title]\n"
        "[ar:Test artist]\n"
        "[offset:-250]\n"
        "[00:01.50][00:03.250]First line\n"
        "[01:02]Second line\n";
    const LyricsDocument document = LrcParser::parseText(source);
    QCOMPARE(document.title, QString("Test title"));
    QCOMPARE(document.artist, QString("Test artist"));
    QCOMPARE(document.fileOffsetMs, -250LL);
    QCOMPARE(document.lines.size(), 3);
    QCOMPARE(document.lines.at(0).timeMs, 1500LL);
    QCOMPARE(document.lines.at(1).timeMs, 3250LL);
    QCOMPARE(document.lines.at(2).timeMs, 62000LL);
}

void CoreTests::findsCurrentLyricWithUserOffset()
{
    LyricsDocument document;
    document.lines = {{1000, "A", {}}, {2000, "B", {}}, {3000, "C", {}}};
    QCOMPARE(document.lineIndexAt(1999), 0);
    QCOMPARE(document.lineIndexAt(2000), 1);
    QCOMPARE(document.lineIndexAt(2400, 500), 0);
    QCOMPARE(document.lineIndexAt(2500, 500), 1);
}

void CoreTests::parsesBilingualLyricsAsSynchronizedBlocks()
{
    const LyricsDocument inlinePair = LrcParser::parseText(
        "[00:01.00]Original words  Translated words\n");
    QCOMPARE(inlinePair.lines.size(), 1);
    QCOMPARE(inlinePair.lines.first().text, QString("Original words"));
    QCOMPARE(inlinePair.lines.first().translation, QString("Translated words"));

    const LyricsDocument repeatedTimestamp = LrcParser::parseText(
        "[00:02.00]Original line\n[00:02.00]Translation line\n");
    QCOMPARE(repeatedTimestamp.lines.size(), 1);
    QCOMPARE(repeatedTimestamp.lines.first().text, QString("Original line"));
    QCOMPARE(repeatedTimestamp.lines.first().translation, QString("Translation line"));
}

void CoreTests::playlistDeduplicatesFiltersAndCyclesModes()
{
    Playlist playlist;
    Track one = Track::fromPath("C:/music/Alpha.mp3");
    one.artist = "Example Artist";
    Track two = Track::fromPath("C:/music/Beta.flac");
    QVERIFY(playlist.addTrack(one));
    QVERIFY(!playlist.addTrack(one));
    QVERIFY(playlist.addTrack(two));
    QCOMPARE(playlist.count(), 2);
    Track paired = one;
    paired.mvPath = "C:/music/Alpha-MV.mp4";
    QCOMPARE(playlist.addTracks({paired}), 0);
    QCOMPARE(playlist.trackAt(0)->mvPath, paired.mvPath);
    QCOMPARE(playlist.filteredIndices("artist"), QVector<int>({0}));
    QCOMPARE(playlist.filteredIndices("alpha-mv"), QVector<int>({0}));
    playlist.setCurrentIndex(0);
    QCOMPARE(playlist.nextIndex(), 1);
    playlist.cycleMode();
    QCOMPARE(playlist.mode(), Playlist::Mode::RepeatOne);
    QCOMPARE(playlist.nextIndex(), 0);
    playlist.cycleMode();
    QCOMPARE(playlist.mode(), Playlist::Mode::Shuffle);
    QCOMPARE(playlist.nextIndex(), 1);
}

void CoreTests::scannerRecursesAndAcceptsSupportedFormats()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    QVERIFY(root.mkpath("nested"));
    QFile mp3(root.filePath("nested/sample.mp3"));
    QVERIFY(mp3.open(QIODevice::WriteOnly));
    mp3.write("not real audio");
    mp3.close();
    QFile text(root.filePath("ignore.txt"));
    QVERIFY(text.open(QIODevice::WriteOnly));
    text.write("ignore");
    text.close();
    const QVector<Track> tracks = LibraryRepository::scanDirectory(temporary.path());
    QCOMPARE(tracks.size(), 1);
    QVERIFY(tracks.first().path.endsWith("sample.mp3"));
}

void CoreTests::scannerReadsMp3MetadataBeforePlayback()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());

    const auto textFrame = [](const QByteArray &id, const QString &text) {
        const QByteArray payload = QByteArray(1, char(3)) + text.toUtf8();
        QByteArray frame = id;
        const quint32 size = payload.size();
        frame.append(char((size >> 24) & 0xFF));
        frame.append(char((size >> 16) & 0xFF));
        frame.append(char((size >> 8) & 0xFF));
        frame.append(char(size & 0xFF));
        frame.append(QByteArray(2, '\0'));
        frame.append(payload);
        return frame;
    };
    QByteArray frames;
    frames += textFrame("TIT2", QString::fromUtf8("Imported title"));
    frames += textFrame("TPE1", QString::fromUtf8("Imported artist"));
    frames += textFrame("TALB", QString::fromUtf8("Imported album"));

    QByteArray header("ID3", 3);
    header.append(char(3));
    header.append(char(0));
    header.append(char(0));
    const quint32 tagSize = frames.size();
    header.append(char((tagSize >> 21) & 0x7F));
    header.append(char((tagSize >> 14) & 0x7F));
    header.append(char((tagSize >> 7) & 0x7F));
    header.append(char(tagSize & 0x7F));

    QFile mp3(root.filePath("tagged.mp3"));
    QVERIFY(mp3.open(QIODevice::WriteOnly));
    mp3.write(header);
    mp3.write(frames);
    mp3.write(QByteArray(64, '\0'));
    mp3.close();

    const QVector<Track> tracks = LibraryRepository::scanDirectory(temporary.path());
    QCOMPARE(tracks.size(), 1);
    QCOMPARE(tracks.first().title, QString("Imported title"));
    QCOMPARE(tracks.first().artist, QString("Imported artist"));
    QCOMPARE(tracks.first().album, QString("Imported album"));
}

void CoreTests::scannerPairsAudioAndMvWithoutDuplicateTrack()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());

    const auto createFile = [&root](const QString &name) {
        QFile file(root.filePath(name));
        if (!file.open(QIODevice::WriteOnly))
            return false;
        file.write("test fixture");
        return true;
    };
    QVERIFY(createFile("Example Song.mp3"));
    QVERIFY(createFile("Example Song-MV.mp4"));
    QVERIFY(createFile("Unpaired Clip.mkv"));

    const QVector<Track> tracks = LibraryRepository::scanDirectory(temporary.path());
    QCOMPARE(tracks.size(), 2);

    const auto paired = std::find_if(tracks.cbegin(), tracks.cend(), [](const Track &track) {
        return track.path.endsWith("Example Song.mp3");
    });
    QVERIFY(paired != tracks.cend());
    QVERIFY(paired->hasPairedVideo());
    QVERIFY(paired->mvPath.endsWith("Example Song-MV.mp4"));

    const auto standalone = std::find_if(tracks.cbegin(), tracks.cend(), [](const Track &track) {
        return track.path.endsWith("Unpaired Clip.mkv");
    });
    QVERIFY(standalone != tracks.cend());
    QVERIFY(standalone->video);
    QVERIFY(!standalone->hasPairedVideo());
}

void CoreTests::libraryPersistenceRoundTrip()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    qputenv("AURORA_DATA_DIR", temporary.path().toUtf8());

    LibraryData original;
    original.tracks = {Track::fromPath("C:/music/persisted.mp3")};
    original.roots = {"C:/music"};
    original.customPlaylists.insert("Favorites", {"C:/music/persisted.mp3"});
    original.lyricOffsets.insert("C:/music/persisted.mp3", 750);

    LibraryRepository repository;
    QString error;
    QVERIFY2(repository.save(original, &error), qPrintable(error));
    const LibraryData restored = repository.load(&error);
    QCOMPARE(restored.tracks.size(), 1);
    QCOMPARE(restored.roots, original.roots);
    QCOMPARE(restored.customPlaylists.value("Favorites"), original.customPlaylists.value("Favorites"));
    QCOMPARE(restored.lyricOffsets.value("C:/music/persisted.mp3"), 750LL);
    qunsetenv("AURORA_DATA_DIR");
}

void CoreTests::libraryPersistenceCanBeReset()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    qputenv("AURORA_DATA_DIR", temporary.path().toUtf8());

    LibraryData populated;
    populated.tracks = {Track::fromPath("C:/music/private.mp3")};
    populated.roots = {"C:/music"};
    populated.customPlaylists.insert("Test", {"C:/music/private.mp3"});
    populated.lyricOffsets.insert("C:/music/private.mp3", 500);

    LibraryRepository repository;
    QString error;
    QVERIFY2(repository.save(populated, &error), qPrintable(error));
    QVERIFY2(repository.save(LibraryData{}, &error), qPrintable(error));
    const LibraryData reset = repository.load(&error);
    QVERIFY(reset.tracks.isEmpty());
    QVERIFY(reset.roots.isEmpty());
    QVERIFY(reset.customPlaylists.isEmpty());
    QVERIFY(reset.lyricOffsets.isEmpty());
    qunsetenv("AURORA_DATA_DIR");
}

void CoreTests::libraryLoadRemovesObsoletePackagedSample()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    qputenv("AURORA_DATA_DIR", temporary.path().toUtf8());

    const QString sampleRoot =
        "C:/share/AuroraPlayer-Portable-v1.1.0/Sample Music";
    const QString samplePath = sampleRoot + "/Aurora Test Signal.wav";
    const QString realPath = "C:/music/real-song.mp3";
    LibraryData populated;
    populated.tracks = {Track::fromPath(samplePath), Track::fromPath(realPath)};
    populated.roots = {sampleRoot, "C:/music"};
    populated.customPlaylists.insert("Favorites", {samplePath, realPath});
    populated.lyricOffsets.insert(samplePath, 500);
    populated.lyricOffsets.insert(realPath, 250);

    LibraryRepository repository;
    QString error;
    QVERIFY2(repository.save(populated, &error), qPrintable(error));
    const LibraryData migrated = repository.load(&error);
    QCOMPARE(migrated.tracks.size(), 1);
    QCOMPARE(migrated.tracks.first().path, realPath);
    QCOMPARE(migrated.roots, QStringList{"C:/music"});
    QCOMPARE(migrated.customPlaylists.value("Favorites"), QStringList{realPath});
    QVERIFY(!migrated.lyricOffsets.contains(samplePath));
    QCOMPARE(migrated.lyricOffsets.value(realPath), 250LL);

    const LibraryData persisted = repository.load(&error);
    QCOMPARE(persisted.tracks.size(), 1);
    QVERIFY(!persisted.roots.contains(sampleRoot));
    qunsetenv("AURORA_DATA_DIR");
}

void CoreTests::pcmEnvelopeTracksQuietAndLoudSections()
{
    constexpr int sampleRate = 8000;
    QVector<float> samples(sampleRate * 4);
    constexpr double pi = 3.14159265358979323846;
    const qreal amplitudes[] = {0.03, 0.82, 0.09, 0.52};
    for (int i = 0; i < samples.size(); ++i) {
        const int section = i / sampleRate;
        samples[i] = static_cast<float>(amplitudes[section]
            * std::sin(2.0 * pi * 220.0 * i / sampleRate));
    }

    const QVector<qreal> envelope =
        WaveformAnalyzer::envelopeFromSamples(samples, sampleRate, 80);
    QCOMPARE(envelope.size(), 80);
    auto sectionAverage = [&envelope](int section) {
        qreal total = 0.0;
        for (int i = section * 20; i < (section + 1) * 20; ++i)
            total += envelope.at(i);
        return total / 20.0;
    };
    QVERIFY(sectionAverage(1) > sectionAverage(0) + 0.5);
    QVERIFY(sectionAverage(3) > sectionAverage(2) + 0.3);
}

void CoreTests::fftSpectrumLocatesLowAndHighTones()
{
    constexpr int sampleRate = 8192;
    constexpr double pi = 3.14159265358979323846;
    QVector<float> samples(sampleRate * 4);
    for (int i = 0; i < samples.size(); ++i) {
        const double frequency = i < sampleRate * 2 ? 180.0 : 1800.0;
        samples[i] = static_cast<float>(0.8
            * std::sin(2.0 * pi * frequency * i / sampleRate));
    }

    const QVector<qreal> low =
        WaveformAnalyzer::spectrumFromSamples(samples, sampleRate, 1000, 28);
    const QVector<qreal> high =
        WaveformAnalyzer::spectrumFromSamples(samples, sampleRate, 3000, 28);
    QCOMPARE(low.size(), 28);
    QCOMPARE(high.size(), 28);
    const int lowPeak = std::distance(low.cbegin(), std::max_element(low.cbegin(), low.cend()));
    const int highPeak = std::distance(high.cbegin(), std::max_element(high.cbegin(), high.cend()));
    QVERIFY2(highPeak > lowPeak + 7, "FFT peak should move to higher logarithmic bands");
}

void CoreTests::playbackBufferProducesRealtimeSpectrum()
{
    QAudioFormat format;
    format.setSampleRate(8192);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Float);
    QAudioBuffer buffer(4096, format);
    float *samples = buffer.data<float>();
    constexpr double pi = 3.14159265358979323846;
    for (int i = 0; i < buffer.frameCount(); ++i)
        samples[i] = static_cast<float>(0.75 * std::sin(2.0 * pi * 440.0 * i / 8192.0));

    WaveformAnalyzer analyzer;
    QSignalSpy spectrumSpy(&analyzer, &WaveformAnalyzer::spectrumReady);
    analyzer.acceptPlaybackBuffer(buffer);
    QCOMPARE(spectrumSpy.size(), 1);
    const QVector<qreal> spectrum =
        spectrumSpy.first().first().value<QVector<qreal>>();
    QCOMPARE(spectrum.size(), 28);
    QVERIFY(*std::max_element(spectrum.cbegin(), spectrum.cend()) > 0.9);
}


QTEST_GUILESS_MAIN(CoreTests)
#include "test_core.moc"
