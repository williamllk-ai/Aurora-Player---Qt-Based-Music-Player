# Aurora Player 设计报告

> 课程大作业：Qt 音乐播放器  
> 项目版本：1.1.1  
> 开发环境：Windows 10/11、Qt 6.5+、CMake 3.19+、C++17  
> 答辩人：陆霖堃（学号：525030910103）
> 仓库：[Aurora-Player---Qt-Based-Music-Player](https://github.com/williamllk-ai/Aurora-Player---Qt-Based-Music-Player)

## 1. 项目概述

本项目以 C++17、Qt 6 Widgets 和 Qt Multimedia 为基础，采用 CMake 构建并实现了一套面向本地媒体管理与播放的桌面音乐播放器系统。系统集成曲库与歌单管理、音频播放、同步歌词、媒体信息、音频可视化、格式转码和 MV 等功能，并通过响应式界面与持久化机制形成较完整的使用流程。

同时，本项目是一项面向对象编程的综合学习实践：利用封装隔离 Qt Multimedia 与 FFmpeg 等外部实现，利用继承和多态支持播放策略及歌词效果的替换，利用组合组织播放器的各个功能组件，并通过信号槽实现界面、数据与业务逻辑之间的解耦，从而提高系统的可维护性、可测试性与可扩展性。

## 2. 需求覆盖与成果概览

### 2.1 必做功能

| 必做项 | 实现摘要 | 主要验收入口 | 实机图证 |
|---|---|---|---|
| 扫描、列表与持久化 | 选择文件夹、递归扫描音频、双击播放；曲库保存后可在重启时直接恢复，并支持追加目录和重新扫描 | `Add folder`、`Rescan`，关闭并重启程序 | 图 M1、M2 |
| 播放控制与进度 | 播放/暂停/停止/上一首/下一首、音量、普通进度条 seek、当前时间/总时长 | 中央控制区 | 图 M1 |
| 歌曲信息 | 从媒体标签读取标题；确实没有标题标签时才回退文件名。歌手、专辑和封面归入第 2.2 节加分项 | 左侧曲目标题、中央信息区 | 图 M1 |
| LRC 解析与同步 | 多时间戳、`ti/ar/offset`、UTF-8/GB18030、当前句高亮、每曲偏移 | 右侧歌词区和 `±0.5 s` | 图 M1 |
| 歌词拖动与跳转 | 鼠标拖动/滚轮浏览、中线播放按钮跳转、3 秒自动回弹 | 右侧歌词交互 | 图 M3 |
| 三种播放模式 | 列表循环、单曲循环、随机播放；策略对象决定下一首 | 左下模式按钮 | 图 M1 |
| 搜索过滤 | 按标题或文件名实时过滤，清空关键字后恢复全部 | 左上搜索框 | 图 M1、M2 |
| 异步转码 | 选择曲目并生成另一种格式；`QProcess` 异步调用 FFmpeg，显示开始/结束和状态，主界面不卡死 | `Batch transcode` 对话框中的单项任务也可直接验收 | 图 M4 |
| QSS 美化 | 提供暗色背景、圆角、按钮/列表悬停和统一配色，不使用默认灰色控件堆叠 | 默认暗色主题下直接验收 | 图 M1、M4 |

#### 2.1.1 必做功能实机图证

以下截图均由当前项目版本实际运行生成。图号与上表最后一列对应；一张主界面截图可以同时证明多个在同一页面完成的必做项。

![图 M1：播放控制、进度、歌曲信息、LRC 同步、播放模式、搜索入口与 QSS 主界面](../demo/screenshots/01-playback-lyrics.png)

**图 M1　播放主界面。** 左侧显示扫描后的曲目和搜索入口；中间显示标题、歌手/专辑、播放控制、音量、时间与进度；右侧显示同步歌词和每曲偏移。该图直接对应播放控制、歌曲信息、LRC 同步、播放模式、搜索与 QSS。

![图 M2：曲库导入、Rescan、自建歌单操作与安全 Reset 控制区](../demo/screenshots/07-library-controls.png)

**图 M2　曲库控制区。** `Add folder`、`Rescan`、歌单操作和带二次确认的 `Reset` 均有可见入口；持久化是否跨进程生效需按测试计划执行“导入—关闭—重启”步骤验证。

![图 M3：歌词拖动后出现中线跳转按钮](../demo/screenshots/02-lyrics-browse-jump.png)

**图 M3　歌词浏览与跳转。** 拖动/滚轮浏览时暂停自动跟随，中线候选行出现播放按钮；点击后 seek，不操作则 3 秒回弹。

![图 M4：批量转码队列、单项进度、总体进度与完成状态](../demo/screenshots/03-transcode-status.png)

**图 M4　异步转码。** FFmpeg 队列、任务进度和完成状态均可见；转码运行时主播放界面仍可响应。

### 2.2 PDF 加分功能逐条对照（最多 +10 分）

下表列的是《大作业：Qt 音乐播放器》第四节的 8 类加分方向，不包含个人额外添加的功能。

| PDF 加分项原文 | PDF 要点 | 本项目对应实现与验收入口 | 实机图证 |
|---|---|---|---|
| 歌词特效 | 卡拉 OK 式逐字/逐字符高亮、渐变、居中放大当前行等 | `ClassicLyricsRenderer` 与 `KaraokeLyricsRenderer` 可运行时切换；当前行使用更大字号并居中，按当前句进度通过裁剪区域从左向右渐变高亮。 | 图 O1 |
| 音频可视化 / 频谱 | 在进度条上或旁边显示随音乐变化的波形/频谱；进阶方案可解码 PCM 并统计能量或 FFT | `QAudioDecoder` 解码整曲 PCM，生成 RMS/Peak 能量包络；`QAudioBufferOutput` 获取播放缓冲，执行 2048 点 Hann FFT 并显示 28 段实时频谱。 | 图 O2 |
| MV / 视频播放 | 使用 Qt Multimedia 视频组件播放 `.mp4` | 使用 Qt Multimedia 视频输出播放 MP4/MKV/MOV/M4V/WebM；选择带视频的曲目即可现场验收。 | 图 O3、O4 |
| 封面与标签 | 读取并显示专辑封面、歌手、专辑等 ID3 标签 | 扫描阶段读取标题、歌手、专辑和内嵌封面；导入后即可显示，无需先播放一次。 | 图 O5 |
| 转码增强 | 批量转码、可选码率/采样率、转码进度百分比 | `Transcoder` 支持批量队列、输出格式/码率/采样率选择，以及单项和总体进度。 | 图 O6 |
| 多主题 / 换肤 | 至少两套主题可运行时切换，并记住上次选择 | 提供暗色和亮色两套 QSS；运行时切换并通过 `QSettings` 恢复上次主题。 | 图 O1、O5 |
| 自建歌单 / 分类 | 新建歌单、加入不同歌单或分类组织，并持久化 | 支持 New list、Add to、Move to、Remove、Delete list；自建歌单成员关系写入 JSON。 | 图 O7、O8 |
| 记住上次播放 | 下次启动恢复上次歌曲和进度 | 通过 `QSettings` 恢复上次歌曲和播放位置；同时额外恢复音量、播放模式、歌词渲染器和 RPM。 | 图 O5 + 重启测试 |

本项目对上述 8 类均提供了实现和直接验收入口。

#### 2.2.1 PDF 选做/加分功能实机图证

![图 O1：暗色主题中的 Karaoke 渐变、双语歌词和当前行放大](../demo/screenshots/04-bilingual-turntable.png)

**图 O1　歌词特效与暗色主题。** 当前歌词居中放大并由左向右变色；外文原文和中文译文上下分行，共享同一个 Karaoke 进度。双语布局属于额外扩展，渐变高亮属于 PDF 歌词特效加分项。

![图 O2：由真实 PCM 生成的整曲波形和实时 28 段 FFT](../demo/screenshots/06-pcm-fft-spectrum.png)

**图 O2　高阶音频可视化。** 上层是后台解码得到的 RMS/Peak 整曲包络，下层是播放缓冲计算得到的实时 28 段频谱。

![图 O3：Aurora Player 内部正在播放配套 MV](../demo/screenshots/10-mv-playing.png)

**图 O3　真实 MV 播放。** 视频在播放器中间区域播放，同时保留曲目标题、进度、频谱、歌词以及切回 Audio 的按钮。

![图 O4：同一首 Track 的 Audio/MV 切换入口](../demo/screenshots/09-audio-mv-switch.png)

**图 O4　Audio/MV 入口。** 同名 MP3 与 MP4 不重复出现在曲库中；按钮在同一 Track 内切换两种资源，并保留播放位置和状态。

![图 O5：专辑封面与标签信息的局部标注](../demo/evidence/11-cover-metadata-focus.png)

**图 O5　封面、标签与亮色主题。** 标记 1 指向导入后立即显示的内嵌封面，标记 2 框出标题、歌手和专辑；亮色完整运行态见图 M1，暗色主题见图 O1。跨进程恢复需结合“关闭—重启—核对歌曲和进度”的测试步骤验收。

![图 O6：批量转码进度与入口的局部标注](../demo/evidence/14-transcode-progress-focus.png)

**图 O6　转码增强。** 标记 1 框出任务状态、文件序号和百分比，标记 2 指向批量转码入口；完整队列运行态见图 M4。功能不只完成单文件格式转换，还支持队列、参数选择、单项/总体进度与错误状态。

![图 O7：自建歌单与安全 Reset 控件的局部标注](../demo/evidence/15-playlist-controls-focus.png)

**图 O7　自建歌单控制。** 标记 1 框出 New list、Add to、Move to、Remove 和 Delete list，标记 2 圈出带二次确认的 Reset。曲目可以复制或移动到自建歌单，歌单及成员关系写入 JSON；`All library` 始终保留总曲库语义。完整曲库运行态见图 M2。

![图 O8：歌单选择弹层和自建列表](../demo/screenshots/08-playlist-popup.png)

**图 O8　歌单分类界面。** 展示歌单选择弹层、当前列表和无粗黑边框的交互效果；与图 O7 共同构成自建歌单的完整操作证据。

### 2.3 作业要求外的测试驱动扩展

以下功能不是 PDF 单独列出的必做项或加分项，而是我在完成课程要求后，根据**个人测试和朋友试用反馈**继续提出的改进。

| 额外功能 | 提出原因与实现结果 |
|---|---|
| 双语歌词上下分行 | 外文原文和中文译文挤在一行时难以阅读，因此要求将两行合并为同一歌词块，上下排布并共享同一 Karaoke 进度。 |
| 网易云风格黑胶与唱臂及可调 RPM | 原封面过于静态，因此增加唱片旋转、播放落针、暂停抬臂、角度冻结和可调 RPM；显示数值与实际角速度使用同一公式。 |
| Audio/MV 同曲双资源 | 同名 MP3 和 MP4 不应被当成两首歌，因此将它们合并为一个 `Track`，通过 Audio/MV 按钮按当前位置切换。 |
| 响应式三栏与便携版布局 | 小窗口和 Portable 试用暴露唱盘裁切、分隔线恢复和控件遮挡问题，因此增加响应式尺寸约束与 splitter 状态校验。 |
| 当前歌曲定位与列表稳定性 | 曲目较多时需要一键回到正在播放的项目；双击播放和刷新时保存滚动位置，避免列表自动跳到底部。 |
| 安全 Reset 与首次启动清理 | 为方便重复测试，Reset 二次确认后只清除应用状态，不删除媒体；同时清理旧 Portable 测试曲记录。 |
| 视频首帧门控 | 针对 Audio/MV 切换时的绿屏和长时间准备状态，等待有效视频帧后再显示画面，并校正播放位置。 |

**额外扩展图证索引。** 双语歌词与播放状态唱盘见图 O1；Audio/MV 同曲切换、安全 Reset 和歌单弹层分别见图 O4、O7、O8；暂停抬臂状态见第 6.6 节。各图只保留一次，便于按功能定位证据。

## 3. 总体设计思路

项目按“模型 - 领域逻辑 - 服务 - 播放器适配 - UI”分层。`MainWindow` 位于表现层，只承担对象装配、页面协调和信号槽连接；它不实现扫描、解析、转码、FFT 或具体播放规则。

```text
+----------------------------------------------------------------------------+
| UI / Presentation                                                          |
| MainWindow                                                                 |
| LyricsWidget / WaveformWidget / TurntableWidget / VideoSurfaceWidget       |
+----------------------------------------------------------------------------+
                                  |
                  calls APIs / subscribes to state signals
                                  v
+----------------------------------------------------------------------------+
| Player adapter                                                             |
| PlayerController                                                           |
| QMediaPlayer / QAudioOutput / QAudioBufferOutput                           |
+----------------------------------------------------------------------------+
                   |                                           |
                   v                                           v
+------------------------------------+  +------------------------------------+
| Domain                             |  | Services / Infrastructure          |
| Track / Playlist                   |  | LibraryRepository                  |
| PlaybackStrategy / LrcParser       |  | Transcoder / WaveformAnalyzer      |
+------------------------------------+  +------------------------------------+
```

图中的 UI / Presentation、Player adapter、Domain 和 Services / Infrastructure 分别对应表现层、播放器适配层、模型与领域逻辑、服务与基础设施层。数据流以状态信号向上更新：服务和播放器产生数据或状态，专用 Widget 只负责交互和绘制，`MainWindow` 只做页面级协调。例如 `PlayerController::positionChanged` 同时更新进度条、波形进度和歌词位置；歌词组件通过 `seekRequested` 提出跳转请求，但不会直接依赖 `QMediaPlayer`。这种划分使文件系统、FFmpeg、Qt Multimedia 等易变实现不会渗入界面控件。

## 4. 面向对象设计（设计审查重点）

本节以源码中的关键片段说明类如何拆分、如何协作，以及继承、多态、封装、组合和信号槽在项目中的具体落点。代码片段均摘自 `src/`，省略处不改变原有控制流程。

### 4.1 类的拆分、单一职责与对象组合

| 类/模块 | 负责什么 | 明确不负责什么 | 这样拆分的原因 |
|---|---|---|---|
| `Track` | 保存路径、标题、歌手、封面、时长和配对 MV | 不扫描文件、不绘制界面 | 作为稳定的数据对象，便于 JSON 序列化和测试数据构造 |
| `Playlist` | 管理曲目集合、当前项、过滤与播放模式 | 不播放媒体、不访问控件 | 列表规则可以脱离窗口独立测试 |
| `LibraryRepository` | 扫描目录、读取标签、配对 MV、读写 JSON | 不决定当前播放曲目 | 将文件系统和持久化变化隔离在 UI 外 |
| `LrcParser` | 识别编码，解析时间戳、元标签和双语歌词块 | 不控制滚动和播放位置 | 输入为文本、输出为歌词数据，属于可复用的纯解析逻辑 |
| `PlayerController` | 统一播放控制、媒体状态、元数据和 PCM 通知 | 不决定“下一首”、不绘制波形 | 将 Qt Multimedia 细节封装到单一入口 |
| `Transcoder` | 管理 FFmpeg 外部进程、串行队列和进度 | 不阻塞 UI、不修改播放规则 | 外部进程具有独立生命周期 |
| `WaveformAnalyzer` | PCM 包络、整曲波形、FFT 频带计算 | 不负责 `QPainter` 绘制 | 计算逻辑可与视觉样式分开验证 |
| `LyricsWidget` / `LyricsRenderer` | 前者负责浏览、跳转交互；后者负责一种视觉绘制 | 不解析文件、不直接操作播放器 | 交互与样式可各自演进 |
| `TurntableWidget` / `VideoSurfaceWidget` | 唱盘动画、视频帧展示 | 不保存曲库、不调用 FFmpeg | 将复杂的自绘或视频呈现封装为可复用控件 |
| `MainWindow` | 装配对象、连接信号槽、处理页面级状态切换 | 不实现扫描、歌词解析、FFT、转码算法 | 保持为表现层协调器，而不是业务实现类 |

**关键代码 4-1　组合根只装配和协调对象（`src/ui/mainwindow.cpp`）。** `MainWindow` 通过 Qt 的父对象机制管理协作对象的生命周期；真正的行为仍分别实现于各自的类中。

```cpp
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
```

这里的“持有”表示组合关系和生命周期关系，不表示将所有实现塞入窗口类。例如 `m_transcoder` 的 FFmpeg 队列、`m_waveformAnalyzer` 的 FFT 和 `m_repository` 的 JSON 都在对应模块内完成；`MainWindow` 只在需要时调用公开接口或响应其信号。

### 4.2 多态一：播放模式以策略对象替代条件分支

播放“下一首”是同一种请求、但有列表循环、单曲循环和随机三种实现，因此使用策略模式。基类定义稳定接口，三个 `final` 子类分别实现行为：

```cpp
// src/model/playbackstrategy.h
class PlaybackStrategy
{
public:
    virtual ~PlaybackStrategy() = default;
    virtual int nextIndex(int current, int count) const = 0;
    virtual QString label() const = 0;
};

class ListLoopStrategy final : public PlaybackStrategy { /* ... */ };
class RepeatOneStrategy final : public PlaybackStrategy { /* ... */ };
class ShuffleStrategy final : public PlaybackStrategy { /* ... */ };
```

`Playlist` 不判断具体派生类型，只持有抽象基类指针并进行虚函数调用：

```cpp
// src/model/playlist.h / playlist.cpp
std::unique_ptr<PlaybackStrategy> m_strategy;

int Playlist::nextIndex() const
{
    return m_strategy->nextIndex(m_currentIndex, m_tracks.size());
}

void Playlist::installStrategy()
{
    switch (m_mode) {
    case Mode::ListLoop:  m_strategy = std::make_unique<ListLoopStrategy>(); break;
    case Mode::RepeatOne: m_strategy = std::make_unique<RepeatOneStrategy>(); break;
    case Mode::Shuffle:   m_strategy = std::make_unique<ShuffleStrategy>(); break;
    }
}
```

例如列表循环的实现只关心自己的规则，而不会影响按钮、播放器或歌词模块：

```cpp
int ListLoopStrategy::nextIndex(int current, int count) const
{
    if (count <= 0)
        return -1;
    return (current + 1 + count) % count;
}
```

这种设计的收益是：歌曲播放结束时，`Playlist` 只调用一次 `nextIndex()`；不需要在 `MainWindow` 中写多层 `if/switch` 来决定下一首。新增策略时需要增加派生类，并在当前的枚举/工厂 `switch` 中登记一次，但 `PlayerController`、歌曲列表和 UI 主流程均不需要改动。

### 4.3 多态二：歌词数据与歌词渲染效果分离

歌词解析、当前行计算、拖动浏览和点击跳转由 `LyricsWidget` 处理；“怎样绘制一行歌词”则交给可替换的 `LyricsRenderer`。**基类只规定统一的绘制接口，Classic 和 Karaoke 分别给出不同实现。**

```cpp
// src/ui/lyricsrenderer.h
class LyricsRenderer
{
public:
    virtual ~LyricsRenderer() = default;
    virtual void drawLine(QPainter &painter,
                          const LyricPaintContext &context) const = 0;
};

class ClassicLyricsRenderer final : public LyricsRenderer { /* ... */ };
class KaraokeLyricsRenderer final : public LyricsRenderer { /* ... */ };
```

`LyricsWidget` 始终以基类指针保存当前渲染器；切换时替换其实际指向的派生对象，绘制时始终调用同一条 `drawLine()`。C++ 会根据对象的实际类型动态选择对应的重写实现。

```cpp
// src/ui/lyricswidget.h / lyricswidget.cpp 摘录
std::unique_ptr<LyricsRenderer> m_renderer;

if (mode == RenderMode::Classic)
    m_renderer = std::make_unique<ClassicLyricsRenderer>();
else
    m_renderer = std::make_unique<KaraokeLyricsRenderer>();

// paintEvent()：不判断具体效果类型
m_renderer->drawLine(painter, context);
```

当 `m_renderer` 指向 `ClassicLyricsRenderer` 时，最后一行调用普通歌词绘制；指向 `KaraokeLyricsRenderer` 时，同一行调用逐字渐变绘制。前面的 `if` 只负责创建对象，真正的运行时多态发生在 `m_renderer->drawLine(...)`。因此新增歌词特效时，只需新增一个 `LyricsRenderer` 派生类并在创建入口登记，LRC 解析、歌词跳转和同步逻辑不需要修改。

### 4.4 封装与解耦：以 `PlayerController` 隔离 Qt Multimedia

`QMediaPlayer`、`QAudioOutput` 和 `QAudioBufferOutput` 都被放在 `PlayerController` 私有成员中。界面面对的是播放器领域动作（播放、暂停、跳转、音量）和语义化状态信号，而不是直接操作 Qt 多媒体对象。

```cpp
// src/player/playercontroller.h 摘录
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
    void metadataChanged(const QString &title, const QString &artist,
                         const QString &album, const QImage &cover);
    void videoAvailableChanged(bool available);
    void audioBufferReceived(const QAudioBuffer &buffer);

private:
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
    QAudioBufferOutput *m_audioBufferOutput = nullptr;
```

因此，将来如果更换播放后端，主要修改 `PlayerController` 内部及其 PCM 转换实现；列表、歌词、唱盘和大多数界面逻辑仍面对同一组 `play/pause/seek` 与状态信号。`audioBufferReceived` 将实时 PCM 缓冲交给专门的 `WaveformAnalyzer`，用于波形和频谱计算；界面控件不直接操作 `QMediaPlayer`。

### 4.5 信号槽降低时序耦合

播放器位置、PCM 数据、波形分析结果和歌词跳转存在异步时序。项目通过信号槽串起数据流，各模块不需要主动查询对方私有状态：

```cpp
// src/ui/mainwindow.cpp，connectSignals() 摘录
connect(m_player, &PlayerController::positionChanged,
        this, &MainWindow::onPositionChanged);

connect(m_player, &PlayerController::audioBufferReceived,
        m_waveformAnalyzer, &WaveformAnalyzer::acceptPlaybackBuffer);
connect(m_waveformAnalyzer, &WaveformAnalyzer::waveformReady,
        m_waveformWidget, &WaveformWidget::setWaveform);
connect(m_waveformAnalyzer, &WaveformAnalyzer::spectrumReady,
        m_waveformWidget, &WaveformWidget::setSpectrum);

connect(m_lyricsWidget, &LyricsWidget::seekRequested, this,
        [this](qint64 position) {
            m_player->seek(position);
            m_player->play();
        });
```

该链路体现了界面与数据分离：`WaveformAnalyzer` 只产生波形/频谱数据，不知道界面控件；`WaveformWidget` 只展示数据，不知道播放器；歌词控件只发出跳转意图，不持有播放器指针。`MainWindow` 仅承担跨模块的页面级协调。

### 4.6 可扩展性自评与边界

| 扩展目标 | 主要修改位置 | 不需要修改的模块 |
|---|---|---|
| 新播放模式 | 新增 `PlaybackStrategy` 派生类，并在 `Playlist` 的模式枚举/工厂登记 | `PlayerController`、列表控件、歌词和波形模块 |
| 新歌词特效 | 新增 `LyricsRenderer` 派生类，并登记创建入口 | `LrcParser`、歌词交互、播放进度计算 |
| 新媒体标签字段 | 扩展 `Track` 与 `LibraryRepository` 的扫描/序列化 | 播放控制、转码和波形计算 |
| 新频谱视觉风格 | 扩展或替换 `WaveformWidget` 的绘制实现 | PCM 输入、FFT 计算和播放器 |
| 更换播放后端 | 修改 `PlayerController` 内部实现及必要的 PCM 适配 | 歌单规则、歌词渲染、唱盘和大多数 UI 控件 |

整体结构已经将变化集中在相应模块中，保留了便利的改进空间，针对某一模块添加功能可以只扩展相应类/模块，而不用同步修改大量模块代码，以防牵一发而动全身。

## 5. 工程与代码组织

```text
music-player/
├─ CMakeLists.txt
├─ README.md
├─ src/
│  ├─ model/        # Track、Playlist、播放策略
│  ├─ lyrics/       # LRC 解析
│  ├─ player/       # Qt Multimedia 适配
│  ├─ services/     # 曲库、转码、波形/频谱
│  └─ ui/           # 主窗口与自绘控件
├─ resources/       # QSS 与 Qt 资源文件
├─ tests/           # Qt Test 自动化测试
├─ test_media/      # CC0 测试音频、歌词和许可证
├─ demo/
│  ├─ screenshots/  # 01-10 完整验收截图
│  └─ evidence/     # 去重后的功能局部标注图
├─ docs/            # 设计报告和完整测试计划
├─ presentation/    # 网页/PPT 演示材料
└─ tools/           # 构建与测试辅助脚本
```

`CMakeLists.txt` 使用 C++17、AUTOMOC/AUTORCC/AUTOUIC，主程序链接 Widgets、Multimedia 和 MultimediaWidgets；测试目标单独链接 Qt Test。核心源文件集合被主程序和测试复用，避免复制实现。编译器开启 `-Wall -Wextra -Wpedantic` 或 `/W4`。

命名上，类型使用 PascalCase，函数和变量使用 lowerCamelCase；源代码标识符和注释采用英文，面向用户的中文说明放在文档中。`.gitignore` 排除了构建目录、IDE 状态、运行数据、FFmpeg、压缩包以及私人 MP3/LRC/视频。

## 6. 关键技术实现与取舍

### 6.1 扫描阶段读取标签，避免播放后才出现歌手

扫描使用 `QDirIterator` 递归枚举。Repository 在构造 Track 时解析 ID3v2/ID3v1 的标题、歌手、专辑和封面信息；没有标签才回退文件名。这样左侧列表一导入就完整，不依赖 `QMediaPlayer` 播放后异步发布元数据。

视频先按规范化文件名与音频匹配，同时兼容 `Song.mp4` 和 `Song-MV.mp4`；匹配成功写入 `Track::mvPath`，没有配对音频的视频仍作为独立视频 Track 保留。

### 6.2 LRC 同步、拖动与 Karaoke 特效

解析器先尝试严格 UTF-8，失败后回退 GB18030/GBK；支持 BOM、`ti/ar/offset`、多时间戳和不同长度小数。当前歌词通过二分查找定位，歌词时间微调由 LRC 文件偏移与每曲用户偏移共同计算。

Karaoke 进度由“当前句开始时间”和“下一句开始时间”计算。当前行使用更大的字体并居中；渲染器按照 0-1 进度裁剪高亮区域，产生从左到右的渐变效果。这一部分直接对应 PDF 的“歌词特效”加分项。

浏览状态和播放状态分离：拖动/滚轮改变 `browseCenter`，中间播放按钮发出 `seekRequested`；3 秒没有操作后回到播放行。用户 `±0.5 s` 偏移写入每曲独立映射。

![歌词拖动、跳转和自动回弹的局部标注](../demo/evidence/12-lyrics-jump-focus.png)

**交互证据。** 标记 1 框出浏览状态下的中线候选歌词，标记 2 圈出点击后执行 seek 的播放按钮；完整三栏运行态见图 M3。

### 6.3 真实 PCM 波形与实时 FFT

早期方案只按文件或固定柱形模拟振幅，视觉变化不可信。最终采用两条数据链：

1. `QAudioDecoder` 后台解码整曲 PCM，按窗口统计 RMS/峰值并重采样为约 360 个包络点；分析进度逐步填充，不把已分析片段强行拉伸到全曲。
2. `QAudioBufferOutput` 接收当前播放 PCM，降采样到 11025 Hz，取 2048 点窗口，施加 Hann 窗后执行 FFT，再映射为 28 个对数频带。

Widget 对频带做攻击/衰减平滑和峰值保持，暂停时自然回落。算法层有静音/强音包络、低频/高频峰值位置和实时缓冲测试。

![真实 PCM 波形与 28 段实时 FFT 的局部标注](../demo/evidence/13-pcm-fft-focus.png)

**数据链证据。** 标记 1 框出整曲 PCM 能量包络，标记 2 框出实时 28 段 FFT；完整运行态见图 O2。

### 6.4 异步批量转码

我选择 `QProcess` 调用 FFmpeg，而不是把转码库静态链接进程序：FFmpeg 格式覆盖广，Qt 与外部进程边界清晰，部署时也容易替换版本。`Transcoder` 用队列串行处理多文件，从 stderr 解析 `Duration` 和 `time` 计算单文件/总体进度；所有回调通过信号更新 UI，主线程不等待进程，所以播放和拖动仍可响应。

局部任务进度与入口见图 O6，完整批量队列运行态见图 M4；两图分别用于核对“增强参数/进度”和“主界面异步响应”，此处不重复铺图。

### 6.5 音频/MV 双资源切换

音频与配套 MV 是一个 Track，而不是两首歌。点击 `MV/Audio` 时先保存当前位置和播放状态，再切换媒体源；新源变为可 seek 后恢复位置。视频首帧未准备好时显示加载页，解码出首帧后才揭示视频；若后端首次 seek 偏差过大，定时做一次校正。这比立即暴露未初始化的 `QVideoWidget` 更能避免绿屏和花屏。

![同一 Track 内 MV 画面与切回 Audio 入口的局部标注](../demo/evidence/16-mv-switch-focus.png)

**切换证据。** 标记 1 框出 Aurora 内部的真实视频画面，标记 2 圈出切回 Audio 的入口；完整 MV 运行态见图 O3，待切换状态见图 O4。

### 6.6 黑胶动画与 UI

唱盘绘制完全封装在 `TurntableWidget`。播放时用精确定时器累计角度：

```text
degreesPerMillisecond = rpm × 360 / 60000
angle += elapsedMilliseconds × degreesPerMillisecond
```

因此标签中的 RPM 与实际旋转速度是一致的。播放状态驱动唱臂 520 ms 缓动落针，暂停时停止角度累计并抬臂，继续播放时从原角度恢复。

![暂停时唱片冻结、唱臂抬起](../demo/screenshots/05-turntable-paused.png)

## 7. 亮点与创新：测试反馈驱动的用户体验优化

本项目的亮点不在于宣称新的音频算法，而在于将真实试用反馈转化为可验证的软件改进。PDF 给出了基础功能和选做方向，但没有规定双语歌词如何排版、三栏在小窗口如何收缩、Audio/MV 切换如何隐藏无效首帧。完成评分表主体后，我使用真实 MP3/LRC/MP4 反复测试，并邀请朋友以首次使用者视角测试窗口缩放、分隔线和便携包；由此形成“发现问题—定义体验目标—实现—复测”的迭代闭环。

```text
我/朋友实际操作 → 我记录截图和复现步骤 → 我定义目标行为与验收条件
→ AI 辅助定位和实现候选方案 → 我重新构建、复测并决定是否保留
```

| 试用中发现的问题 | 我定义的用户目标 | 对应优化 |
|---|---|---|
| 原文与中文译文挤在同一行，难以阅读 | 两行应作为同一歌词单元同步呈现 | 解析器合并 `text + translation`；绘制时上下分行，并共享同一个 0–1 Karaoke 进度 |
| 小窗口或便携版中唱盘裁切、滑块遮挡、分栏恢复异常 | 缩小窗口后仍应可完整操作和恢复布局 | 增加尺寸约束、响应式压缩和 splitter 状态校验 |
| Audio/MV 切换出现绿屏或长时间准备状态 | 只在有效视频帧到达后展示 MV，且保持播放位置 | 增加视频首帧门控与二次 seek 校正 |
| 曲目较多时难以确认正在播放项，测试状态也不易清理 | 能快速回到当前曲目，并安全恢复初始测试状态 | 增加当前曲目回正、列表滚动保持和二次确认的 Reset |
| 唱盘转速显示与视觉体验缺乏可控性 | 用户能选择速度，显示数值应与动画一致 | 增加可调 RPM、播放落针和暂停抬臂状态 |
| 朋友未安装 Qt、CMake 等开发环境，无法验证实际交付体验 | 接收者应能解压后直接运行并反馈问题 | 使用部署工具整理 `AuroraPlayer.exe`、Qt 运行库、平台插件和 `ffmpeg.exe`，制作 Windows x64 便携发布包 |

![图 I1：通过微信向未配置开发环境的朋友分发 AuroraPlayer 便携发布包](../demo/evidence/17-portable-user-test.png)

**图 I1　便携发布包的真实分发与试用。** 图中为 v1.1.0 测试发布包通过微信发送给未安装 Qt 的朋友的记录；对方解压后即可直接运行并反馈问题，后续修复形成 v1.1.1 最终版。这使测试不仅覆盖开发机上的构建结果，也覆盖实际交付所需的依赖完整性和首次使用体验。

这些功能额外于作业的基础描述，体现了从“功能可用”到“可理解、可操作、可验证”的用户意识。AI 可协助定位和实现候选方案，但问题是否真实存在、用户希望怎样操作、达到何种程度才算修好，均由我根据测试记录和复测结果决定。

## 8. 持久化、健壮性与性能

曲库使用可读 JSON，位置由 `QStandardPaths::AppDataLocation` 决定；写入使用 `QSaveFile` 的临时文件+原子提交，避免中途退出破坏原文件。界面偏好使用 `QSettings`，适合保存主题、音量、窗口状态、播放位置等键值数据。

| 异常/边界 | 处理方式 |
|---|---|
| 没有同名 LRC | 显示明确空状态，不阻止播放 |
| LRC 不是 UTF-8 | 回退 GB18030/GBK，失败给出 warning |
| 媒体无标签/封面 | 标题回退文件名，唱片中心使用 Aurora 占位封面 |
| 路径含中文/空格 | 使用 QString、QUrl 和参数列表传给 QProcess，不拼接 shell 命令 |
| 配套 MV 丢失 | 隐藏/拒绝切换并提示 Rescan，不破坏主音频 |
| FFmpeg 缺失 | 批量任务立即给出安装说明，播放功能仍可用 |
| JSON 损坏 | 返回空数据并报告解析错误；Reset 可恢复干净状态 |
| 曲目较多时刷新列表 | 保存并恢复滚动位置，双击播放不把列表跳到底部 |
| 小窗口高度 | 响应式布局压缩唱盘并保证控制区可见 |
| 历史打包测试曲残留 | 1.1.1 加载时迁移并清除旧 Portable 的测试 Track |

耗时操作不会同步堵塞 UI：FFmpeg 在独立进程执行；`QAudioDecoder` 通过事件驱动逐缓冲处理；实时 FFT 只保留有限播放窗口；视频切换采用状态机与定时校正而不是阻塞等待。

## 9. UI 与交互设计

三栏分别对应“选择 - 播放 - 跟唱”，让用户视线从左到右自然移动。紫色作为唯一主强调色，深色主题突出封面、歌词和频谱；亮色主题保持相同信息层级。`QSplitter` 允许适配不同屏幕，程序保存分栏尺寸。

播放按钮置于中心并放大；低频操作如主题、歌词渲染和批量转码放在边缘。危险操作使用红色弱强调并二次确认。自建歌单中的 `Add to` 与 `Move to` 分开：前者复制成员关系，后者从当前自建歌单移出再加入目标歌单；`All library` 永远代表总曲库，不允许被“移空”。

曲库与歌单控件的局部标注见图 O7，完整曲库状态见图 M2，无粗黑框的歌单弹层见图 O8。三张图分别证明整体布局、按钮职责和弹层细节，此处不重复铺图。

## 10. 调试与踩坑

### 10.1 波形几乎不动

症状是每段柱高接近，不能证明分析了真实音乐。定位后发现“展示数据”与“播放数据”没有可靠来源。修复时把整曲包络和实时频谱拆开：前者由 Decoder 解码，后者由播放缓冲 FFT；再用合成信号测试频带峰值。这样既改善视觉，也建立了可验证的算法证据。

### 10.2 MV 切换花屏且长时间停在准备状态

直接更换 `QMediaPlayer::source` 并立即显示视频控件时，Windows 后端可能尚未产出首帧，甚至第一次 seek 不生效。解决方案是记录 position/state，先显示加载页，短暂驱动解码，在 `QVideoSink` 收到有效帧后揭示画面；同时做一次有条件的 seek 校正。

### 10.3 扫描后作者为空

仅依赖播放器的 metadata 信号，会导致歌曲必须播放一次才补全作者。修复后把 ID3 读取前移到 Repository 扫描阶段，播放器 metadata 只作为运行时补充。新增自动测试直接构造最小 MP3 标签，验证“不播放也有作者”。

### 10.4 发布包中的测试曲目污染用户曲库

旧 Portable 把验收信号放在 Sample Music，首次启动后会被持久化。1.1.1 增加一次兼容迁移：只识别特定 Portable 路径和测试文件名，删除旧记录但绝不删除磁盘文件，并用持久化回归测试保护。

## 11. 与 AI 的协作过程

### 11.1 工具和分工

本项目使用 OpenAI Codex 辅助代码检索、方案比较、补丁编写、构建测试、截图整理和文档生成。我的职责是确定课程要求和交互目标，逐项运行验收，通过截图与复现步骤指出不符合预期的行为，并决定最终取舍；Codex 负责在限定目录中定位实现、提出可验证方案和执行机械性修改。

开工时，我先提供作业 PDF、samples 参考项目、自己的测试媒体和 VS Code/CMake 构建方式，要求先梳理评分项、目录结构和测试入口，再进入实现。我没有把“做一个播放器”一次性丢给 AI 后直接提交，而是按可验收结果拆分：基础架构 → 必做功能 → 歌词交互 → PCM/FFT → 黑胶动画 → MV 配对/切换 → UI 缺陷 → 打包与文档。每轮都要求先复现，再修改，再构建和测试。

我本人负责在源代码版和 Portable 版中逐项操作，并通过截图、具体歌曲和固定操作顺序记录问题；我还邀请朋友测试不同屏幕尺寸、分隔线、无开发环境启动和首次使用流程。朋友给出的是使用感受，我负责把它整理为明确的复现步骤和验收条件，再让 Codex 辅助修改。最终是否接受实现、哪些功能优先、哪些风险可以保留以及提交哪些文件，均由我在复测后决定。

### 11.2 有效与无效的提示方式

有效提示具有三个要素：可观察症状、目标行为、验收条件。例如“原文与译文上下两行，并用相同百分比从左到右变色”“双击歌曲后左侧滚动位置不能变化”“MP3 和同名 MP4 必须是一个 Track，切换后进度误差应很小”。这类提示能直接转化为状态和测试。

相对无效的是只说“模仿网易云”“做得高级一点”或“频谱更明显”。这些描述缺少边界，AI 容易给出视觉近似但行为不真实的实现。后续我把它们改写为：播放/暂停对应唱臂状态、RPM 对应角速度公式、频谱必须来自 PCM 和 FFT、视频必须等首帧后显示。

### 11.3 重构后的协作对话摘录

以下内容是根据实际开发过程整理的prompt记录。

> 我：外文歌词和中文译文不能挤在同一行。把它们作为一个歌词块，上下两行共享同一时间进度；两行都必须同步从左向右渐变。  
> Codex：我会先检查 LRC 的同时间戳合并，再让 renderer 接收 `text + translation + progress`，用同一裁剪比例分别绘制两行，并补解析/绘制测试。

> 我：现在的波动几乎没有，不能算高阶频谱。PDF 明确提示 QMediaPlayer 不直接给采样，需要真实 PCM。  
> Codex：把整曲波形改为 `QAudioDecoder` 的 RMS/峰值包络；实时部分使用 `QAudioBufferOutput`，做 2048 点 Hann FFT 和对数频带。再用合成低频/高频信号验证峰值移动。

> 我：音频切到 MV 会出现花屏，准备视频也太久，定位问题，构思解决方案。  
> Codex：问题不是按钮，而是媒体后端首帧和 seek 的时序。我会把切换改成状态机：保存位置 → 加载新源 → 可 seek 后定位 → 收到有效帧后显示 → 必要时二次校正。

> 我：Portable 首次启动不应该自带 Aurora Test Signal，也不能误删用户音乐。  
> Codex：只迁移“特定 Portable/Sample Music/Aurora Test Signal.wav”记录；清 JSON 引用而不删文件，并新增回归测试，避免扩大匹配范围。

### 11.4 AI 错误如何被发现和纠正

- 初版可视化更像静态装饰：通过真实歌曲截图发现能量差异不足，改成 PCM/FFT，并新增数值测试。
- 初版 RPM 档位虽能切换，但体感和标注不一致：把动画改为基于实际经过时间的角度公式，并让 selector 和 Widget 使用同一数值。
- 初版视频切换直接显示控件，产生绿屏：根据复现截图改为首帧门控。
- 初版发布包带测试曲：实际启动验收发现后，增加精确迁移规则和测试。
- UI 修改可能引入遮挡、黑框或滚动跳动：每次用固定截图场景和 Qt Test/Smoke Test 复核，而不是只看代码能编译。

这些纠错说明我对 AI 输出采用“假设 - 证据 - 修改 - 回归”的方式，而不是把能编译等同于正确。

## 12. 结论

Aurora Player 完成了大作业要求的 9 项必做功能，并逐项实现了 8 类加分方向；同时围绕课程强调的面向对象设计建立了清晰边界：策略负责变化，控制器隔离框架，服务封装外部能力，Widget 专注交互与绘制，信号槽连接模块。在课程清单之外，双语歌词、黑胶唱盘、Audio/MV 同曲切换和响应式布局来自我与朋友的实际测试反馈。PDF 功能与个人扩展在报告中分别列出，且都有真实数据链或可复现操作支撑。设计文档、演示材料、源码和 CMake 构建入口共同构成可检查、可运行、可解释的完整提交。

## 附录 A：构建入口

在 VS Code 中直接打开 `music-player`：

1. `Ctrl+Shift+P` → `CMake: Select a Kit`，选择 Qt 对应 MinGW Kit。
2. `CMake: Configure`。
3. `CMake: Build`。
4. 运行目标选择 `AuroraPlayer`，执行 `CMake: Run Without Debugging`。
5. 执行 `CMake: Run Tests`，预期 `core`、`lyrics_widget`、`gui_smoke` 全部通过。

命令行和完整人工验收步骤见 [TEST_PLAN.md](TEST_PLAN.md)。
