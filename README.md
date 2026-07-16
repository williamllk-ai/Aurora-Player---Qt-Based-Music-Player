# Aurora Player - Qt 音乐播放器大作业

Aurora Player 是一个用 Qt 6 Widgets 编写的桌面音乐播放器，按《大作业：Qt 音乐播放器》逐项实现了 9 个必做功能，并实现了双语歌词块、卡拉 OK 特效、旋转黑胶唱盘、真实波形、MV、封面标签、批量转码、多主题、自建歌单和断点恢复等加分项。源码中的字符串、注释和标识符均使用英文；中文内容只来自外部 LRC/媒体标签和本文档。

![渐进 PCM 波形、实时 FFT 频谱和同步歌词](demo/screenshots/06-pcm-fft-spectrum.png)

## 1. 环境要求

- Windows 10/11（课程环境已验证）
- Qt 6.5 或更新版本，必须安装 `Widgets`、`Multimedia`、`MultimediaWidgets`；测试还需 `QtTest`。Qt 6.8+ 可启用 `QAudioBufferOutput` 当前播放 PCM 实时频谱，本项目验收版本为 Qt 6.11.1。
- CMake 3.19+、Ninja、支持 C++17 的 MinGW
- 转码需 FFmpeg；播放不依赖外部 FFmpeg

本机实际验收环境：Qt 6.11.1、MinGW 13.1、Ninja、CMake、FFmpeg 8.1.2。

## 2. 从零编译、测试和运行

在本目录打开 PowerShell。以下命令与课程样例的 Qt 路径一致：

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH=D:/Qt/6.11.1/mingw_64 `
  -DCMAKE_MAKE_PROGRAM=D:/Qt/Tools/Ninja/ninja.exe `
  -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe

cmake --build build --parallel 4

$env:PATH = "D:\Qt\6.11.1\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;" + $env:PATH
ctest --test-dir build --output-on-failure
.\build\AuroraPlayer.exe
```

也可直接运行：

```powershell
powershell -ExecutionPolicy Bypass -File tools/build_and_test.ps1
```

测试包含：

- `core`：Track JSON、LRC 多时间戳/元标签/偏移、歌词二分同步、播放列表去重/搜索/三种策略、递归扫描、音频/MV 自动配对、曲库空数据重置，以及 PCM 包络、FFT 频带定位和播放器实时缓冲频谱。
- `lyrics_widget`：用真实鼠标事件验证歌词拖动进入浏览、中间按钮 seek、3 秒自动回弹。
- `gui_smoke`：使用 Qt `offscreen` 平台启动完整主窗口，确认资源、Multimedia 对象、歌单移动/重置按钮、无阴影下拉弹层和音量滑块安全高度均正常。
- 手工验收：见第 8 节及 [TEST_PLAN.md](docs/TEST_PLAN.md)。

若双击 EXE 提示缺少 Qt DLL，可在发布目录执行：

```powershell
D:\Qt\6.11.1\mingw_64\bin\windeployqt.exe .\build\AuroraPlayer.exe
```

## 3. FFmpeg 配置

可从 [FFmpeg 官方下载页](https://ffmpeg.org/download.html) 进入 Windows 构建页面下载，也可使用 gyan.dev 的 full build。本项目实际使用根目录已有的 `ffmpeg.exe` 完成了异步转码验收。

程序按以下顺序寻找 FFmpeg：

1. 环境变量 `AURORA_FFMPEG` 指向的完整路径；
2. 与 `AuroraPlayer.exe` 同目录的 `ffmpeg.exe`；
3. EXE 旁的 `tools/ffmpeg.exe`；
4. 当前工作目录、课程工程上级目录；
5. 系统 `PATH`。

提交或换电脑后，最简单的方式是把 `ffmpeg.exe` 放在 `AuroraPlayer.exe` 旁边。FFmpeg 文件较大，因此源码包没有重复复制它。

## 4. 目录结构

```text
music-player/
├─ CMakeLists.txt                 # 从零构建应用和测试
├─ README.md                      # 编译、运行、功能、设计与验收
├─ src/
│  ├─ main.cpp                    # 程序入口及自动化 smoke/demo 参数
│  ├─ model/
│  │  ├─ track.*                  # 单曲数据与 JSON
│  │  ├─ playlist.*               # 曲库、过滤、当前项、播放模式
│  │  └─ playbackstrategy.*       # 三种“下一首”多态策略
│  ├─ lyrics/
│  │  └─ lrcparser.*              # UTF-8/GB18030、元标签、多时间戳、偏移
│  ├─ player/
│  │  └─ playercontroller.*       # QMediaPlayer/QAudioOutput 封装
│  ├─ services/
│  │  ├─ libraryrepository.*      # 递归扫描与 JSON 持久化
│  │  ├─ transcoder.*             # QProcess 异步批量转码与进度解析
│  │  └─ waveformanalyzer.*       # QAudioDecoder 包络与实时 PCM/FFT 分析
│  └─ ui/
│     ├─ mainwindow.*             # 视图编排和用户操作
│     ├─ lyricswidget.*           # 绘制、拖动、跳转、3 秒回弹
│     ├─ lyricsrenderer.*         # Classic/Karaoke 多态渲染
│     ├─ turntablewidget.*        # 黑胶、旋转封面、唱臂/唱头动画
│     └─ waveformwidget.*         # 可 seek 波形、实时频谱与峰值保持
├─ resources/
│  ├─ resources.qrc
│  └─ styles/                     # 暗色/亮色 QSS
├─ tests/test_core.cpp            # QtTest 单元测试
├─ test_media/                    # CC0 自生成 WAV + 同名 LRC + 许可证
├─ demo/screenshots/              # 九张验收演示图
├─ docs/TEST_PLAN.md              # 逐项手工验收步骤
└─ tools/
   ├─ build_and_test.ps1          # 一键配置、编译、测试
   └─ generate_test_audio.py      # 可复现 CC0 测试音频
