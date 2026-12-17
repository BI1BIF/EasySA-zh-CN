# 47页中文界面预览

这些480×320 PNG由固件相同的`ez_screens.c`及`dt_gfx.c`生成。页面曲线、信号强度和测量结论均为模拟数据；“自检通过”等画面只展示布局，不代表对应射频项目已实机验收。真机截图和实测说明另见[验证记录](../bench/README.md)。

Release同时提供可离线筛选、按1×/2×/4×像素查看的HTML图集。GitHub页面可以直接点击下表PNG。

| 页面 | 预览 |
|---|---|
| 主菜单：开机问候 | [打开](png/00-greeting.png) |
| 主菜单：主菜单 | [打开](png/01-main-menu.png) |
| 主菜单：主菜单—发射检测说明 | [打开](png/01b-main-menu-transmitter.png) |
| 主菜单：旋转屏幕确认 | [打开](png/01c-turn-display.png) |
| 信号检测：信号检测 | [打开](png/02-signal-check.png) |
| 信号检测：弱信号 | [打开](png/02b-signal-weak.png) |
| 信号检测：无信号 | [打开](png/02c-signal-none.png) |
| 输入：频率输入键盘 | [打开](png/03-keypad.png) |
| 频段扫描：频段扫描 | [打开](png/04-band-scan.png) |
| 频段扫描：功率单位说明 | [打开](png/04b-band-scan-power-info.png) |
| 频段扫描：瀑布图 | [打开](png/04c-waterfall.png) |
| 频段扫描：频段类别 | [打开](png/05-band-groups.png) |
| 频段扫描：频段列表 | [打开](png/06-band-list.png) |
| 频段扫描：IARU 第二区频段 | [打开](png/06b-band-list-region2.png) |
| 频段扫描：第二区广播与设备 | [打开](png/06c-devices-region2.png) |
| 频段扫描：第一区广播与设备 | [打开](png/06d-devices-region1.png) |
| 频段扫描：移动通信频段 | [打开](png/06e-cellular.png) |
| 频段扫描：自定义频率范围 | [打开](png/06f-custom-range.png) |
| 发射检测：发射检测 | [打开](png/07-transmitter-check.png) |
| 发射检测：发射停止后的保持状态 | [打开](png/07b-transmitter-check-held.png) |
| 发射检测：谐波详情 | [打开](png/07c-harmonics.png) |
| 发射检测：衰减测试进行中 | [打开](png/07d-att-test-running.png) |
| 发射检测：衰减测试通过 | [打开](png/07e-att-test-ok.png) |
| 发射检测：仪器自身谐波提示 | [打开](png/07f-att-test-fail.png) |
| 发射检测：输入过强提示 | [打开](png/08-transmitter-check-too-strong.png) |
| 信号发生器：信号发生器—输出开启 | [打开](png/09-signal-generator.png) |
| 信号发生器：信号发生器—输出关闭 | [打开](png/09b-signal-generator-off.png) |
| 滤波器测试：参考信号测量 | [打开](png/10-filter-reference.png) |
| 滤波器测试：带通滤波器 | [打开](png/11-filter-test.png) |
| 滤波器测试：低通滤波器 | [打开](png/11b-filter-lowpass.png) |
| 滤波器测试：高通滤波器 | [打开](png/11c-filter-highpass.png) |
| 滤波器测试：平坦响应 | [打开](png/11d-filter-flat.png) |
| 设置：设置—全部11项 | [打开](png/12-settings.png) |
| 输入：日期输入 | [打开](png/12b-date.png) |
| 设置：SD 卡连接电脑 | [打开](png/12c-usb-disk.png) |
| 设置：固件文件列表 | [打开](png/12d-firmware-files.png) |
| 设置：安装固件确认 | [打开](png/12e-firmware-ask.png) |
| 输入：时间输入 | [打开](png/12f-time.png) |
| 设置：触摸校准—左上角 | [打开](png/12g-touch-calibration.png) |
| 设置：触摸校准—中央 | [打开](png/12h-touch-calibration-center.png) |
| 设置：固件更新进度 | [打开](png/12i-firmware-progress.png) |
| 自检与连接：自检接线说明 | [打开](png/13-self-test-start.png) |
| 自检与连接：自检进行中 | [打开](png/14-self-test-running.png) |
| 自检与连接：自检—检查连接线 | [打开](png/15-self-test-no-cable.png) |
| 自检与连接：自检全部通过 | [打开](png/16-self-test-done.png) |
| 自检与连接：电脑远程控制提示 | [打开](png/16b-remote.png) |
| 字体检视：最小号数字、英文、单位和标点 | [打开](png/17-small-type-specimen.png) |

## 复现

运行`sh tools/test_zh.sh`生成`build-zh-tests/preview/raw/*.ppm`，并与本目录的47张批准PNG逐像素比较。安装Pillow及Source Han Sans SC Medium字体后，可运行`python3 tools/make_preview_gallery.py`生成离线图集；通过`EZ_FONT_DIR`指定字体目录，普通测试和固件构建不需要OTF文件。
