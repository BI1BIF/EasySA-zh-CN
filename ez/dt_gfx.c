/*
 * Dude Tested UI drawing layer, see dt_gfx.h
 * GPL v3 or later, same as NanoVNA-D.
 */
#include <string.h>
#ifdef DT_PIXEL_AUDIT
#include <assert.h>
#include <stdio.h>
#endif
#include "dt_gfx.h"
#ifdef DT_USE_SD_FONTS
#include "font_io.h"
#endif

#ifndef DT_MAX_PRIMS
#define DT_MAX_PRIMS   150
#endif
#ifndef DT_MAX_POINTS
#define DT_MAX_POINTS  1200                     // Smith chart: grid circles plus a 101-point trace
#endif
#ifndef DT_TEXT_POOL
#define DT_TEXT_POOL  2048
#endif

enum { P_RECT, P_TEXT, P_POLY, P_LINE, P_HDASH, P_VDASH, P_BITS };

typedef struct {
  uint8_t  type;
  uint8_t  a, b;               // dash on/off, line thickness
  dt_color_t c;
  int16_t  x, y, w, h;         // bounding box (rect / dash) or text origin
  union {
    struct { const dt_font_t *f; const char *s; } t;
    struct { uint16_t first, n; } p;
    struct { const uint8_t *b; uint8_t n, stride; } m;   // 1-bit image; a = scale
  } u;
} dt_prim_t;

// Display list storage lives in caller-provided memory (on the H4 it borrows the
// classic graph's point cache, so it costs no RAM of its own)
static dt_prim_t *prims;
static int16_t   *points;
static char      *text_pool;
static int        max_prims, max_points, max_text;
static int        n_prims, n_points, n_text, overflow;

int dt_gfx_set_memory(void *mem, uint32_t size) {
  dt_gfx_invalidate();
  uint8_t *m = (uint8_t *)mem;
  uint32_t pr = DT_MAX_PRIMS * sizeof(dt_prim_t), pt = DT_MAX_POINTS * sizeof(int16_t);
  if (size < pr + pt + 256) { prims = NULL; return 0; }
  prims  = (dt_prim_t *)m;                  max_prims = DT_MAX_PRIMS;
  points = (int16_t *)(m + pr);             max_points = DT_MAX_POINTS;
  text_pool = (char *)(m + pr + pt);
  max_text = size - pr - pt;
  if (max_text > DT_TEXT_POOL) max_text = DT_TEXT_POOL;
  return 1;
}
static dt_color_t bg_color;

static dt_prim_t *add(uint8_t type, dt_color_t c) {
  if (!prims || n_prims >= max_prims) { overflow = 1; return NULL; }
  dt_prim_t *p = &prims[n_prims++];
  p->type = type;
  p->c = c;
  return p;
}

void dt_gfx_begin(dt_color_t background) {
  n_prims = n_points = n_text = overflow = 0;
  bg_color = background;
}

int dt_gfx_prim_count(void) { return n_prims; }
int dt_gfx_overflow(void)   { return overflow; }
int dt_gfx_points_used(void) { return n_points; }
int dt_gfx_text_used(void)   { return n_text; }

const char *dt_strdup(const char *s) {
  int len = strlen(s) + 1;
  if (!prims || n_text + len > max_text) { overflow = 1; return ""; }
  char *d = &text_pool[n_text];
  memcpy(d, s, len);
  n_text += len;
  return d;
}

// Everything below is stored in real pixels. At one to one DT_PX() changes nothing.
#define DT_THICK(t) (((t) * DT_SCALE2 + 1) >> 1)   // line thickness: 1 -> 2 and 2 -> 3 at one and a half
#define DT_HAIR     ((DT_SCALE2 + 1) >> 1)         // thinnest line that still looks even

static void rect_px(int x, int y, int w, int h, dt_color_t c) {
  if (w <= 0 || h <= 0) return;
  dt_prim_t *p = add(P_RECT, c);
  if (!p) return;
  p->x = x; p->y = y; p->w = w; p->h = h;
}

void dt_rect(int x, int y, int w, int h, dt_color_t c) {
  if (w <= 0 || h <= 0) return;
  // Edges, not sizes, are scaled: boxes that touch on the layout grid still touch on the screen
  int x0 = DT_PX(x), y0 = DT_PX(y), dw = DT_PX(x + w) - x0, dh = DT_PX(y + h) - y0;
  if (dw < DT_HAIR) dw = DT_HAIR;
  if (dh < DT_HAIR) dh = DT_HAIR;
  rect_px(x0, y0, dw, dh, c);
}

