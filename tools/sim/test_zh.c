#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "dt_gfx.h"
#include "ez_screens.h"
static unsigned char memory[7168];
static uint16_t band[480 * 16];
static int lit;
static void flush_test(int y, int h, const uint16_t *pixels) {
  (void)y;
  for (int i=0; i<480*h; i++) if (pixels[i]) lit++;
}
int main(void) {
#ifdef DT_ZH_TEST
  extern int dt_zh_dump(int size, const char *path);
  assert(dt_zh_dump(12,"zh_decoded_12.bin"));
  assert(dt_zh_dump(20,"zh_decoded_20.bin"));
#endif
  const char *s="中文MHz", *p=s;
  assert(dt_utf8_next(&p)==0x4e2d && p-s==3);
  assert(dt_utf8_next(&p)==0x6587 && p-s==6);
  assert(dt_utf8_next(&p)=='M');
  p="\x81"; assert(dt_utf8_next(&p)==0x81); // existing RF symbols
  p="µΩ−";
  assert(dt_utf8_next(&p)==0x00b5 && dt_utf8_next(&p)==0x03a9 && dt_utf8_next(&p)==0x2212 && !*p);
  assert(dt_text_width(&dt_font_micro,"0123456789")==10*dt_text_width(&dt_font_micro,"0"));
  assert(dt_text_width(&dt_font_micro,"-100.0 dBm")>dt_text_width(&dt_font_micro,"100.0"));
  assert(dt_font_body.rle!=2 && dt_font_bodyb.rle!=2 && dt_font_big.rle!=2);
  assert(dt_text_width(&dt_font_body,"中文")==26);
  assert(dt_text_width(&dt_font_big,"中文")==42);
  assert(dt_text_width(&dt_font_body,"中文 MHz")==26+dt_text_width(&dt_font_body," MHz"));
  assert(dt_gfx_set_memory(memory,sizeof memory));
  dt_gfx_begin(0);
  dt_text(100,30,&dt_font_body,0xffff,DT_CENTER,"中文 MHz");
  dt_text(100,70,&dt_font_big,0xffff,DT_RIGHT,"中文");
  dt_text(12,110,&dt_font_micro,0xffff,DT_LEFT,"0.0 +12.5% MHz dBm µW Ω −");
  dt_gfx_render(0,320,band,sizeof band/2,flush_test);
  assert(lit>100 && !dt_gfx_overflow());
  ez_model_t m={0};
  m.screen=EZ_SCR_MENU;m.title="主菜单";m.theme=0;m.sel=0;m.battery=100;
  m.items[0].label="信号检测";m.n_items=1;
  m.note="选择频率，查看信号强度和频偏。滚轮调整频率，轻触屏幕查看详情。";
  ez_build(&m);assert(!dt_gfx_overflow());
  dt_gfx_render(0,320,band,sizeof band/2,flush_test);
  ez_build_greeting(0,"欢迎使用 EasySA 中文版",1,"开始探索无线电世界",2,0);
  assert(!dt_gfx_overflow()); // incomplete input never emits a partial Chinese character
  puts("PASS UTF-8, legacy symbols, mixed-script widths, alignment, rendering and long Chinese help.");
}
