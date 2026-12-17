#!/bin/sh
# Native 32-bit rendering tests. Debian/Ubuntu: gcc-multilib python3-pil.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-zh-tests/preview/raw
python3 tools/build_font_pack.py
export EZ_FONT_PACK="$PWD/build-zh/EZH3.FNT"
export EZ_PREVIEW_DIR="$PWD/build-zh-tests/preview/raw"
cc=${CC:-gcc}
flags='-m32 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer'
defs='-DDT_USE_SD_FONTS -DDT_PIXEL_AUDIT -DDT_LANDSCAPE -DDT_MAX_PRIMS=135 -DDT_MAX_POINTS=560'
src='ez/ez_screens.c ez/dt_gfx.c ez/dt_fonts.c ez/font_io.c'
$cc $flags -Iez -o build-zh-tests/test_font_io tools/sim/test_font_io.c ez/font_io.c
build-zh-tests/test_font_io
$cc $flags $defs -Iez -o build-zh-tests/test_zh tools/sim/test_zh.c $src -lm
build-zh-tests/test_zh
$cc $flags $defs -DDT_CACHE_VERIFY -Iez -o build-zh-tests/test_incremental tools/sim/test_incremental.c $src -lm
build-zh-tests/test_incremental
$cc $flags $defs -DDT_CACHE_AUDIT -Iez -o build-zh-tests/manual tools/sim/ez_manual.c $src -lm
build-zh-tests/manual
python3 - <<'PY'
from pathlib import Path
from PIL import Image
import hashlib
expected=Path('doc/zh/previews/png')
actual=Path('build-zh-tests/preview/raw')
assert {p.stem for p in expected.glob('*.png')} == {p.stem for p in actual.glob('*.ppm')}
assert len(list(expected.glob('*.png')))==47
for p in actual.glob('*.ppm'):
    assert Image.open(p).convert('RGB').tobytes()==Image.open(expected/(p.stem+'.png')).convert('RGB').tobytes(),p.name
assert hashlib.sha256(Path('build-zh/EZH3.FNT').read_bytes()).hexdigest()=='19fd1275c2a3bf23d7ed03dc89a0f4b6ee81a7ffaa8e6ec1f201dc3fcf10e409'
print('47 approved previews match every pixel; font resource SHA256 is unchanged.')
PY
