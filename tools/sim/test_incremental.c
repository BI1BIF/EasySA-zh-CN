/* Compare every RGB565 pixel after changing live content and erasing overlays. */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "ez_screens.h"
static uint16_t actual[DT_DH][DT_DW],expected[DT_DH][DT_DW],buf[2048];
static unsigned char memory[5000];
void dt_gfx_reference(int,int,uint16_t *,int,dt_flush_t);
static void full_flush(int y,int h,const uint16_t *b) { memcpy(expected[y],b,h*DT_DW*2); }
static void tile_flush(int x,int y,int w,int h,const uint16_t *b) {
  for(int r=0;r<h;r++)memcpy(actual[y+r]+x,b+r*w,w*2);
}
int main(void) {
  assert(dt_gfx_set_memory(memory,sizeof memory));
  float trace[450];char big[24],value[48];
  for(int step=0;step<240;step++) {
    ez_model_t m={0};m.screen=EZ_SCR_SIGNAL;m.theme=(step/40)%EZ_THEME_COUNT;
    m.title="信号检测";m.battery=83-step/10;m.big_label="峰值电平";
    snprintf(big,sizeof big,"%.1f",-110.0f+(step%31)*3.1f);m.big=big;m.big_unit="dBm";
    m.verdict=step%2?"较弱":"较强";m.verdict_good=step%2;
    m.n_rows=4;m.rows[0].label="目标频率";m.rows[0].value="433.9200 MHz";
    snprintf(value,sizeof value,"%+.1f kHz",(step%17)*1.2f-8.0f);
    m.rows[1].label="频偏";m.rows[1].value=value;
    m.rows[2].label="跨度 (按滚轮切换)";m.rows[2].value="20 MHz";
    m.trace=trace;m.n_trace=450;m.ref=-20;m.range=100;m.f_start=420000000;m.f_stop=440000000;
    m.marker=step%450;m.target=433920000;m.limit=NAN;m.span_lo=m.span_hi=-1;
    m.keys[0]="频率";m.keys[1]="菜单";m.main_key=0;m.save_keys=3;
    for(int i=0;i<450;i++)trace[i]=-90+(i*7+step*3)%23;
    if(step%19<3)m.msg="已保存 EZ_261217_151035.bmp";
    if(step%53<5) {m.info_title="USB 磁盘";m.info_big[0]="SD 卡已连接电脑";m.info2="复制文件后返回";}
    if(step%37==0)dt_gfx_invalidate(); // rotation/external LCD writer
    ez_build(&m);assert(!dt_gfx_overflow());
    dt_gfx_render_cached(0,DT_H,buf,2048,tile_flush);
    dt_gfx_reference(0,DT_H,buf,2048,full_flush);
    if(memcmp(actual,expected,sizeof actual)) {
      for(int y=0;y<DT_DH;y++)for(int x=0;x<DT_DW;x++)if(actual[y][x]!=expected[y][x]) {
        fprintf(stderr,"frame %d differs at %d,%d\n",step,x,y);return 1;
      }
    }
    dt_gfx_render_cached(0,DT_H,buf,2048,tile_flush);
    uint32_t s[3];dt_gfx_cache_stats(s);assert(!s[0] && s[1]==120);
    // A partial strip must not make an untouched part of the LCD appear valid.
    if(step%13==0) {
      dt_gfx_render_cached(101,117,buf,2048,tile_flush);
      dt_gfx_render_cached(0,DT_H,buf,2048,tile_flush);
      assert(!memcmp(actual,expected,sizeof actual));
    }
  }
  puts("240 changing frames match every RGB565 pixel; repeat, partial ranges and invalidation passed");
}
