# Aurora Player 完整验收测试流程

本文严格对应《大作业：Qt 音乐播放器》的 9 个必做功能、代码设计要求、提交要求和加分项。建议按顺序执行，并在每项右侧记录“通过/失败/备注”。

## 0. 测试环境与素材

推荐环境：

- Windows 10/11
- VS Code，安装 `CMake Tools` 和 `C/C++` 扩展
- Qt 6.11.1 MinGW 64-bit（Qt 6.5+ 可编译；实时 PCM 频谱需要 Qt 6.8+）
- CMake 3.19+
- Ninja
- `music-player/ffmpeg.exe`，仅用于转码

测试素材：

- `../data1`、`../data2`：本地 MP3、LRC 和配套 MP4，不提交到 Git
- `test_media/Aurora Test Signal.wav`：项目自带的 CC0 测试信号
- `test_media/Aurora Test Signal.lrc`：与测试信号对应的自制歌词

录屏前先确认：

```powershell
cd "D:\SJTU\13B\Program_Design_Practice\big homework\music-player"
Test-Path .\ffmpeg.exe
Get-ChildItem ..\data1
Get-ChildItem ..\data2
```

预期：FFmpeg 返回 `True`，两个测试数据目录均能列出文件。

建议按本文顺序连续录制：从零构建 -> 自动测试 -> Reset -> M1-M9 -> 歌单与加分项。构建输出、关键按钮状态、时间跳转和转码完成提示应尽量保留在画面中。

## 1. 使用 VS Code 从零构建和运行（8 分）

### 1.1 打开正确目录

关闭旧工程窗口，然后在 VS Code 中直接打开：

```text
D:\SJTU\13B\Program_Design_Practice\big homework\music-player
```

不要打开 `big homework` 上级目录，否则 CMake Tools 可能把构建目录放到项目外部，不利于录屏说明。

### 1.2 选择 Qt Kit

1. 按 `Ctrl+Shift+P`。
2. 执行 `CMake: Select a Kit`。
3. 选择 D 盘 Qt 对应的 MinGW Kit，例如 Qt 6.11.1 / MinGW 13.1。
4. 若列表中没有该 Kit，先执行 `CMake: Scan for Kits`，再重新选择。

不要选择 MSVC Kit，因为当前验收环境和 Qt 安装使用的是 MinGW。

### 1.3 Configure

按 `Ctrl+Shift+P`，执行：

```text
CMake: Configure
```

预期：

- CMake 找到 Qt6 Core、Gui、Widgets、Multimedia、MultimediaWidgets 和 Test。
- 配置过程无 error。
- 项目根目录下生成或更新 `build/`。

若要录制“真正从零构建”，先执行：

```text
CMake: Delete Cache and Reconfigure
```

### 1.4 Build

按 `Ctrl+Shift+P`，执行：

```text
CMake: Build
```

预期：

- 编译和链接成功。
- 生成主程序目标 `AuroraPlayer`。
- 同时生成测试目标 `AuroraCoreTests` 和 `AuroraWidgetTests`。
- 没有 C++ 编译错误。

### 1.5 Run

1. 在 VS Code 状态栏把运行目标设为 `AuroraPlayer`。
2. 点击运行按钮，或执行 `CMake: Run Without Debugging`。
3. 确认主窗口正常显示。

不要选择 `AuroraCoreTests` 或 `AuroraWidgetTests` 作为主程序，它们只用于自动测试。

通过标准：一次 Configure、Build、Run 成功，程序能正常启动，满足 PDF“能编译、能运行”8 分。

## 2. 自动化测试

构建完成后执行：

```text
Ctrl+Shift+P -> CMake: Run Tests
```

如果当前版本的 CMake Tools 没显示该命令，可在 VS Code 的项目根目录终端执行：

```powershell
$env:PATH = "D:\Qt\6.11.1\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;" + $env:PATH
ctest --test-dir build --output-on-failure
```

如果状态栏显示的 Build Directory 不是 `build`，将命令中的 `build` 换成实际目录。

预期：

```text
core             Passed
lyrics_widget    Passed
gui_smoke        Passed
100% tests passed, 0 tests failed out of 3
```

覆盖内容：

- Track JSON、扫描、音频/MV 自动配对、曲库/歌单/歌词偏移持久化和空数据重置
- LRC 元标签、多时间戳、偏移、双语拆分和二分同步
- 三种播放策略、搜索过滤
- 歌词拖动、中心跳转按钮、3 秒自动回弹
- 黑胶旋转、暂停冻结、唱臂动画
- PCM 包络、FFT 频带定位和播放器实时音频缓冲频谱
- GUI 启动、`Add to...`、`Move to...`、`Reset`、`MV/Audio` 切换入口、无阴影歌单弹层和音量滑块安全高度

