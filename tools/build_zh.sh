#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
# Add Arm GNU Toolchain 13.2.Rel1/bin to PATH before running this script.
arm-none-eabi-gcc --version | head -1
python3 tools/build_font_pack.py
# VERSION is a make variable; force its consumers even if git describe is unchanged.
make TARGET=F303 EASY=1 VERSION=EasySA4_0.30_ZH4 -W main.c -W fw_update.c -W ez/ez_ui.c -j8
python3 tools/finalize_zh.py build-easy/EasySA4.bin
