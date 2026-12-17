# EasySA 0.30 ZH4 中文界面

ZH4在ZH3字形和资源不变的基础上，新增160×8像素的局部刷新。120个32位图元内容签名保存在CCM中，重复块跳过混色、读字库和屏幕传输。所有临时完整绘制使签名失效，部分绘制不会将其他行标为有效；瀑布保持原有滚动路径。启动时跳过原tinySA频率/校准状态画面的绘制调用。

47页缓存渲染与批准预览逐像素相同。`tools/sim/test_incremental.c`比较240帧动态局部绘制和完整绘制的每个RGB565像素，覆盖文字变长变短、曲线更新、主题和消息覆盖、部分绘制及失效恢复，ASan/UBSan通过。

实机同场景菜单操作从220～225ms降至74～92ms；设置移动选项45～64ms；信号页稳定绘制163～166ms。首次整页绘制仍约0.2秒，扫频时间另计。`fontinfo`新增`io_ms`及绘制块/跳过块/像素统计，读卡计时包含等待屏幕DMA和重新打开资源的时间。完整记录在工作区`release-zh4`。

## ZH3 字库方案（ZH4继续沿用）

ZH3字库方案适用于本次实机 tinySA Ultra+ ZS406、硬件 V0.4.6。按用户确认的 47 页预览实现 480×320 原生像素界面。小字 13px、顶栏 14px、按钮 16px，采用 16 级灰度；菜单常用中文保留 20px 加粗字形。数字、英文、单位、标点一起处理，位图没有降为黑白。

## ZH3 存储与刷新

完整内置字库会超出程序区约 90KB，因此将完整位图无损打包为 SD 根目录 `EZH3.FNT`。文件 132045 字节，正文 CRC32 为 `793b7e8c`，SHA256 为 `19fd1275c2a3bf23d7ed03dc89a0f4b6ee81a7ffaa8e6ec1f201dc3fcf10e409`。

高频 ASCII 数字、英文和标点保存在内部 Flash；中文和其他字形由固定大小缓存读取。缓存不使用动态分配，分为 SRAM 的 512 字节和 CCM 的 3072 字节。CCM 不支持 DMA，FatFs 每次读取限制为 256 字节，经 FIL 自带的 SRAM 扇区缓冲复制。FATFS 和 FIL 独立于 LCD 的共享 SPI 缓冲，避免绘图覆盖文件系统状态。卡和屏幕共用 SPI，每次卡操作前等待 LCD DMA 完成，之后恢复 LCD 总线模式。

打开资源时检查格式、长度及完整正文 CRC32。缺卡、缺文件、资源不匹配时，使用内置 ASCII 字体显示恢复说明；退出测量/输出状态，仍可用 USB 控制台 `usbdisk on` 复制资源或 `reset dfu` 恢复固件。恢复文件后自动重试。USB 磁盘模式不读取字库，退出后重新打开并校验资源。不要删除或改名 SD 卡上的字库文件。

运行 `sh tools/build_zh.sh` 将生成资源和元数据、构建固件并验证尺寸、填入更新 CRC。字形源数据已生成在 `dt_fonts_full.inc`、`pixel_fonts.inc`、`zh_font.inc`。变更文案或字体后，先运行对应字形生成器再打包。射频编译单元保留原有编译选项。

资源版 47 页渲染与用户确认的预览逐像素一致，已通过 32 位地址与未定义行为检查。`tools/sim/test_font_io.c` 检查 5000 次读取/命中、缓存淘汰、边界与挂起恢复。模拟数据不能证明射频测量准确。

实机绘制时间由 `fontinfo` 的 `draw_ms` 记录；`max_ms` 包含启动和首次加载。USB 截图传输时间不能当作绘制时间。刷写记录、实机截图、程序与 16KB 配置区回读比对在工作区 `release-zh3`。原厂和之前英文/中文完整备份继续保留。

## ZH2 历史实现记录（以下不代表 ZH3 存储方案）

基于 AlpineRadioWaves/EasySA 的 v0.30 标签，面向本次连接的 tinySA Ultra+ ZS406、硬件 V0.4.6。主菜单、功能页、设置、触摸校准和常用提示为简体中文。MHz、dBm、AM/FM、接口名称和协议标识保留通用写法。底层启动、异常诊断和 DFU 引导程序仍可能显示英文。

中文字库由 Source Han Sans SC 生成，许可证见 ez/SourceHanSans-LICENSE.txt。包含 12 像素和常用 20 像素字形，采用四级灰度抗锯齿。大号测量数字保留原有抗锯齿位图。

ZH1 的压缩字库在显示一个字时需要解压同组之前的字，实机菜单重绘约 1.7 秒，不推荐使用。ZH2 改为独立字形的规范哈夫曼编码，并为常见编码增加查表，保持相同灰度数据。逐字解码已与生成器的原始位图比较。UTF-8、中英文混排、换行和渲染测试通过地址及未定义行为检查。

汉化只修改显示相关代码。Makefile 对四个界面编译单元使用链接时优化，射频编译单元保持原有选项。保留栈保护函数和防护标记。固件在 240KB 程序区内，另有 16KB 配置区。

## 编译

使用 Arm GNU Toolchain 13.2.Rel1，与所安装的英文 EasySA 发布包相同。首次需要初始化 ChibiOS 子模块。

```sh
git submodule update --init
# 把 arm-none-eabi-gcc 13.2.Rel1 的 bin 目录加入 PATH。
sh tools/build_zh.sh
```

产物为 build-easy/EasySA4.bin。脚本会核对固件头、尺寸及尾部，并补上 SD 更新 CRC32。若切换版本号，需要重新编译 main.c、fw_update.c 和 ez_ui.c，避免保留旧版本字符串。

字形已经生成并保存在 ez/zh_font.inc 中，普通编译无需安装字体。若修改文案或重生成字库，需要 Python、Pillow，以及放在工作区 tools/SourceHanSansSC-Regular.otf 的字体。生成器为 tools/localize_zh.py，翻译表为 tools/zh_strings.tsv。

字体原始文件来自 https://github.com/adobe-fonts/source-han-sans/tree/release/OTF/SimplifiedChinese 。

主机测试位于 tools/sim/test_zh.c，定义 DT_ZH_TEST 可导出解码位图，再与 zh_expected_12.bin、zh_expected_20.bin 比较。模拟器中的数值是合成数据，不能证明射频精度。