## 3. 测试前重置

运行方式：通过 CMake Tools 运行 `AuroraPlayer`。

操作：

1. 点击左下角 `Reset`。
2. 第一次选择 `Cancel`。
3. 确认原曲库和设置没有变化。
4. 再次点击 `Reset`，选择 `Yes`。
5. 检查总曲库、自建歌单、歌词偏移、断点、搜索内容和主题状态被重置。
6. 在资源管理器中检查 `../data1` 和 `../data2`，媒体文件必须仍然存在。

预期：Reset 只清空应用记录和设置，绝不删除、移动或修改本地媒体文件。

## 4. PDF 九项必做功能

### M1 扫描歌曲、播放列表和持久化（9 分）

1. 点击 `Add folder`，先选择 `../data1`。
2. 检查其中 3 首歌曲全部出现，配套 MP4 不应被重复显示成另一首歌。
3. 双击任意歌曲，确认能够播放。
4. 关闭程序后重新启动，不点击 `Rescan`。
5. 确认这 3 首歌仍然存在。
6. 再次添加同一个 `../data1`，确认数量不增加。
7. 点击 `Add folder` 添加 `../data2`，确认总曲库增加到 5 首歌。
8. 点击 `Add folder` 添加 `test_media`，确认 WAV 能合并进入曲库。
9. 点击 `Rescan`，确认所有已记录的根目录被重新扫描。

通过标准：递归扫描、去重、双击播放、多个根目录合并、关闭重启后直接恢复曲库。

### M2 基本播放控制、进度和时间（11 分）

1. 双击歌曲播放。
2. 依次测试播放、暂停、继续、停止、上一首、下一首。
3. 从 0 到 100 拖动 `Volume`，确认声音连续变化，圆形手柄没有裁切。
4. 拖动普通进度条到 25%、50%、75%。
5. 点击或拖动上排波形到另一位置。
6. 检查时间显示格式为 `mm:ss / mm:ss`，并与跳转位置一致。

通过标准：所有按钮状态正确；两种进度跳转均可 seek；当前时间和总时长正确。

### M3 当前歌曲信息（4 分）

1. 播放 `../data1` 或 `../data2` 中带 ID3 标签和封面的 MP3。
2. 检查标题、歌手、专辑和封面是否来自媒体标签。
3. 播放 `test_media/Aurora Test Signal.wav`。
4. 检查无标签时才回退到文件名。
5. 连续切换两首歌，确认信息立即刷新，不残留上一首数据。

通过标准：有标签读标签，无标签回退文件名，切歌同步刷新。

### M4 LRC 解析、同步和时间微调（20 分）

1. 播放带同名 LRC 的歌曲。
2. 确认程序自动找到 LRC，不需要手动选择。
3. 观察至少 30 秒，当前歌词必须跟随播放逐行切换并高亮。
4. 检查 LRC 的多时间戳、`ti/ar/offset` 不会被显示成歌词正文。
5. 点击 `+0.5 s` 两次，确认歌词整体后移 1 秒且立即生效。
6. 点击 `-0.5 s` 两次，确认能够反向校正。
7. 将偏移设置为非零值，关闭并重启，再播放同一首歌。
8. 确认该首歌的偏移仍然保留，并且不会错误应用到另一首歌。

通过标准：自动加载、正确解析、同步高亮、正负微调立即生效、每首歌独立持久化。

### M5 歌词拖动浏览、跳转和自动回弹（9 分）

1. 播放带 LRC 的歌曲。
2. 在歌词区域上下拖动或滚轮滚动。
3. 确认整段歌词随拖动移动，自动跟随暂时停止。
4. 检查屏幕中间歌词旁出现圆形播放按钮。
5. 点击该按钮，确认跳到对应歌词时间并继续播放。
6. 再次拖动，但不要点击按钮。
7. 等待约 3 秒，确认歌词自动回到当前播放句。

通过标准：自由浏览、中间行跳转、有效时间判断和 3 秒自动回弹全部正常。

### M6 三种播放模式（4 分）

依次点击左下方模式按钮，测试：

1. `List loop`：把进度拖到末尾，自动播放列表中的下一首，末尾回到开头。
2. `Repeat one`：把进度拖到末尾，重新播放当前歌曲。
3. `Shuffle`：连续触发多次结束，下一首应随机变化，并避免连续选择当前曲。
4. 关闭并重启，确认上次模式被记住。

通过标准：界面能看出当前模式，歌曲结束后的自动行为符合模式。

### M7 搜索和过滤（4 分）

1. 在 `All library` 输入完整或部分歌曲名。
2. 输入歌手、专辑或文件名片段。
3. 检查列表实时只保留匹配项，左上计数同步变化。
4. 点击搜索框清除按钮，确认立即恢复全部歌曲。
5. 切换到自建歌单后重复搜索，确认只在当前歌单范围内过滤。