```

运行时曲库保存在 `QStandardPaths::AppDataLocation` 下的 `library.json`，Windows 通常为 `%APPDATA%\SJTU\AuroraPlayer\library.json`。自动测试也可用 `AURORA_DATA_DIR` 临时改写该目录。主题、音量、播放模式和断点位置由 `QSettings` 保存；代码没有硬编码用户绝对路径。

## 5. 必做功能完成表（90/90 对照）

| PDF 要求 | 实现与验收入口 |
|---|---|
| 1. 扫描、播放列表、持久化 | `Add folder` 递归扫描 MP3/FLAC/WAV/M4A/AAC/OGG/OPUS/WMA/MP4/MKV/MOV/M4V/WebM；同目录同主文件名的音频与 MV 合并为一个 Track；按规范保存 JSON；`Rescan` 合并多个根目录并保留标签。 |
| 2. 播放控制 | 播放/暂停/停止/上一首/下一首、音量；普通进度条和波形均可拖动 seek；显示当前/总时间。 |
| 3. 歌曲信息 | 播放器读取媒体标签的标题、歌手、专辑、封面，无标题才退回文件名；切歌即时刷新并回写曲库。 |
| 4. LRC 同步与微调 | 自动找同名 LRC；支持一行多时间戳、`ti/ar/offset`、UTF-8 和 Windows GB18030/GBK；识别“原文 + 双空格 + 译文”及相同时间戳双行；二分定位当前双语块；每首歌独立保存 ±0.5 秒偏移。 |
| 5. 歌词拖动与跳转 | 鼠标拖动/滚轮浏览时暂停跟随；中间行出现圆形播放按钮；点击按该行有效时间 seek 并继续播放；不点击 3 秒自动回弹。 |
| 6. 播放模式 | `List loop`、`Repeat one`、`Shuffle` 三种可见模式；EndOfMedia 由不同策略决定下一首，随机模式不连续重复当前曲。 |
| 7. 搜索过滤 | 输入标题、歌手、专辑或文件名时实时过滤；清空立即恢复；自建歌单内也可过滤。 |
| 8. 转码 | 多选歌曲后 `Batch transcode`；可选 MP3/FLAC/OGG/WAV、128–320 kbps、44.1/48 kHz；QProcess 串行异步队列，解析 duration/time 显示单文件和总体进度。 |
| 9. QSS 美化 | 暗/亮两套 QSS，圆角卡片、渐变封面占位、悬停/选中效果、统一间距和配色；主题运行时切换并持久化。 |

## 6. 加分项

- 外文原文和中文译文合并成上下两行的同步歌词块；两行共享一个时段，并按同一百分比从左向右渐变。
- 卡拉 OK 渐变逐字进度效果；可运行时切换 Classic 渲染，两个渲染器继承同一接口。
- 网易云音乐风格黑胶唱盘：专辑图在唱片中心随播放旋转，暂停保持当前角度；唱臂和唱头播放时落盘、暂停/停止时平滑抬回。
- `QAudioDecoder` 异步解码 PCM：以 25 ms 固定窗计算 `72% RMS + 28% peak`，用 5/95 分位归一化并生成 360 点整曲包络；每推进约 5% 渐进填充一次，已播放/未播放分色，波形本身可 seek。
- 高阶实时频谱：Qt 6.8+ 的 `QAudioBufferOutput` 从 `QMediaPlayer` 取得当前播放位置的真实 PCM；采用 2048 点 Hann 窗 FFT、28 个 35 Hz 至 Nyquist 附近的对数频带、静音门限、对数压缩、快升慢降平滑和峰值保持。直接拖动进度后也分析新的播放位置，不依赖后台整曲解码进度。
- MP4/MKV/MOV/M4V/WebM 扫描与 `QVideoWidget` MV 播放。同目录中的 `Song.mp3 + Song.mp4` 或 `Song.mp3 + Song-MV.mp4` 自动成为一个曲目条目，列表和标题旁显示 `MV` 标记；点击标题旁 `MV` 按钮按当前进度切到视频，按钮变为 `Audio`，可原位置切回旋转唱盘。没有匹配音频的独立视频仍可作为视频条目播放。
- 读取专辑封面、标题、歌手和专辑标签。
- 批量转码、格式/码率/采样率选项、实时百分比。
- 暗色/亮色主题运行时换肤并记忆。
- 自建歌单、加歌、移歌、删歌单，全部持久化。
- 清晰的歌单操作：`Add to...` 复制到目标歌单；`Move to...` 从自建歌单移动到另一歌单；`All library` 是不可移出的总曲库视图。`Remove/Delete list/Reset` 都不会删除硬盘媒体。
- 启动恢复上次歌曲、播放位置、音量和播放模式（恢复后默认不擅自自动播放）。

## 7. 设计说明（约 500 字）

工程按“数据、领域逻辑、基础服务、播放器适配、视图”分层。`Track` 描述一首歌曲的主音频、可选配套 MV 及其标签，而不是把同一首歌复制成两个列表项；`Playlist` 拥有 Track 集合，负责去重、当前项、搜索和模式，不碰任何控件。`LibraryRepository` 独立处理递归扫描、同目录文件名配对与 JSON 原子写入。`LyricsDocument/LrcParser` 把编码、元标签、多时间戳及双语拆分集中起来：双空格分隔或相同时间戳的两行会合成一个含原文和译文的对象，因此高亮、拖动、跳转不会错开。`PlayerController` 用组合封装 `QMediaPlayer`、`QAudioOutput` 与 `QAudioBufferOutput`；后者只转发正在播放的 PCM，不承担界面绘制。`Transcoder` 封装异步 `QProcess` 队列。多态使用在两处：三个 `PlaybackStrategy` 子类决定播放结束后的索引；Classic 和 Karaoke 两个 `LyricsRenderer` 子类共享绘制接口，后者按同一百分比分别裁剪两行文字，实现同步渐变。`MainWindow` 只连接对象和更新视图，并在 Audio/MV 切换时等待媒体可 seek 后恢复原播放位置。歌词组件同时维护“当前播放块”和“浏览中心块”，定时器在三秒无操作后恢复跟随；有效时间统一叠加文件偏移与每曲用户偏移。`TurntableWidget` 组合定时旋转和属性动画：只在播放时累计唱片角度，暂停时保留角度，并将唱臂进度平滑插值到落针或抬臂位置。`WaveformAnalyzer` 同时处理后台整曲包络和当前播放缓冲的 FFT；`WaveformWidget` 只负责平滑与绘制，两条路径均不阻塞播放。

## 8. 最快验收流程

1. 可先点 `Reset` 并确认，清空旧测试状态；该操作不会删除本地音乐。再点 `Add folder`，选择仓库上级的 `data`；确认 5 首歌出现。关闭再开，确认无需扫描仍在。
2. 双击带 LRC 的歌；检查标签/封面、播放按钮、时间、进度 seek、波形 seek、音量和上下曲。观察上排 PCM 包络随分析进度渐进填充、下排 28 段频谱随音乐跳动；暂停后频谱平滑回落，拖动到新位置后频谱立即改变。
3. 观察外文原文与中文译文分成上下两行；确认两行作为整体同步从左向右渐变。点 `-0.5 s/+0.5 s`，确认立即变化；重启后偏移仍在。
4. 在歌词区拖动或滚轮滚动；确认中心播放按钮出现。点它应跳到该句；再次拖动但不点，3 秒后应回弹。
5. 切三种播放模式，把进度拖到末尾观察自动行为；输入搜索关键字再清空。
6. 新建两个歌单：在 `All library` 用 `Add to.../Move to...` 加入目标歌单；在自建歌单之间用 `Move to...` 真正移动；用 `Remove` 只移出当前歌单。重启检查持久化；切换主题后重启检查记忆。
7. 多选一到两首，点 `Batch transcode`，选择 MP3 和输出目录；转码时持续拖动窗口以证明界面不卡，结束后播放输出文件。
8. 在同一目录准备 `Song.mp3 + Song.mp4`（或 `Song-MV.mp4`），点击 `Rescan`；确认列表只有一个 `Song · MV` 条目。播放到中途后点击标题旁 `MV`，确认切到视频且进度连续；点击 `Audio` 回到唱盘。再放入一个无同名音频的视频，确认它仍可作为独立视频播放。

逐项覆盖 PDF 9 个必做任务、代码设计、提交要求和全部加分项的完整流程见 [docs/TEST_PLAN.md](docs/TEST_PLAN.md)。

## 9. 演示与测试素材

- [播放、封面、PCM 波形、同步歌词](demo/screenshots/01-playback-lyrics.png)
- [歌词拖动浏览与中间跳转按钮](demo/screenshots/02-lyrics-browse-jump.png)
- [异步批量转码进度](demo/screenshots/03-transcode-status.png)
- [双语歌词与播放时落针唱盘](demo/screenshots/04-bilingual-turntable.png)
- [暂停时唱片停止并抬起唱臂](demo/screenshots/05-turntable-paused.png)
- [渐进 PCM 波形与播放器实时 FFT 频谱](demo/screenshots/06-pcm-fft-spectrum.png)
- [歌单移动、重置按钮与完整音量滑块](demo/screenshots/07-library-controls.png)
- [无黑色粗框的 All library 下拉弹层](demo/screenshots/08-playlist-popup.png)
- [音频/MV 单曲合并、Audio 回切按钮与进度联动](demo/screenshots/09-audio-mv-switch.png)
- `test_media/Aurora Test Signal.wav` 与同名 LRC 由项目脚本生成，采用 CC0，无第三方录音或旋律；可运行 `python tools/generate_test_audio.py` 重建。
