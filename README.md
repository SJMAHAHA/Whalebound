# 循鲸 · Whalebound

凌晨，驾驶舱里的罗盘转过了北方。指针停下时，金环里亮起一头鲸。

![六个镜头的画面](art/contact.jpg)

20 秒无对白三维动画 · 2560 × 1080 · 60 fps · Rec.709 · 48 kHz 立体声

## 影片与下载

| 下载 | 内容 | 文件大小 |
| --- | --- | ---: |
| [收藏版 MP4](https://github.com/SJMAHAHA/Whalebound/raw/refs/heads/main/media/Whalebound.mp4) | 2560 × 1080 · 60 fps | 113.1 MB |
| [分享版 MP4](https://github.com/SJMAHAHA/Whalebound/raw/refs/heads/main/media/Whalebound-Share.mp4) | 1920 × 810 · 60 fps | 22.8 MB |
| [海报 PNG](https://github.com/SJMAHAHA/Whalebound/raw/refs/heads/main/media/Whalebound-Poster.png) | 2400 × 3600 | 12.8 MB |
| [配乐 FLAC](https://github.com/SJMAHAHA/Whalebound/raw/refs/heads/main/media/Whalebound-Score.flac) | A Needle for the Sky · 24 bit / 48 kHz | 3.5 MB |
| [原始工程 ZIP](https://github.com/SJMAHAHA/Whalebound/raw/refs/heads/main/media/Whalebound-Source.zip) | 源码、绘景、乐器采样、MIDI 与制作说明 | 36.8 MB |

五个原文件都保存在 [media](media/) 目录，可用 [SHA-256 校验清单](media/SHA256SUMS.txt) 核对下载结果。收藏版使用 Git LFS 存储。上表可直接下载完整 MP4。通过 Git 克隆后，若收藏版只有 134 字节，请安装 [Git LFS](https://git-lfs.com/)，在仓库目录执行 `git lfs install --local` 和 `git lfs pull`。

## 制作工程

工程包内已有天空绘景、仪表纹理、片名字标、用到的乐器采样和可编辑的 MIDI。模型、动作、灯光、云层和音效由代码生成。安装好编译器和下面列出的依赖后，可以离线制作，无需 Houdini 或独立显卡。

## 从一帧开始

在克隆或解压得到的 `Whalebound` 目录打开终端。先准备 C++20 编译器、GNU Make、Bash、Python 3 和 FFmpeg。FFmpeg 需要有 `ffprobe`、`zscale` 及 `libx264`、`ffv1`、`aac`、`flac` 编码器。制作环境使用 Debian 13、GCC 14.2、FFmpeg 7.1.5、Python 3.12、NumPy 2.3.5 和 SciPy 1.17.0。

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
make proof
```

`proof.png` 是第 710 帧的 1280 × 540 试算图。第一次运行会生成约 433 MiB 的纹理与体积缓存。只想看这张图时，Python 依赖包也可以稍后再装。

| 想做的事 | 命令 | 输出 |
| --- | --- | --- |
| 听管弦乐和合成音效 | `make music` | `audio/score.wav`、`audio/master.wav`、分轨与 MIDI |
| 看剪辑和动作 | `make preview` | `preview.mp4`，768 × 324，30 fps，简化采样 |
| 出竖版海报 | `make print` | `Whalebound-Poster.png`，2400 × 3600 |
| 导出带封面的纯音乐 | `make album` | `Whalebound-Score.flac`，24 bit / 48 kHz |
| 渲染正片 | `make film` | 六段中间片和 `Whalebound.mp4` |
| 从中间片再做小体积版 | `make share` | `Whalebound-Share.mp4`，1920 × 810，60 fps |
| 校验正片 | `make check` | 逐帧时间、声音对齐报告及 `Whalebound.csv` |

完整渲染在四核 CPU 上需要数小时，建议先留出 15 GB 可用空间。中间片和音频会保留，可单独重新合成。重复运行同一目标时，脚本会覆盖同名输出。若要保留上次的版本，请先另存。

Linux 默认启用 OpenMP，渲染线程数默认为 4。例如可以用 `WHALE_THREADS=8 make preview` 改成 8。macOS 默认用系统 C++ 编译器走单线程路径。已为非 x86 平台提供标量插值代码，尚未在真实 Mac 上实测。安装支持 OpenMP 的 GNU GCC 后，例如命令名为 `g++-15` 时，可用 `make CXX=g++-15 OMP=-fopenmp CXXWARN=-Wno-narrowing proof`。切换编译器时加 `-B` 强制重新编译。编译器、架构和数学库版本可能影响微小纹理、云形和粒子分布。

## 六个镜头

帧从 0 开始，每段包含起始帧，止于下一段起始帧之前。`src/director.hpp` 里的 `cut` 管理切点，`tools/film.sh` 记录各段的采样参数。每帧计算 12 或 14 个快门内的子样本，配合体积光、景深和运动模糊。

| 时间（秒） | 帧号 | 中间片名称 | 画面 |
| --- | --- | --- | --- |
| 0–2.60 | 0–155 | `01_compass` | 铜制罗盘，指针寻到鲸的图案 |
| 2.60–6.10 | 156–365 | `02_flight` | 07 号双翼机掠过晨云，一道星光从机翼旁飞走 |
| 6.10–9.40 | 366–563 | `03_chase` | 从尾后跟拍，穿入云谷，画面没入日光 |
| 9.40–13.40 | 564–803 | `04_rise` | 鲸跃出云海，星图在背上依次亮起 |
| 13.40–16.10 | 804–965 | `05_eye` | 鲸眨眼，飞行器映进它的虹膜 |
| 16.10–20 | 966–1199 | `06_sunrise` | 镜头拉远，小鲸从云后出现 |

单帧和局部重算示例。以下命令在工程根目录运行。

```bash
make prepare
./whale eye.ppm 1920 926 927 4 2 .75 1
ffmpeg -y -i eye.ppm -frames:v 1 eye.png
```

`whale` 的参数依次为输出名、宽度、起始帧、结束帧（不含）、快门采样数、细节级别 0–3、体积缓冲分辨率系数、体积采样数、帧步长、位深。最后两项默认是 1 和 8。多帧可用 `frame%04d.ppm` 这样的输出名，或用 `-` 交给 FFmpeg。

```bash
# 重算第五镜，或选择下一行从第五镜一直算到片尾
bash tools/render.sh 05_eye 804 966 12 1 1 3
# bash tools/film.sh 5

# 六段都就绪后，可单独更新声音并重新合成
make music
bash tools/assemble.sh
make check
```

每段先写到 `cut/*.mkv.tmp`，检查帧数后改为 `.mkv`。帧图以 12 位 RGB FFV1 无损压缩。合成时按画面次序重建 60 fps 的时间戳，在五个切点插入关键帧，从 RGB 转成 Rec.709 视频电平并输出 H.264 和 AAC。`tools/inspect_master.py` 还会解码成片，用两声道的互相关检查与 `master.wav` 的时间偏移。

## 改画面

- **飞机与罗盘**　`src/postplane.hpp` 生成机身、双层机翼、张线、发动机、驾驶员和围巾。`lacquer.hpp` 控制机身涂装。`dashboard.hpp` 和 `patina.hpp` 负责机械结构、珐琅与铜。`tools/charts.py` 绘制三张仪表 SVG。
- **鲸与倒影**　`src/leviathan.hpp` 里，一条沿脊柱传播的波带动截面、胸鳍和尾叶。`light.hpp` 把星图固定在皮肤表面。`finale.hpp` 的 `reflectedPlane` 用第二架虚拟摄影机重新绘制飞机，再将结果投进眼睛。
- **云与光**　`src/bake.cpp` 预计算九个 224³ 的云体。每个体素保存密度、直射透光、天空可见度和散射。`atmosphere.hpp` 沿视线积分，用深度把云与飞机合在一起。`mesh.hpp`、`raster.hpp` 和 `film.hpp` 负责编织网格、投影、阴影和镜头成像。
- **摄影机**　前三镜的路径在 `src/director.hpp`，后三镜在 `src/finale.hpp`。`src/main.cpp` 管理快门和每帧采样。`src/poster.cpp` 为海报另设了机位与姿态。
- **平面素材**　`art/dawn.png`、`art/azure.png` 和 `art/sunrise.png` 是为本片用 OpenAI 图像生成工具创作的天空远景。近处的体积云、飞行器、鲸、仪表和粒子均由本工程的三维程序渲染。

只修改机身、鲸或摄影机代码时，重新执行 `make prepare` 即可更新程序。若改了 SVG，请同步更新对应的 PNG。下面的命令仅在重新设计仪表或字标时需要，依赖 Inkscape、Noto Serif CJK SC、Nimbus Roman、URW Bookman 和 Liberation Sans。它们会重新生成文件。

```bash
python3 tools/charts.py
inkscape art/astrolabe.svg -w 3072 -o art/astrolabe.png
inkscape art/oil.svg -w 1024 -o art/oil.png
inkscape art/tach.svg -w 1024 -o art/tach.png
python3 tools/title.py
inkscape art/wordmark.svg --export-text-to-path --export-plain-svg -o art/title.svg
inkscape art/title.svg -w 2400 -o art/title.png
make textures
```

## 听觉线索

配乐 **A Needle for the Sky** 以 B、D、F♯、E 四个音开头。钢琴与钟琴把这个短句交给长笛和弦乐。穿云前乐队让出一小段空间，鲸出现时，圆号接住竖琴的上行音阶。眼睛特写里，四个音重新回到钢琴。

`score/orbit.py` 写下 420 个演奏事件并输出 `audio/Whalebound.mid`。MIDI 保存音高、节奏、力度与分轨，音色、混响和声像由 `score/studio.py` 处理。`score/aerophone.py` 合成九缸发动机、金属棘轮、风、水滴和两只鲸的呼应。`score/master.py` 负责混音和峰值控制。纯配乐 FLAC 单独导出，不含环境音效。

## 乐器采样与来源

本片使用 [VSCO 2 Community Edition](http://vis.versilstudios.net/vsco-community.html) 的 [CC0 1.0 采样](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e)。感谢 Versilian Studios / Sam Gossner、Ivy Audio / Simon Dalzell，以及负责采样剪辑的 Elan Hickler / Soundemote。

`audio/library` 收录实际用到的 93 份采样，大部分已裁去未使用的尾段。`bank.json` 的 `src` 和 `sha` 对应上游原文件的路径和 Git 对象编号。原版许可及说明随附于 [LICENSE](audio/library/LICENSE) 和 [Readme.txt](audio/library/Readme.txt)。此许可适用于上述第三方采样。

