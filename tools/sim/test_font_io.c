/* Exercise lossless resource reads, cache fragmentation and eviction. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font_io.h"
#include "font_pack_id.h"
static unsigned char expected[FONT_PACK_SIZE];
int main(void) {
  FILE *f=fopen(getenv("EZ_FONT_PACK"),"rb");assert(f);
  assert(fread(expected,1,sizeof expected,f)==sizeof expected);fclose(f);
  assert(font_io_begin());
  unsigned seed=17;
  for(int i=0;i<5000;i++) {
    seed=seed*1664525u+1013904223u;unsigned length=1+(seed%3072);
    seed=seed*1664525u+1013904223u;unsigned off=32+seed%(FONT_PACK_SIZE-32-length);
    const unsigned char *p=font_io_block(off,length);assert(p);
    assert(!memcmp(p,expected+off,length));
    assert(font_io_block(off,length)==p);
  }
  assert(!font_io_block(0,10));assert(!font_io_block(32,3073));
  assert(!font_io_block(FONT_PACK_SIZE-2,3));
  font_io_suspend(1);assert(!font_io_block(32,3072));font_io_suspend(0);
  assert(font_io_begin());assert(font_io_block(32,3072));
  unsigned stats[10];font_io_stats(stats);assert(stats[0]==1 && stats[2]>=5000);
  printf("5000 cache reads and hits exact; suspension and bounds passed\n");
}