void dt_frame(int x, int y, int w, int h, int t, dt_color_t c) {
  int x0 = DT_PX(x), y0 = DT_PX(y), x1 = DT_PX(x + w), y1 = DT_PX(y + h), d = DT_THICK(t);
  rect_px(x0, y0, x1 - x0, d, c);
  rect_px(x0, y1 - d, x1 - x0, d, c);
  rect_px(x0, y0 + d, d, y1 - y0 - 2 * d, c);
  rect_px(x1 - d, y0 + d, d, y1 - y0 - 2 * d, c);
}

void dt_hline(int x, int y, int w, int t, dt_color_t c) { dt_rect(x, y, w, t, c); }
void dt_vline(int x, int y, int h, int t, dt_color_t c) { dt_rect(x, y, t, h, c); }

void dt_hdash(int x, int y, int w, int t, int on, int off, dt_color_t c) {
  dt_prim_t *p = add(P_HDASH, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = DT_PX(x + w) - p->x; p->h = DT_THICK(t);
  p->a = DT_PX(on) ? DT_PX(on) : 1; p->b = DT_PX(off) ? DT_PX(off) : 1;
}

void dt_vdash(int x, int y, int h, int t, int on, int off, dt_color_t c) {
  dt_prim_t *p = add(P_VDASH, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = DT_THICK(t); p->h = DT_PX(y + h) - p->y;
  p->a = DT_PX(on) ? DT_PX(on) : 1; p->b = DT_PX(off) ? DT_PX(off) : 1;
}

static dt_prim_t *add_points(uint8_t type, const int16_t *xy, int n, dt_color_t c) {
  if (n < 2 || n_points + 2 * n > max_points) { overflow = 1; return NULL; }
  dt_prim_t *p = add(type, c);
  if (!p) return NULL;
  int minx = 32767, miny = 32767, maxx = -32768, maxy = -32768;
  for (int i = 0; i < n; i++) {
    int x = DT_PX(xy[2 * i]), y = DT_PX(xy[2 * i + 1]);
    points[n_points + 2 * i] = x; points[n_points + 2 * i + 1] = y;
    if (x < minx) minx = x;
    if (x > maxx) maxx = x;
    if (y < miny) miny = y;
    if (y > maxy) maxy = y;
  }
  p->u.p.first = n_points; p->u.p.n = n;
  n_points += 2 * n;
  p->x = minx; p->y = miny; p->w = maxx - minx + 1; p->h = maxy - miny + 1;
  return p;
}

void dt_poly(const int16_t *xy, int n, dt_color_t c) { add_points(P_POLY, xy, n, c); }

void dt_bits(int x, int y, const uint8_t *bits, int n, int stride, int scale, dt_color_t c) {
  if (n <= 0 || scale <= 0) return;
  dt_prim_t *p = add(P_BITS, c);
  if (!p) return;
  p->x = DT_PX(x); p->y = DT_PX(y); p->w = p->h = DT_PX(n * scale); p->a = scale;   // a stays in layout pixels
  p->u.m.b = bits; p->u.m.n = n; p->u.m.stride = stride;
}

void dt_polyline(const int16_t *xy, int n, int thick, dt_color_t c) {
  dt_prim_t *p = add_points(P_LINE, xy, n, c);
  if (!p) return;
  thick = DT_THICK(thick);
  p->a = thick;
  p->x -= thick; p->y -= thick; p->w += 2 * thick; p->h += 2 * thick;
}

static const dt_glyph_t *glyph(const dt_font_t *f, uint32_t ch) {
  if (f->codes) {
    int lo = 0, hi = f->count;
    while (lo < hi) { int mid = (lo + hi) / 2; if (f->codes[mid] < ch) lo = mid + 1; else hi = mid; }
    if (lo < f->count && f->codes[lo] == ch) return f->g + lo;
#ifdef DT_PIXEL_AUDIT
    fprintf(stderr, "missing native glyph U+%04lx font=%s\n", (unsigned long)ch, f == &dt_font_bar ? "bar" : f == &dt_font_key ? "key" : "micro");
    assert(0);
#endif
    if (ch != '?') return glyph(f, '?');
    return NULL;
  }
  if (ch < f->first || ch > f->last) ch = '?';
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}

#pragma GCC optimize ("Os")
#ifdef DT_USE_SD_FONTS
#include "zh_font_pack.inc"
static const uint8_t *zh_decode(int size,int index) {
  unsigned stride=size*size/4;
  return font_io_block((size==20?ZH_DISK_20:ZH_DISK_12)+index*stride,stride);
}
#else
#include "zh_font.inc"
#include "zh_decode.h"
#endif
#ifdef DT_ZH_TEST
#include <stdio.h>
int dt_zh_dump(int size, const char *path) {
  int count = size == 12 ? ZH_COUNT : (int)(sizeof zh_large / sizeof zh_large[0]);
  if (size == 20) {
    count = 0;
    for (int i = 0; i < ZH_COUNT; i++) if (zh_large[i] >= count) count = zh_large[i] + 1;
  }
  FILE *file = fopen(path, "wb");
  if (!file) return 0;
  for (int i = 0; i < count; i++) {
    const uint8_t *bits = zh_decode(size, i);
    if (!bits) { fclose(file); return 0; }
    fwrite(bits, 1, size * size / 4, file);
  }
  fclose(file); return 1;
}
#endif

uint32_t dt_utf8_next(const char **s) {
  const uint8_t *p = (const uint8_t *)*s;
  uint32_t ch = *p++;
  if (ch >= 0xC2 && ch <= 0xDF && p[0] && (p[0] & 0xC0) == 0x80) {
    ch = ((ch & 31) << 6) | (p[0] & 63); p++;
  } else if (ch >= 0xE0 && ch <= 0xEF && p[0] && p[1] &&
      (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80) {
    ch = ((ch & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2;
  }
  *s = (const char *)p;
  return ch;
}

static int zh_index(uint32_t ch) {
  int lo = 0, hi = ZH_COUNT;
  while (lo < hi) {
    int mid = (lo + hi) / 2;
    if (zh_code[mid] < ch) lo = mid + 1; else hi = mid;
  }
  return lo < ZH_COUNT && zh_code[lo] == ch ? lo : -1;
}
static int zh_size(const dt_font_t *f) { return f->height >= 25 ? 20 : 12; }

static int text_width_px(const dt_font_t *f, const char *s) {
  int w = 0;
  while (*s) {
    uint32_t ch = dt_utf8_next(&s);
    if (f->codes) { const dt_glyph_t *g = glyph(f, ch); if (g) w += g->adv; continue; }
    if (ch > 255) { w += zh_size(f) + 1; continue; }
    const dt_glyph_t *g = glyph(f, (uint8_t)ch);
    if (g) w += g->adv;
  }
  return w;
}

// In layout pixels, rounded up, so anything laid out beside the text clears it
int dt_text_width(const dt_font_t *f, const char *s) {
  return (text_width_px(f, s) * 2 + DT_SCALE2 - 1) / DT_SCALE2;
}

void dt_text(int x, int y, const dt_font_t *f, dt_color_t c, int align, const char *s) {
  if (!s || !*s) return;
  int w = text_width_px(f, s);
  x = DT_PX(x);
  if (align == DT_CENTER) x -= w / 2;
  else if (align == DT_RIGHT) x -= w;
  dt_prim_t *p = add(P_TEXT, c);
  if (!p) return;
  // A font's height is in layout pixels; scaled glyphs can round a pixel or two past it
  p->x = x; p->y = DT_PX(y); p->w = w; p->h = DT_SCALE2 == 2 ? f->height : DT_PX(f->height) + 2;
  p->u.t.f = f; p->u.t.s = s;
#ifdef DT_PIXEL_AUDIT
  if (f->codes) {
    assert(p->x >= 0 && p->x + p->w <= DT_DW);
    assert(p->y >= 0 && p->y + p->h <= DT_DH);
  }
#endif
}

//------------------------------------------------------------------------------
// Rendering
//------------------------------------------------------------------------------
static uint16_t *band;          // current band buffer
static int band_y, band_h;
static int band_x, band_w = DT_DW;
#define TILE_W 160
#define TILE_H 8
#define TILE_COLS ((DT_DW+TILE_W-1)/TILE_W)
#define TILE_ROWS ((DT_DH+TILE_H-1)/TILE_H)
#ifdef TINYSA_F303
static uint32_t tile_hash[TILE_ROWS*TILE_COLS] __attribute__((section(".ram4.gfx_tiles"),aligned(4)));
#else
static uint32_t tile_hash[TILE_ROWS*TILE_COLS];
#endif
static uint32_t rendered_tiles, skipped_tiles, rendered_pixels;
void dt_gfx_invalidate(void) { memset(tile_hash,0,sizeof tile_hash); }
void dt_gfx_cache_stats(uint32_t s[3]) { s[0]=rendered_tiles;s[1]=skipped_tiles;s[2]=rendered_pixels; }

#define SWAP16(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))

static inline void put(int x, int y, dt_color_t c) {
  x -= band_x;
  if ((unsigned)x >= (unsigned)band_w) return;
  y -= band_y;
  if ((unsigned)y >= (unsigned)band_h) return;
  band[y * band_w + x] = SWAP16(c);
}

static void fill(int x, int y, int w, int h, dt_color_t c) {
  int x1 = x + w, y1 = y + h;
  if (x < band_x) x = band_x;
  if (x1 > band_x+band_w) x1 = band_x+band_w;
  if (y < band_y) y = band_y;
  if (y1 > band_y + band_h) y1 = band_y + band_h;
  uint16_t v = SWAP16(c);
  for (; y < y1; y++) {
    uint16_t *row = &band[(y - band_y) * band_w];
    for (int i = x; i < x1; i++) row[i-band_x] = v;
  }
}

// Blend color c over the band pixel with alpha a (0..15)
static inline void blend(int x, int y, dt_color_t c, int a) {
  x -= band_x;
  if (a <= 0 || (unsigned)x >= (unsigned)band_w) return;
  y -= band_y;
  if ((unsigned)y >= (unsigned)band_h) return;
  uint16_t *d = &band[y * band_w + x];
  if (a >= 15) { *d = SWAP16(c); return; }
  uint16_t b = SWAP16(*d);
  int br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
  int fr = c >> 11, fg = (c >> 5) & 63, fb = c & 31;
  int r = (fr * a + br * (15 - a) + 7) / 15;
  int g = (fg * a + bg * (15 - a) + 7) / 15;
  int bl = (fb * a + bb * (15 - a) + 7) / 15;
  *d = SWAP16((uint16_t)((r << 11) | (g << 5) | bl));
}

static void draw_glyph(int gx, int gy, const dt_font_t *f, const dt_glyph_t *g, dt_color_t c) {
  int w = g->w, h = g->h;
  if (w == 0 || h == 0) return;
  if(gx+w<=band_x || gx>=band_x+band_w)return;
  int r0 = band_y - gy, r1 = band_y + band_h - gy;    // rows inside this band
  if (r0 < 0) r0 = 0;
  if (r1 > h) r1 = h;
  if (r0 >= r1) return;
  const uint8_t *d;
#ifdef DT_USE_SD_FONTS
  d=font_io_glyph(f,g);if(!d)return;
#else
  d=f->bits+g->off;
#endif
  if (f->rle == 2) {
    for (int r = r0; r < r1; r++)
      for (int col = 0; col < w; col++) {
        int i = r * w + col;
        if (d[i >> 3] & (0x80 >> (i & 7))) put(gx + col, gy + r, c);
      }
    return;
  }
  if (!f->rle) {
    for (int r = r0; r < r1; r++)
      for (int col = 0; col < w; col++) {
        int i = r * w + col;
        int a = (i & 1) ? (d[i >> 1] & 15) : (d[i >> 1] >> 4);
        if (a) blend(gx + col, gy + r, c, a);
      }
    return;
  }
  // Run-length: byte = value << 4 | (run - 1); decode from the start, skip rows above the band
  int pos = 0, end = r1 * w, start = r0 * w;
  while (pos < end) {
    uint8_t v = *d++;
    int a = v >> 4, n = (v & 15) + 1;
    if (a && pos + n > start) {
      for (int k = 0; k < n; k++) {
        int i = pos + k;
        if (i < start || i >= end) continue;
        blend(gx + i % w, gy + i / w, c, a);
      }
    }
    pos += n;
  }
}

static void draw_text(const dt_prim_t *p) {
  int x = p->x;
  const char *s = p->u.t.s;
  while (*s) {
    uint32_t ch = dt_utf8_next(&s);
    if (p->u.t.f->codes) {
      const dt_glyph_t *g = glyph(p->u.t.f, ch);
      if (g) { draw_glyph(x + g->xo, p->y + g->yo, p->u.t.f, g, p->c); x += g->adv; }
      continue;
    }
    if (ch > 255) {
      int size = zh_size(p->u.t.f), index = zh_index(ch);
#ifdef DT_PIXEL_AUDIT
      if (index < 0) { fprintf(stderr,"missing CJK glyph U+%04lx\n",(unsigned long)ch); assert(0); }
#endif
      int gy = p->y + (p->u.t.f->height - size) / 2;
      if (index >= 0 && x+size>band_x && x<band_x+band_w && gy+size>band_y && gy<band_y+band_h) {
        int large = zh_large[index];
        int source_size = size == 20 && large >= 0 ? 20 : 12;
        const uint8_t *bits = zh_decode(source_size, source_size == 20 ? large : index);
        if (!bits) { x += size + 1; continue; }
        for (int r = 0; r < size; r++) {
          if (gy + r < band_y || gy + r >= band_y + band_h) continue;
          for (int col = 0; col < size; col++) {
            int i = (r * source_size / size) * source_size + col * source_size / size;
            int alpha = (bits[i >> 2] >> (6 - 2 * (i & 3))) & 3;
            if (alpha) blend(x + col, gy + r, p->c, alpha * 5);
          }
        }
      }
      x += size + 1;
      continue;
    }
    const dt_glyph_t *g = glyph(p->u.t.f, (uint8_t)ch);
    if (!g) continue;
    draw_glyph(x + g->xo, p->y + g->yo, p->u.t.f, g, p->c);
    x += g->adv;
  }
}

// Even-odd scanline fill, sampling each row at its center
static void draw_poly(const dt_prim_t *p) {
  const int16_t *xy = &points[p->u.p.first];
  int n = p->u.p.n;
  int ya = p->y > band_y ? p->y : band_y;
  int yb = p->y + p->h < band_y + band_h ? p->y + p->h : band_y + band_h;
  for (int y = ya; y < yb; y++) {
    float sy = y + 0.5f, xs[16];
    int k = 0;
    for (int i = 0; i < n && k < 16; i++) {
      float x0 = xy[2 * i], y0 = xy[2 * i + 1];
      float x1 = xy[2 * ((i + 1) % n)], y1 = xy[2 * ((i + 1) % n) + 1];
      if ((y0 <= sy && y1 > sy) || (y1 <= sy && y0 > sy))
        xs[k++] = x0 + (sy - y0) * (x1 - x0) / (y1 - y0);
    }
    for (int i = 1; i < k; i++)                         // sort (k is tiny)
      for (int j = i; j > 0 && xs[j] < xs[j - 1]; j--) { float t = xs[j]; xs[j] = xs[j - 1]; xs[j - 1] = t; }
    for (int i = 0; i + 1 < k; i += 2) {
      int xa = (int)(xs[i] + 0.5f), xb = (int)(xs[i + 1] + 0.5f);
      fill(xa, y, xb - xa, 1, p->c);
    }
  }
}

// Thick line: step along the major axis, square brush
static void draw_line(const dt_prim_t *p) {
  const int16_t *xy = &points[p->u.p.first];
  int t = p->a, h0 = t / 2;
  for (int i = 0; i + 1 < p->u.p.n; i++) {
    int x0 = xy[2 * i], y0 = xy[2 * i + 1], x1 = xy[2 * i + 2], y1 = xy[2 * i + 3];
    int ymin = (y0 < y1 ? y0 : y1) - t, ymax = (y0 > y1 ? y0 : y1) + t;
    if (ymax < band_y || ymin >= band_y + band_h) continue;
    int dx = x1 - x0, dy = y1 - y0;
    int steps = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    if (steps == 0) steps = 1;
    for (int s = 0; s <= steps; s++) {
      int x = x0 + (dx * s + (dx >= 0 ? steps / 2 : -steps / 2)) / steps;
      int y = y0 + (dy * s + (dy >= 0 ? steps / 2 : -steps / 2)) / steps;
      fill(x - h0, y - h0, t, t, p->c);
    }
  }
}

static void draw_dash(const dt_prim_t *p) {
  int period = p->a + p->b;
  if (p->type == P_HDASH) {
    for (int x = 0; x < p->w; x++)
      if (x % period < p->a) fill(p->x + x, p->y, 1, p->h, p->c);
  } else {
    int ya = p->y > band_y ? p->y : band_y;
    int yb = p->y + p->h < band_y + band_h ? p->y + p->h : band_y + band_h;
    for (int y = ya; y < yb; y++)
      if ((y - p->y) % period < p->a) fill(p->x, y, p->w, 1, p->c);
  }
}

// 1-bit image: runs of set modules in the rows that cross this band
static void draw_bits(const dt_prim_t *p) {
  int s = p->a, n = p->u.m.n;
  for (int r = 0; r < n; r++) {
    int y = p->y + DT_PX(r * s), sy = DT_PX((r + 1) * s) - DT_PX(r * s);
    if (y >= band_y + band_h || y + sy <= band_y) continue;
    const uint8_t *row = p->u.m.b + r * p->u.m.stride;
    for (int c = 0; c < n;) {
      if (!(row[c >> 3] & (0x80 >> (c & 7)))) { c++; continue; }
      int e = c;
      while (e < n && (row[e >> 3] & (0x80 >> (e & 7)))) e++;
      fill(p->x + DT_PX(c * s), y, DT_PX(e * s) - DT_PX(c * s), sy, p->c);
      c = e;
    }
  }
}

void dt_gfx_render(int y0, int y1, uint16_t *buf, int buf_pixels, dt_flush_t flush) {
  dt_gfx_invalidate();
  rendered_tiles=skipped_tiles=rendered_pixels=0;
  band_x=0;band_w=DT_DW;
#ifdef DT_USE_SD_FONTS
  font_io_frame(true);
  if(!font_io_begin()) {
    dt_gfx_begin(DT_RGB(0,0,0));
    dt_text(16,70,&dt_font_fallback,DT_RGB(255,160,0),DT_LEFT,"SD FONT RESOURCE NOT READY");
    dt_text(16,110,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"Insert the SD card containing EZH3.FNT.");
    dt_text(16,140,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"USB console: usbdisk on / usbdisk off");
    dt_text(16,170,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"The expected file is checked with CRC32.");
    dt_text(16,210,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"USB DFU recovery remains available.");
  }
#endif
  int bh = buf_pixels / DT_DW;
  if (bh < 1 || !prims) return;
  if (y0 < 0) y0 = 0;
  if (y1 > DT_H) y1 = DT_H;
  y0 = DT_PX(y0); y1 = DT_PX(y1);
  band = buf;
  for (band_y = y0; band_y < y1; band_y += bh) {
    band_h = (band_y + bh <= y1) ? bh : y1 - band_y;
    fill(0, band_y, DT_DW, band_h, bg_color);
    for (int i = 0; i < n_prims; i++) {
      const dt_prim_t *p = &prims[i];
      if (p->y >= band_y + band_h || p->y + p->h <= band_y) continue;   // not in this band
      switch (p->type) {
        case P_RECT:  fill(p->x, p->y, p->w, p->h, p->c); break;
        case P_TEXT:  draw_text(p); break;
        case P_POLY:  draw_poly(p); break;
        case P_LINE:  draw_line(p); break;
        case P_HDASH:
        case P_VDASH: draw_dash(p); break;
        case P_BITS:  draw_bits(p); break;
      }
    }
    flush(band_y, band_h, buf);
  }
#ifdef DT_USE_SD_FONTS
  font_io_frame(false);
#endif
}

static uint32_t mix(uint32_t h,uint32_t v) { return (h^v)*16777619u; }
static uint32_t hash_bytes(uint32_t h,const void *data,unsigned length) {
  const uint8_t *p=data;while(length--)h=mix(h,*p++);return h;
}
static bool intersects(const dt_prim_t *p,int x,int y,int w,int h) {
  // Two pixels of conservative padding include possible font overhangs.
  return p->x-2<x+w && p->x+p->w+2>x && p->y-2<y+h && p->y+p->h+2>y;
}
static uint32_t hash_tile(int x,int y,int w,int h) {
  uint32_t v=mix(2166136261u,bg_color);
  for(int i=0;i<n_prims;i++) {
    const dt_prim_t *p=prims+i;if(!intersects(p,x,y,w,h))continue;
    v=mix(v,p->type);v=mix(v,p->c);
    v=mix(v,(uint16_t)p->x|((uint32_t)(uint16_t)p->y<<16));
    v=mix(v,(uint16_t)p->w|((uint32_t)(uint16_t)p->h<<16));
    switch(p->type) {
    case P_TEXT:
      v=hash_bytes(v,&p->u.t.f,sizeof p->u.t.f);
      v=hash_bytes(v,p->u.t.s,strlen(p->u.t.s)+1);break;
    case P_POLY:case P_LINE:
      if(p->type==P_LINE)v=mix(v,p->a);
      v=mix(v,p->u.p.n);
      v=hash_bytes(v,points+p->u.p.first,p->u.p.n*2*sizeof *points);break;
    case P_HDASH:case P_VDASH:v=mix(v,p->a);v=mix(v,p->b);break;
    case P_BITS:
      v=mix(v,p->a);v=mix(v,p->u.m.n);v=mix(v,p->u.m.stride);
      v=hash_bytes(v,p->u.m.b,p->u.m.n*p->u.m.stride);break;
    default:break;
    }
  }
  return v?v:1;
}
void dt_gfx_render_cached(int y0,int y1,uint16_t *buf,int buf_pixels,dt_flush_rect_t flush) {
  rendered_tiles=skipped_tiles=rendered_pixels=0;
  if(!prims || buf_pixels<TILE_W*TILE_H)return;
#ifdef DT_USE_SD_FONTS
  font_io_frame(true);
  if(!font_io_begin()) {
    // Reuse the embedded recovery page, with the full-width flush adapter below.
    dt_gfx_begin(DT_RGB(0,0,0));
    dt_text(16,70,&dt_font_fallback,DT_RGB(255,160,0),DT_LEFT,"SD FONT RESOURCE NOT READY");
    dt_text(16,110,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"Insert the SD card containing EZH3.FNT.");
    dt_text(16,140,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"USB console: usbdisk on / usbdisk off");
    dt_text(16,170,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"The expected file is checked with CRC32.");
    dt_text(16,210,&dt_font_fallback,DT_RGB(255,255,255),DT_LEFT,"USB DFU recovery remains available.");
    dt_gfx_invalidate();
  }
#endif
  if(y0<0)y0=0;
  if(y1>DT_H)y1=DT_H;
  y0=DT_PX(y0);y1=DT_PX(y1);band=buf;
  for(int ty=y0/TILE_H;ty*TILE_H<y1;ty++) {
    int top=ty*TILE_H,bottom=top+TILE_H;
    if(bottom>DT_DH)bottom=DT_DH;
    bool complete=top>=y0 && bottom<=y1;
    band_y=top<y0?y0:top;band_h=(bottom>y1?y1:bottom)-band_y;
    for(int tx=0;tx<TILE_COLS;tx++) {
      band_x=tx*TILE_W;band_w=DT_DW-band_x;if(band_w>TILE_W)band_w=TILE_W;
      unsigned slot=ty*TILE_COLS+tx;
      uint32_t signature=hash_tile(band_x,band_y,band_w,band_h);
      if(complete && tile_hash[slot]==signature){skipped_tiles++;continue;}
      fill(band_x,band_y,band_w,band_h,bg_color);
      for(int i=0;i<n_prims;i++) {
        const dt_prim_t *p=prims+i;
        if(!intersects(p,band_x,band_y,band_w,band_h))continue;
        switch(p->type) {
        case P_RECT:fill(p->x,p->y,p->w,p->h,p->c);break;
        case P_TEXT:draw_text(p);break;
        case P_POLY:draw_poly(p);break;
        case P_LINE:draw_line(p);break;
        case P_HDASH:case P_VDASH:draw_dash(p);break;
        case P_BITS:draw_bits(p);break;
        }
      }
      flush(band_x,band_y,band_w,band_h,buf);
      tile_hash[slot]=complete?signature:0;
      rendered_tiles++;rendered_pixels+=band_w*band_h;
    }
  }
#ifdef DT_USE_SD_FONTS
  font_io_frame(false);
#endif
}
#ifdef DT_CACHE_VERIFY
// Test-only reference drawing must not destroy the incremental LCD history.
void dt_gfx_reference(int y0,int y1,uint16_t *buf,int pixels,dt_flush_t flush) {
  uint32_t saved[sizeof tile_hash/sizeof *tile_hash];
  memcpy(saved,tile_hash,sizeof saved);
  dt_gfx_render(y0,y1,buf,pixels,flush);
  memcpy(tile_hash,saved,sizeof saved);
}
#endif
