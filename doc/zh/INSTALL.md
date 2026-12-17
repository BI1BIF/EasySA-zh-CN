# 安装 EasySA 中文优化版 0.30-ZH4

本次发布只在tinySA Ultra+ **ZS406、硬件V0.4.6**上完成真机验证。请先核对设备；本包不适用于tinySA Basic / EasySA Lite。安装会替换固件，个人校准及恢复能力应由自己的完整备份保证。

## 下载与备份

从[本仓库Release](https://github.com/BI1BIF/EasySA-zh-CN/releases/latest)下载固件、`EZH3.FNT`及`SHA256SUMS.txt`，或下载整合ZIP。ZIP仅含可公开分发的程序、字体资源、说明和许可证，**不含任何人的整机备份或校准区**。

安装前把自己的256KB内部Flash完整备份到电脑，并保留现有固件版本和恢复工具。Windows使用ST DfuSe驱动/工具时，上传完整备份的命令形式为：

```powershell
& 'C:\Program Files (x86)\STMicroelectronics\Software\DfuSe v3.0.6\Bin\DfuSeCommand.exe' -c --de 0 --al 0 -u --fn 'before-full.dfu'
```

`--de 0`指第一个DFU设备；本次操作时只连接目标仪器。确认备份成功并妥善保存。Linux/其他驱动环境可以使用相应工具，但不要假设Windows ST DfuSe驱动与dfu-util兼容。

## 先准备字库

1. 将配套 **`EZH3.FNT`复制到SD卡根目录**，保留文件名，不能放在子文件夹。
2. 确认文件为132045字节，SHA256为`19fd1275c2a3bf23d7ed03dc89a0f4b6ee81a7ffaa8e6ec1f201dc3fcf10e409`。
3. 若通过原EasySA的USB磁盘模式复制，完成后先在电脑弹出磁盘，再按仪器滚轮或退出磁盘模式。

ZH4继续使用ZH3的同一字库，因此文件名仍是`EZH3.FNT`。普通构建无需原始OTF字体，已发布的二进制资源不可随意改动。

## 写入固件

进入DFU模式：已装EasySA时可从设置中的固件更新入口按提示进入，或通过USB控制台输入`reset dfu`。原固件无法通过命令进入时，可关机、按住滚轮再开机；本次设备进入DFU后屏幕为黑色。

本次真机使用的是**ST DfuSe写入并校验**：

```powershell
& 'C:\Program Files (x86)\STMicroelectronics\Software\DfuSe v3.0.6\Bin\DfuSeCommand.exe' -c --de 0 --al 0 -d --v --fn 'EasySA-0.30-ZH4-ZS406.dfu'
```

看到`Verify successful !`后退出DFU并重新上电。不同安装位置应替换工具路径。

`.dfu`仅包含从`0x08000000`开始的237664字节程序；`.bin`是相同程序的原始数据。程序边界为240KB，最后16KB为配置区。本次实机在写入后完整回读确认程序一致、配置及校准区不变；不要在其他刷写工具中额外选择全片擦除。

首次启动会校验完整字库，然后进入中文界面。设置页应显示`EasySA4_0.30_ZH4`。本次没有单独进行该版的SD固件升级实机验证；首次安装按上述已验证的DFU路径进行。上游网页刷机工具可能仍指向上游英文版本，中文程序以本仓库Release为准。

为保留当前真机验证的原文件，Release程序中的历史升级头仍为`EasySA4_0.30_ZH3`，而实际运行版本为ZH4。因此SD升级信息页可能显示ZH3；以本Release文件名、SHA256和启动后的版本显示核对。全新源码构建已将升级头统一为ZH4，程序代码与发布版一致。

## 字库丢失时恢复

如果出现`SD FONT RESOURCE NOT READY`，检查SD卡是否插好、资源名和校验值是否一致。可以通过USB控制台输入：

```text
usbdisk on
```

将正确资源放回根目录，弹出磁盘，然后输入`usbdisk off`或按滚轮退出。固件会重新校验并恢复中文。USB DFU恢复入口也仍可用。

## 恢复原版

进入DFU后，用自己的刷写前完整备份恢复。不要使用别人的整机备份覆盖个人校准。本仓库不分发测试设备的整机备份；原厂和前版备份仍由设备持有人本地保存。

## 校验下载

PowerShell：`Get-FileHash -Algorithm SHA256 -LiteralPath .\EasySA-0.30-ZH4-ZS406.bin`。Linux：`sha256sum -c SHA256SUMS.txt`。对照同一Release附带的校验清单。
