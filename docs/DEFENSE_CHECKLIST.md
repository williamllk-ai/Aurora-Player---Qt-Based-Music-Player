# Aurora Player 答辩与提交检查清单

本清单逐条对应《音乐播放器 · 答辩要求》。提交前把“身份信息”两项补齐，再按顺序走一遍。

## A. 身份与命名（提交前人工填写）

- [ ] 在 `DESIGN_REPORT.md`、网页演示封面和提词中填写姓名、学号。
- [ ] 把顶层文件夹重命名为 `学号-姓名`。
- [ ] 把压缩包重命名为 `学号-姓名.zip`。
- [ ] 在下一次上课前至少 2 小时提交。

## B. 第一步：功能演示

- [ ] 程序从 VS Code 的 CMake Tools 完成 Select Kit → Configure → Build → Run。
- [ ] 现场逐项演示 9 项必做：扫描/持久化、播放控制、歌曲信息、歌词同步、歌词拖动、三模式、搜索、异步转码、QSS。
- [ ] 展示双语 Karaoke、真实 PCM/FFT、黑胶动画、Audio/MV、双主题和自建歌单等加分项。
- [ ] 演示前执行 Reset，确认没有历史曲库状态干扰。
- [ ] 私人测试媒体只保存在本机，不进入提交包。

## C. 第二步：设计思路

- [x] 设计文档解释类职责和单一职责原则。
- [x] 解释 `PlaybackStrategy` 与 `LyricsRenderer` 两处多态。
- [x] 解释 `PlayerController` 对 Qt Multimedia 的封装。
- [x] 解释组合关系、界面/数据分离和信号槽解耦。
- [x] 评价新增播放模式/歌词特效的改动范围。
- [x] 说明 AI 工具、任务拆分、有效/无效提示、错误发现与纠正。
- [x] 覆盖工程组织、CMake、关键技术、持久化、性能、异常、UI、调试和创新。

## D. 演示材料

- [x] `docs/DESIGN_REPORT.md` 图文并茂，引用 01-10 验收截图。
- [x] `presentation/index.html` 为离线网页式 PPT，无网络依赖。
- [x] `presentation/assets/turntable-demo.gif` 展示播放/暂停唱盘状态。
- [x] `presentation/PRESENTER_NOTES.md` 提供 5 分钟现场节奏。
- [ ] 在提交电脑上实际双击 HTML，并按 `F`、左右键检查一次。

## E. 构建与测试

- [x] 提交包包含 `CMakeLists.txt`、`src`、`resources`、`tests` 和 Qt Test。
- [x] 使用包外空构建目录进行 Configure/Build，不依赖旧 `build`。
- [x] CTest 目标为 `core`、`lyrics_widget`、`gui_smoke`。
- [ ] 提交前查看本轮自动构建记录，确认 3/3 Passed。
- [ ] 若现场要演示转码，另行准备 `ffmpeg.exe` 或设置 `AURORA_FFMPEG`；源代码构建和普通播放不依赖它。

## F. 提交包卫生

- [x] 不包含 `.git`、`build`、CMakeCache、IDE 配置或本地运行状态。
- [x] 不包含 `data1/data2`、私人 MP3/LRC/MP4。
- [x] 不包含本机 `ffmpeg.exe`、Portable 发布包或旧 zip。
- [x] 仅保留 `test_media` 中 CC0 测试 WAV/LRC 及许可证。
- [x] 顶层清晰分为设计文档、演示材料和可编译源代码。

## G. 3–6 分钟控制

- [ ] 完整彩排一次并计时；推荐目标 5 分钟。
- [ ] 功能演示优先，设计部分只重点讲面向对象和 AI 协作。
- [ ] 准备 MV 后端差异、FFmpeg 缺失等异常情况的如实说明。