通过标准：输入即过滤、清空即恢复，支持标题/歌手/专辑/文件名。

### M8 FFmpeg 异步转码（10 分）

1. 在列表中按住 Ctrl 多选 1 到 2 首歌曲。
2. 点击 `Batch transcode`。
3. 依次测试 MP3、FLAC、OGG 或 WAV 中至少两种输出格式。
4. 选择码率和采样率，并选择空输出目录。
5. 转码期间持续拖动主窗口、拖动播放进度、暂停/继续播放。
6. 检查界面没有卡死，能显示文件名、单项进度和总进度。
7. 转码结束后，将输出文件添加回曲库并播放。

通过标准：`QProcess` 异步执行，界面不卡，开始/完成有提示，输出文件存在且可播放。

### M9 QSS 界面美化（3 分）

1. 检查面板圆角、统一间距、悬停、选中状态和主色调。
2. 点击右上主题按钮，在暗色和亮色间切换。
3. 展开 `All library`，确认弹层没有黑色粗框，上下选项清晰。
4. 检查进度条和 `Volume` 圆形手柄没有裁切。
5. 关闭重启，确认上次主题被记住。

通过标准：两套 QSS 均完整可用，不是默认控件堆叠，无黑框、重叠或关键控件裁切。

## 5. 自建歌单完整流程（加分项）

`All library` 是总曲库视图，始终包含所有已扫描歌曲。歌曲加入自建歌单后仍会保留在总曲库中，这是设计行为，不代表复制媒体文件。

1. 点击 `New list`，依次创建 `List A` 和 `List B`。
2. 切换到 `All library`，Ctrl 多选两首歌。
3. 点击 `Add to...`，选择 `List A`。
4. 确认歌曲同时存在于 `All library` 和 `List A`。
5. 在 `All library` 选中另一首歌，点击 `Move to...`，选择 `List A`。
6. 确认它加入 `List A`，但仍保留在 `All library`；总曲库不可被移出。
7. 切换到 `List A`，选择一首歌，点击 `Move to...`，选择 `List B`。
8. 确认该歌曲从 `List A` 消失并出现在 `List B`。
9. 在 `List B` 选择歌曲并点击 `Remove`，确认只从 `List B` 移除，本地文件和总曲库不受影响。
10. 点击 `Delete list` 并确认，检查只删除当前自建歌单。
11. 在 `All library` 状态确认 `Remove` 和 `Delete list` 为禁用状态。
12. 重启程序，确认剩余自建歌单和内容仍然存在。

## 6. PDF 加分项测试

### B1 歌词特效和双语 Karaoke

1. 播放包含“外文原文 + 双空格 + 中文译文”的 LRC。
2. 确认原文和译文显示为上下两行的同一歌词块。
3. 两行必须按照同一个时间百分比从左向右渐变。
4. 点击 `Lyrics: Karaoke/Classic`，确认两个多态渲染器即时切换。

### B2 音频可视化/频谱（高阶）

1. 切歌后观察上排 PCM 波形。
2. 确认显示 `PCM xx%`，只按真实分析时间轴渐进填充，不把前段拉伸成整曲。
3. 分析完成后确认安静段和高能段高度明显不同。
4. 观察下排 28 段实时频谱，播放时应随音乐变化。
5. 暂停后确认频谱平滑回落；继续后恢复。
6. 拖动到歌曲另一位置，确认频谱立即反映新位置。
7. 点击上排波形确认仍可 seek。

实现证据：`QAudioDecoder` 解码整曲 PCM 包络；Qt 6.8+ 使用 `QAudioBufferOutput` 取得当前播放 PCM；2048 点 Hann FFT、对数频带、平滑和峰值保持。

### B3 MV/视频播放

1. 在同一目录准备 `Song.mp3 + Song.mp4`，也测试 `Song.mp3 + Song-MV.mp4` 命名，并点击 `Rescan`。
2. 确认列表只出现一个 `Song · MV` 条目，而不是把 MP3 和 MP4 当作两首歌；鼠标悬停时提示同时列出 Audio 与 MV 路径。
3. 双击该曲目，默认先显示旋转唱盘并播放主音频；标题旁应出现红色 `MV` 徽标按钮。
4. 播放到中途并记住时间，点击 `MV`；确认中央区域切换到 `QVideoWidget`、按钮变为 `Audio`、歌词和进度继续从原位置附近运行。
5. 测试 MV 状态下的播放/暂停、音量、普通进度条 seek 和波形 seek。
6. 点击 `Audio`，确认回到黑胶唱盘并保持当前进度；暂停/继续时唱臂状态仍正确。
7. 关闭重启，确认同一 Track 的 `mvPath` 被 JSON 持久化，仍只显示一个条目。
8. 再加入一个没有同名音频的独立 MP4/MKV，确认它仍可作为 `VIDEO` 条目直接播放，避免损失独立视频兼容性。

