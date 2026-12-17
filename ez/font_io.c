/* Lossless SD font resources. Bounded static glyph cache, no heap allocation. */
#include "font_io.h"
#include "font_pack_id.h"
#include <string.h>
#ifdef TINYSA_F303
#include "ch.h"
#include "hal.h"
#include "nanovna.h"
#include "spi.h"
static FIL font_file;
/* The usual fs_volume lives in spi_buffer and is overwritten by LCD rendering. */
static FATFS font_volume;
static bool file_open;
static uint8_t large_pool[3072] __attribute__((section(".ram4.font_cache"),aligned(4)));
static uint32_t now_ms(void) { return ST2MS(chVTGetSystemTimeX()); }
static bool open_file(void) {
  if (file_open) f_close(&font_file);
  file_open=false;
  if (!SD_Inserted()) return false;
  if (f_mount(&font_volume,"",1)!=FR_OK) return false;
  FRESULT r=f_open(&font_file,"EZH3.FNT",FA_READ);
  return file_open=(r==FR_OK);
}
static void close_file(void) { if(file_open)f_close(&font_file);file_open=false; }
static bool read_file(uint32_t off, void *data, uint32_t length) {
  if(!file_open || f_lseek(&font_file,off)!=FR_OK)return false;
  while(length) {
    UINT n=length>256?256:length,got=0;
    if(f_read(&font_file,data,n,&got)!=FR_OK || got!=n)return false;
    data=(uint8_t *)data+n;length-=n;
  }
  return true;
}
static uint32_t file_size(void) { return f_size(&font_file); }
#else
#include <stdio.h>
#include <stdlib.h>
static FILE *font_file;
static uint8_t large_pool[3072];
static uint32_t now_ms(void) { return 0; }
static void close_file(void) { if(font_file)fclose(font_file);font_file=0; }
static bool open_file(void) { close_file();const char *p=getenv("EZ_FONT_PACK");font_file=fopen(p?p:"EZH3.FNT","rb");return font_file!=0; }
static bool read_file(uint32_t off,void *data,uint32_t length) { return font_file && !fseek(font_file,off,SEEK_SET) && fread(data,1,length,font_file)==length; }
static uint32_t file_size(void) { fseek(font_file,0,SEEK_END);return ftell(font_file); }
#endif
#define SMALL_BLOCKS 8
#define CACHE_BLOCKS (SMALL_BLOCKS+48)
static uint8_t small_pool[SMALL_BLOCKS*64],owners[CACHE_BLOCKS],verify_buffer[128];
typedef struct { uint32_t offset,age;uint16_t length;uint8_t block,blocks; } entry_t;
static entry_t entries[64];
static uint32_t clock_tick,hits,misses,reads,read_bytes,render_start,last_render,max_render,last_retry;
static int status;
static bool suspended;
static uint32_t frame_read_ticks,last_read_ms;
static uint32_t ticks_now(void) {
#ifdef TINYSA_F303
  return chVTGetSystemTimeX();
#else
  return 0;
#endif
}
static uint32_t crc32(uint32_t crc,const uint8_t *data,unsigned n) {
  crc=~crc;
  while(n--) { crc^=*data++;for(int i=0;i<8;i++)crc=(crc>>1)^(0xedb88320u&-(crc&1)); }
  return ~crc;
}
bool font_io_begin(void) {
  if(suspended)return status==1;
  if(status==1)return true;
#ifdef TINYSA_F303
  if(status<0 && now_ms()-last_retry<1000)return false;
  ili9341_bulk_finish();
#endif
  last_retry=now_ms();
  uint32_t h[8];
  if(!open_file() || !read_file(0,h,32)) {status=-1;goto fail;}
  if(memcmp(h,"EASYFNT3",8) || h[2]!=3 || h[3]!=FONT_PACK_SIZE || h[4]!=FONT_PACK_CRC || file_size()!=FONT_PACK_SIZE) {status=-2;goto fail;}
  uint32_t crc=0;
  for(uint32_t p=32;p<FONT_PACK_SIZE;) {
    unsigned n=FONT_PACK_SIZE-p;if(n>sizeof verify_buffer)n=sizeof verify_buffer;
    if(!read_file(p,verify_buffer,n)){status=-3;goto fail;}
    crc=crc32(crc,verify_buffer,n);p+=n;
  }
  if(crc!=FONT_PACK_CRC){status=-2;goto fail;}
  status=1;
#ifdef TINYSA_F303
  set_SPI_mode(SPI_MODE_LCD);
#endif
  return true;
fail:
  close_file();
#ifdef TINYSA_F303
  set_SPI_mode(SPI_MODE_LCD);
#endif
  return false;
}
static void evict(int slot) {
  entry_t *e=entries+slot;
  for(int i=0;i<e->blocks;i++)owners[e->block+i]=0;
  e->blocks=0;
}
static int free_range(unsigned n) {
  for(unsigned start=0;start+n<=CACHE_BLOCKS;start++) {
    if(start<SMALL_BLOCKS && start+n>SMALL_BLOCKS)continue;
    unsigned i=0;while(i<n && !owners[start+i])i++;
    if(i==n)return start;
  }
  return -1;
}
const uint8_t *font_io_block(uint32_t offset,uint16_t length) {
  if(!length || length>3072 || offset<32 || offset+length>FONT_PACK_SIZE)return 0;
  clock_tick++;
  for(int i=0;i<64;i++) {
    entry_t *e=entries+i;
    if(e->blocks && e->offset==offset && e->length==length) {
      e->age=clock_tick;hits++;
      return e->block<SMALL_BLOCKS?small_pool+e->block*64:large_pool+(e->block-SMALL_BLOCKS)*64;
    }
  }
  misses++;
  if(suspended || !font_io_begin())return 0;
  unsigned blocks=(length+63)/64;int start,slot=-1;
  while((start=free_range(blocks))<0) {
    uint32_t oldest=0;int victim=-1;
    for(int i=0;i<64;i++)if(entries[i].blocks && clock_tick-entries[i].age>=oldest){oldest=clock_tick-entries[i].age;victim=i;}
    if(victim<0)return 0;
    evict(victim);
  }
  for(int i=0;i<64;i++)if(!entries[i].blocks){slot=i;break;}
  if(slot<0){uint32_t oldest=0;for(int i=0;i<64;i++)if(clock_tick-entries[i].age>=oldest){oldest=clock_tick-entries[i].age;slot=i;}evict(slot);}
  uint8_t *target=start<SMALL_BLOCKS?small_pool+start*64:large_pool+(start-SMALL_BLOCKS)*64;
  uint32_t read_start=ticks_now();
#ifdef TINYSA_F303
  ili9341_bulk_finish();
#endif
  bool ok=read_file(offset,target,length);
  if(!ok) { status=0;close_file();if(font_io_begin())ok=read_file(offset,target,length); }
#ifdef TINYSA_F303
  set_SPI_mode(SPI_MODE_LCD);
#endif
  frame_read_ticks+=ticks_now()-read_start;
  if(!ok){status=-3;return 0;}
  entry_t *e=entries+slot;e->offset=offset;e->length=length;e->age=clock_tick;e->block=start;e->blocks=blocks;
  for(unsigned i=0;i<blocks;i++)owners[start+i]=slot+1;
  reads++;read_bytes+=length;return target;
}
const uint8_t *font_io_glyph(const dt_font_t *f,const dt_glyph_t *g) {
  if(f->bits && (!f->resident || g-f->g<f->resident))return f->bits+g->off;
  return font_io_block(f->disk+g->off,f->spans[g-f->g]);
}
void font_io_suspend(bool value) { suspended=value;close_file();if(!value){status=0;last_retry=0;} }
void font_io_frame(bool start) {
  if(start){render_start=now_ms();frame_read_ticks=0;}
  else {
    last_render=now_ms()-render_start;if(last_render>max_render)max_render=last_render;
#ifdef TINYSA_F303
    last_read_ms=ST2MS(frame_read_ticks);
#endif
  }
}
uint32_t font_io_last_read_ms(void) { return last_read_ms; }
void font_io_stats(uint32_t s[10]) {s[0]=status;s[1]=FONT_PACK_CRC;s[2]=hits;s[3]=misses;s[4]=reads;s[5]=read_bytes;s[6]=last_render;s[7]=max_render;s[8]=FONT_PACK_SIZE;s[9]=suspended;}
