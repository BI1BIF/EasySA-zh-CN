# EasySA 中文优化版

基于 [AlpineRadioWaves/EasySA](https://github.com/AlpineRadioWaves/EasySA) **v0.30** 的简体中文派生版本，由 BI1BIF 整理维护。当前发布 **0.30-ZH4**：补齐中文界面、原生像素抗锯齿字体，并优化局部刷新。保留上游提交历史、作者署名及许可证。

**[下载最新中文固件和配套字库](https://github.com/BI1BIF/EasySA-zh-CN/releases/latest)** · [安装说明](doc/zh/INSTALL.md) · [改动记录](CHANGELOG.zh-CN.md) · [47页界面预览](doc/zh/previews/README.md) · [原版英文说明](README.upstream.md)

## 适用设备

当前固件仅在 **tinySA Ultra+ ZS406、硬件 V0.4.6、480×320 屏幕**上完成本次真机验证。其他 Ultra 型号尚未验证；此发布包不适用于 tinySA Basic / EasySA Lite。

EasySA 替换 tinySA 的界面与操作流程，继续沿用 tinySA 的射频驱动、扫频和校准算法。它仍是逐点扫频的频谱仪。本项目没有将设备改成宽带 SDR，也没有修改射频算法、提高 CPU 或 SPI 时钟。

## 中文与刷新改进

- 主菜单、信号检测、频段扫描、发射检测、信号发生器、滤波器测试、设置、键盘及常用提示使用简体中文；通用单位和协议标识保留原写法。
- 顶栏原生14px、按钮16px、最小字13px，采用16级灰度覆盖；菜单采用20px加粗中文字形。数字、英文、单位和标点一并优化，保留抗锯齿。
- 高频 ASCII 字形保存在内部 Flash；其他字形通过固定缓存读取 SD 字库，不分配动态堆内存。
- ZH4按160×8像素块进行局部刷新，未变化区域跳过绘制和屏幕传输。覆盖消息消失、旋转等情况下使缓存失效，避免残影。
- EasySA构建跳过原tinySA启动频率/校准状态画面的绘制调用。

| 主菜单实机 | 信号检测实机 | 设置实机 |
|---|---|---|
| ![主菜单](doc/zh/bench/main-menu.png) | ![信号检测](doc/zh/bench/signal-check.png) | ![设置](doc/zh/bench/settings.png) |

以上三张为真机截图。[47页预览](doc/zh/previews/README.md)由同一套固件绘图代码生成，曲线及测量数值为模拟数据。

## 本次实测

同一台ZS406、同一橙色主题、相同四条菜单切换指令：

| 场景 | 实测绘制时间 |
|---|---:|
| ZH3菜单切换基线 | 220～225ms |
| ZH4菜单切换 | 74～92ms，平均约快2.8倍 |
| ZH4设置选项移动 | 45～64ms |
| ZH4信号检测稳定绘图样本 | 163～166ms |
| 首次进入页面 | 约217～244ms |

**绘图时间不是完整测量周期。** 扫频耗时需要另计。保存文件后重新校验字库曾有一次626ms绘制；瀑布模式继续沿用原有屏幕滚动路径。以上是本次设备和操作下的测量，不是所有设置下的速度承诺。[原始计时记录与验证结果](doc/zh/bench/README.md)

## 必须保留配套字库

内部程序区只有240KB。完整字库超出容量，因此本版需要SD卡根目录的 **`EZH3.FNT`**；ZH4继续沿用ZH3的同一资源文件。首次安装应先把字库复制到SD卡。换卡时一并复制，不要改名。

字库132045字节，正文CRC32为`793b7e8c`。固件会检查长度、格式和完整正文CRC32。缺失或不匹配时显示内置英文恢复提示，USB磁盘与DFU恢复入口继续可用。安装和恢复步骤见[安装说明](doc/zh/INSTALL.md)。

## 版本与校验

| 文件 | 字节数 | SHA256 |
|---|---:|---|
| `EasySA-0.30-ZH4-ZS406.bin` | 237664 | `50217323a0cba38aab28fce649bf2423861e00a732d364e83134819a668291cf` |
| `EZH3.FNT` | 132045 | `19fd1275c2a3bf23d7ed03dc89a0f4b6ee81a7ffaa8e6ec1f201dc3fcf10e409` |

已通过DFU写入并完整回读：程序逐字节一致，16KB配置及校准区与本次刷写前一致。发布包不包含个人整机备份或校准数据。

**历史升级头标签：**为保留当前已验证的实机文件，首个Release的升级头仍写作`EasySA4_0.30_ZH3`，实际运行与控制台版本是`EasySA4_0.30_ZH4`。SD升级信息页可能显示ZH3。全新构建会把升级头统一为ZH4；相同构建时间下，已确认差异仅为一个标签字符和对应4字节CRC，程序代码及其他数据相同。[独立构建对照](doc/zh/bench/source-build.json)

验证包括47页逐像素比对、240帧动态增量/完整绘制对照、5000次字库缓存读取与淘汰、32位ASan/UBSan、实机菜单/信号页/设置/SD保存及消息消失。未做射频精度重校准、所有射频功能验收或长时间稳定性测试。

## 构建与测试

使用 Arm GNU Toolchain **13.2.Rel1**，普通构建使用已提交的字形数据，不需要原始OTF字体：

```sh
git clone --recurse-submodules https://github.com/BI1BIF/EasySA-zh-CN.git
cd EasySA-zh-CN
# 将 Arm GNU Toolchain 13.2.Rel1/bin 加入 PATH
sh tools/build_zh.sh
```

产物为`build-easy/EasySA4.bin`和`build-zh/EZH3.FNT`。脚本核对240KB边界、固件头尾并补齐SD更新CRC32。重编译时间戳和上述历史升级头标签会使散列与已发布文件不同；已发布文件以Release的`SHA256SUMS.txt`为准。构建脚本强制重编译版本字符串相关单元，避免切换VERSION时沿用旧目标文件。

Debian/Ubuntu主机测试：

```sh
sudo apt-get install gcc-multilib python3-pil
sh tools/test_zh.sh
```

需要重新生成字形时，将Adobe Source Han Sans SC的`SourceHanSansSC-Medium.otf`、`SourceHanSansSC-Bold.otf`放入`tools/fonts/`，或设置`EZ_FONT_DIR`。生成器和具体实现见[技术说明](doc/EasySA-ZH.md)。

## 来源与许可证

- 原EasySA由 **OE4JHW / AlpineRadioWaves** 开发；本项目基线为v0.30，提交`8ff1681b357d29d613d6cdf10a790bd24cde66c6`。
- 测量底层来自 **Erik Kaashoek** 的 [tinySA firmware](https://github.com/erikkaashoek/tinySA)；上游声明的基线为V1.4345。
- 绘图层源于 **HamRadioDude** 的 [NanoVNA-DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick)。
- 固件继续遵循 [GPL-3.0](LICENSE)；Source Han Sans SC字体衍生位图遵循 [SIL OFL 1.1](ez/SourceHanSans-LICENSE.txt)，原Latin字体许可见 [FONTS-LICENSE.md](ez/FONTS-LICENSE.md)。

本项目是独立维护的中文派生版本。原版说明、作者信息和历史提交均保留。
