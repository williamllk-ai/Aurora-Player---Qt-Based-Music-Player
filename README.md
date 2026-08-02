# Aurora Player - Qt 音乐播放器大作业

Aurora Player 是一个基于 Qt 6 Widgets 的桌面音乐播放器。项目完整实现 PDF 要求的 9 项必做功能、面向对象设计要求，并实现歌词特效、高阶 PCM/FFT 可视化、MV、黑胶唱盘、封面标签、批量转码、多主题、自建歌单和断点恢复等加分项。

推荐审阅顺序：

1. 按第 1 节从 VS Code 完成一次干净构建并运行。
2. 按第 3 节评分表逐项检查。
3. 需要完整操作步骤时查看 [TEST_PLAN.md](docs/TEST_PLAN.md)。
4. 参考 [demo/screenshots](demo/screenshots) 中的 01-10 验收截图。
5. 答辩前阅读 [设计报告](docs/DESIGN_REPORT.md)，并打开 [网页演示](presentation/index.html) 与 [5 分钟提词](presentation/PRESENTER_NOTES.md)。

![PCM 波形、实时 FFT 频谱和同步歌词](demo/screenshots/06-pcm-fft-spectrum.png)

## 1. 构建和运行

### 1.1 环境

- Windows 10/11
- VS Code，安装 `CMake Tools` 和 `C/C++` 扩展
- Qt 6.5 或更高版本，包含 `Widgets`、`Multimedia`、`MultimediaWidgets`、`Qt Test`
- CMake 3.19+
- Ninja
- MinGW 64-bit

本项目验收环境：

```text
Qt 6.11.1
MinGW 13.1
Ninja
CMake
FFmpeg 8.1.2
```

### 1.2 VS Code + CMake Tools（推荐）

必须直接用 VS Code 打开 `music-player` 文件夹，而不是打开它的上级目录：

```text
D:\SJTU\13B\Program_Design_Practice\big homework\music-player
```

然后依次执行：

1. `Ctrl+Shift+P` -> `CMake: Select a Kit`。
2. 选择 D 盘 Qt 对应的 MinGW Kit，例如 Qt 6.11.1 / MinGW 13.1。
3. `Ctrl+Shift+P` -> `CMake: Configure`。
4. `Ctrl+Shift+P` -> `CMake: Build`。
5. 将运行目标选择为 `AuroraPlayer`。
6. 点击 VS Code 状态栏运行按钮，或执行 `CMake: Run Without Debugging`。

不要把 `AuroraCoreTests` 或 `AuroraWidgetTests` 当作主程序运行；它们是自动测试目标。

若需要重新从零配置，执行：

```text
CMake: Delete Cache and Reconfigure
```

预期结果：

- Configure 和 Build 均无错误。
- 生成并启动 `AuroraPlayer.exe`。
- 主窗口显示 Library、Now Playing 和 Lyrics 三个区域。

### 1.3 自动测试

构建完成后执行：

```text
Ctrl+Shift+P -> CMake: Run Tests
```

也可以在项目根目录的 PowerShell 中执行：

```powershell
$env:PATH = "D:\Qt\6.11.1\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;" + $env:PATH
ctest --test-dir build --output-on-failure
```

预期：

```text
core             Passed
lyrics_widget    Passed
gui_smoke        Passed
100% tests passed
```

如果 CMake Tools 使用了其他构建目录，以其状态栏显示的 Build Directory 为准。

## 2. FFmpeg 和测试数据

播放功能由 Qt Multimedia 完成，不依赖外部 FFmpeg。FFmpeg 仅用于转码。

当前本机使用方式：

```text
music-player/
└─ ffmpeg.exe
```

程序会依次检查：

1. 环境变量 `AURORA_FFMPEG`；
2. EXE 同目录及其 `tools` 子目录；
3. 当前工作目录；
4. CMake 常见构建目录对应的项目目录；
5. 系统 `PATH`。

