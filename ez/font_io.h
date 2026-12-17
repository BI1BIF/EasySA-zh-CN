#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "dt_fonts.h"
bool font_io_begin(void);
const uint8_t *font_io_block(uint32_t offset, uint16_t length);
const uint8_t *font_io_glyph(const dt_font_t *font, const dt_glyph_t *glyph);
void font_io_suspend(bool suspend);
void font_io_frame(bool start);
void font_io_stats(uint32_t stats[10]);
uint32_t font_io_last_read_ms(void);