通过标准：配套音频和 MV 是同一 Track 的两种播放资源；默认音频、按钮切换、双向进度续播、歌词同步、持久化和独立视频回退全部正常。

### B4 封面和标签

播放带封面的 MP3，确认黑胶中心使用真实专辑封面，并显示标题、歌手、专辑。

### B5 转码增强

批量选择多首歌曲，分别选择格式、码率和采样率，确认总进度按队列累计且输出参数正确。

### B6 多主题/换肤

在运行时切换暗色/亮色，重启后确认主题保持。

### B7 记住上次播放

播放到中途后直接关闭程序。重新启动后应恢复同一首歌曲和接近的进度，但默认不自动出声。

### B8 黑胶唱盘动画

播放时唱片和中心封面旋转、唱针落盘；暂停时角度冻结、唱臂抬回；继续时从原角度恢复。

## 7. 代码设计检查（8 分）

不只运行程序，还要检查目录和源码职责：

| PDF 要求 | 检查位置 | 通过标准 |
|---|---|---|
| Track | `src/model/track.*` | 负责主音频路径、可选 `mvPath`、标题、时长、标签和 JSON |
| Playlist | `src/model/playlist.*` | 管理 Track、当前项、搜索和播放模式 |
| Library/持久化 | `src/services/libraryrepository.*` | 扫描、同名音频/MV 配对、JSON 加载和原子保存，不依赖界面 |
| LrcParser/Lyrics | `src/lyrics/lrcparser.*` | 解析编码、时间戳、偏移和当前行查询 |
| Player | `src/player/playercontroller.*` | 封装 `QMediaPlayer/QAudioOutput`，界面不直接调用播放器内部对象 |
| Transcoder | `src/services/transcoder.*` | 独立封装异步 FFmpeg 队列和进度 |
| 多态 1 | `src/model/playbackstrategy.*` | 列表循环、单曲循环、随机策略实现共同接口 |
| 多态 2 | `src/ui/lyricsrenderer.*` | Classic/Karaoke 渲染器实现共同接口 |
| MainWindow | `src/ui/mainwindow.*` | 只做对象连接和界面协调，没有塞入全部业务逻辑 |

## 8. 重置和破坏性操作检查

1. `Remove` 只从当前自建歌单移除。
2. `Delete list` 只删除歌单。
3. `Reset` 清空曲库记录、歌单、歌词偏移和应用设置。
4. 以上操作均不得删除硬盘上的 MP3/LRC/视频文件。
5. 每个重置/删除歌单操作必须出现确认或明确提示。

## 9. 提交前检查

```powershell
git status --short
git add --dry-run .
git check-ignore -v --no-index private.mp3 private.lrc ffmpeg.exe
```

必须确认：

- 包含完整源码、`CMakeLists.txt`、README、设计说明、测试计划、截图
- 包含 `test_media/Aurora Test Signal.wav/.lrc` 和许可证
- 不包含 `../data1`、`../data2` 中的私人音乐、歌词和视频
- 不包含 `build/`、`.tmp-*`、`ffmpeg.exe`、IDE 配置和压缩包
- 源码字符串、注释和标识符使用英文，中文只出现在文档、LRC 或媒体标签
- 演示截图至少覆盖播放/歌词、拖动跳转、转码、双语黑胶、暂停状态、PCM/FFT、歌单控件、无黑框下拉弹层和 Audio/MV 单曲切换

## 10. 当前已执行记录

- Qt 6.11.1 / MinGW 13.1 / Ninja：配置和编译成功，无警告。
- CTest：3/3 Passed。
- PCM/FFT：包络振幅区分、180 Hz/1800 Hz 频带定位、440 Hz 播放缓冲频谱自动测试通过。
- 曲库重置：保存空 LibraryData 后，歌曲、根目录、自建歌单和歌词偏移全部为空。
- 原生 Windows 视觉检查：`Volume` 手柄完整；两排歌单按钮无裁切；`All library` 弹层黑条已消失。
- 真实 `../data1/Bad Apple!! feat. nomico.mp3`：标签、960x960 封面、双语 LRC、黑胶和实时 FFT 验收通过。
- FFmpeg 8.1.2：CC0 WAV 转 MP3 成功，输出可播放，界面保持响应。
- 音频/MV 配对：`Aurora Test Signal.wav + Aurora Test Signal-MV.mp4` 扫描后只生成 1 个 Track；切到 MV 后 `Audio` 回切按钮可见，时间从 6 秒附近继续到 8 秒，自动测试与原生 Windows 验收通过。