`ffmpeg.exe` 体积较大，已被 `.gitignore` 排除，不会提交到 Git。换电脑时可从 [FFmpeg 官方下载页](https://ffmpeg.org/download.html) 获取预编译版本，并放到项目根目录；若未自动找到，可设置：

```powershell
$env:AURORA_FFMPEG = "D:\path\to\ffmpeg.exe"
```

测试素材：

- `../data1`、`../data2`：本地 MP3、LRC 和配套 MP4，不提交。
- `test_media/Aurora Test Signal.wav`：项目自带的 CC0 测试音频。
- `test_media/Aurora Test Signal.lrc`：与测试音频配套的自制歌词。
- `test_media/LICENSE.md`：测试素材许可说明。

## 3. PDF 评分项对照（必做 90 分）

| 评分项 | 分值 | 实现与验收入口 |
|---|---:|---|
| 能编译、能运行 | 8 | 标准 CMake 工程；按第 1 节使用 CMake Tools 一次 Configure、Build、Run。 |
| 扫描与播放列表持久化 | 9 | `Add folder` 递归扫描，`Rescan` 更新；JSON 保存曲库，重启直接恢复。 |
| 播放控制与进度条 | 11 | 播放、暂停、停止、上一首、下一首、音量；普通进度条和波形均可 seek；显示当前/总时间。 |
| 歌曲信息 | 4 | 读取标题、歌手、专辑和封面；无标签时才使用文件名。 |
| 歌词解析、同步与微调 | 20 | 自动加载同名 LRC；支持多时间戳、`ti/ar/offset`、UTF-8/GBK；同步高亮和每曲 ±0.5 秒偏移持久化。 |
| 歌词拖动、跳转与回弹 | 9 | 拖动/滚轮自由浏览；中间行播放按钮跳转；3 秒无操作恢复自动跟随。 |
| 三种播放模式 | 4 | 列表循环、单曲循环、随机播放；歌曲结束后按策略自动选下一首。 |
| 搜索和过滤 | 4 | 按标题、歌手、专辑或文件名实时过滤；清空恢复。 |
| 异步转码 | 10 | `QProcess` 调用 FFmpeg；批量队列、格式/码率/采样率选项、状态和百分比，界面不卡死。 |
| QSS 美化 | 3 | 暗色/亮色主题、圆角面板、悬停/选中效果、统一配色和间距。 |
| 代码设计 | 8 | Track、Playlist、LibraryRepository、LrcParser、PlayerController、Transcoder 职责分离；两处策略多态。 |
| 合计 | **90** | 9 项必做、构建运行和设计要求均有实现。 |

完整录屏测试步骤见 [docs/TEST_PLAN.md](docs/TEST_PLAN.md)。

## 4. PDF 选做评分项对照（最多 +10）

| PDF 选做类别 | 完成情况 | 实现与验收入口 |
|---|---|---|
| 歌词特效 | **已完成** | Classic/Karaoke 多态；外文原文和中文译文上下两行共享同一进度，从左向右同步渐变。 |
| 音频可视化 / 频谱 | **已完成（高阶）** | `QAudioDecoder` 解码整曲 PCM 得到 RMS/Peak 包络；`QAudioBufferOutput` + 2048 点 Hann FFT 实现 28 段实时频谱。 |
| MV / 视频播放 | **已完成** | 支持 MP4/MKV/MOV/M4V/WebM；同名 MP3 与 MV 合并为一个 Track，通过 `MV/Audio` 按当前进度切换。 |
| 封面与标签 | **已完成** | 扫描阶段读取标题、歌手、专辑和封面，导入后立即显示，不必先播放。 |
| 转码增强 | **已完成** | 批量队列，可选格式、码率和采样率，显示单项与总体进度。 |
| 多主题 / 换肤 | **已完成** | 暗色/亮色主题运行时切换并记忆。 |
| 自建歌单 / 分类 | **已完成** | New list、Add to、Move to、Remove、Delete list，全部持久化。 |
| 记住上次播放 | **已完成** | 恢复歌曲、播放位置、音量、播放模式、主题、歌词渲染模式和 RPM。 |

以上覆盖 PDF 列出的 8 类选做项；加分按评分细则最多计 **+10 分**。此外，根据我个人测试和朋友试用的反馈，还增加了黑胶唱盘与唱臂动画、响应式三栏伸缩、当前歌曲回正、安全 Reset、视频首帧门控、列表滚动位置保持和便携版独立运行等非评分表基础要求。

## 5. 代码设计说明

项目按照“数据模型、领域逻辑、基础服务、播放器适配、视图”分层。`Track` 保存主音频、可选 MV、标题、歌手、专辑、时长等单曲数据；`Playlist` 管理 Track 集合、当前项、搜索和播放模式；`LibraryRepository` 负责递归扫描、音频/MV 配对以及 JSON 原子读写；`LrcParser` 负责歌词编码、元标签、多时间戳和双语歌词块解析；`PlayerController` 组合封装 `QMediaPlayer`、`QAudioOutput` 和 `QAudioBufferOutput`；`Transcoder` 独立封装异步 FFmpeg 队列。界面层不直接管理底层播放器细节。

项目使用了两处多态。第一处是 `PlaybackStrategy`：列表循环、单曲循环和随机播放通过统一接口决定下一首。第二处是 `LyricsRenderer`：Classic 与 Karaoke 渲染器共享绘制接口，界面可在运行时切换。组合用于播放器、波形分析器、歌词组件和黑胶组件之间的协作。难点主要是歌词交互、实时 PCM/FFT 和 Audio/MV 进度切换：歌词组件同时维护播放位置与浏览位置，通过定时器实现三秒回弹；波形后台解码与实时频谱分离，避免阻塞播放；切换 MV 时等待新媒体可 seek 后恢复原位置。

这种拆分降低了界面与业务逻辑的耦合，也便于单元测试、功能替换和后续扩展。

### 5.1 关键技术流程与取舍

```text
整曲波形：媒体文件 → QAudioDecoder → PCM → RMS/Peak → 可 seek 波形
实时频谱：播放缓冲 → QAudioBufferOutput → Hann FFT → 28 段频谱
异步转码：参数/文件队列 → QProcess → FFmpeg → 进度信号 → 界面更新
Audio/MV：保存 position/state → 切换媒体源 → 可 seek 后定位 → 有效首帧显示
```

整曲分析、实时播放和外部转码采用不同数据链，避免用视觉模拟代替真实音频数据，也避免在 UI 主线程同步等待。双语歌词、界面伸缩、黑胶交互、当前曲目定位和更稳定的 Audio/MV 切换，是我在完成作业基础要求后，根据实际测试结果提出并继续迭代的功能。

### 5.2 AI 协作说明

我在开工时提供了作业 PDF、samples 目录、测试媒体和自己的 VS Code/CMake 构建方式，并把目标拆成“必做评分项、选做项、目录规范、自动测试和文档”几组可验收任务。Codex 用于辅助检索代码、比较技术方案、生成候选补丁以及执行机械性的构建与回归检查。

开发过程中，我本人持续用真实 MP3/LRC/MP4 构建和操作程序，通过截图与复现步骤指出频谱不明显、双语歌词挤行、列表跳动、控件遮挡、MV 绿屏等问题；我也让朋友测试不同窗口尺寸、分隔线和便携包启动，再把反馈整理成“现象、目标行为、验收条件”交给 AI 辅助修改。每轮结果都由我重新构建、按相同步骤复测并决定接受、继续修改或舍弃，因此最终需求、优先级、测试数据、交互取舍和验收结论由我负责，AI 是实现与排查工具，而不是替代我的测试和判断。

## 6. 项目结构

```text
music-player/
├─ CMakeLists.txt
├─ README.md
├─ src/
│  ├─ model/               # Track、Playlist、播放策略
│  ├─ lyrics/              # LRC 解析
│  ├─ player/              # QMediaPlayer 封装
│  ├─ services/            # 曲库、转码、波形/频谱
│  └─ ui/                  # 主窗口、歌词、黑胶、波形控件
├─ resources/styles/       # 暗色与亮色 QSS
├─ tests/                  # Qt 自动测试
├─ test_media/             # CC0 测试音频、LRC、许可
├─ demo/screenshots/       # 01-10 验收截图
├─ docs/TEST_PLAN.md       # 完整录屏测试流程
└─ tools/                  # 命令行构建和测试辅助脚本
```

运行时数据通过 `QStandardPaths::AppDataLocation` 保存，Windows 通常位于：

```text
%APPDATA%\SJTU\AuroraPlayer\
```

代码不硬编码用户音乐目录；源代码中的字符串、注释和标识符使用英文，中文歌词从外部 LRC 或媒体标签读取。

## 7. 演示材料

- [01 播放、封面、波形和同步歌词](demo/screenshots/01-playback-lyrics.png)
- [02 歌词拖动、跳转和自动回弹](demo/screenshots/02-lyrics-browse-jump.png)
- [03 异步批量转码进度](demo/screenshots/03-transcode-status.png)
- [04 双语歌词和播放状态黑胶](demo/screenshots/04-bilingual-turntable.png)
- [05 暂停状态和唱臂抬起](demo/screenshots/05-turntable-paused.png)
- [06 PCM 波形和实时 FFT](demo/screenshots/06-pcm-fft-spectrum.png)
- [07 歌单、Reset 和音量控件](demo/screenshots/07-library-controls.png)
- [08 无黑框歌单下拉弹层](demo/screenshots/08-playlist-popup.png)
- [09 Audio/MV 合并和切换](demo/screenshots/09-audio-mv-switch.png)
- [10 Aurora 内真实 MV 画面、进度与歌词](demo/screenshots/10-mv-playing.png)

## 8. 提交内容

提交包应包含：

- 完整源码与 `CMakeLists.txt`
- 本 README 和设计说明
- `docs/TEST_PLAN.md`
- `demo/screenshots/01-10`
- `test_media` 中的自制 WAV、LRC 和许可证
- 演示录屏，至少展示播放、歌词同步、歌词拖动/跳转和异步转码

提交包不包含：

- `build/`、`.tmp-*` 等构建缓存
- `ffmpeg.exe`
- `data1/`、`data2/` 中的私人媒体
- IDE 状态和本地运行数据
