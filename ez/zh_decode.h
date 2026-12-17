/* Independent canonical-Huffman glyphs. No history or preceding glyph reads. */
static uint8_t zh_big_cache[8][100], zh_small_cache[16][36];
static uint16_t zh_cache_key[24];
static uint32_t zh_cache_age[24], zh_clock;
static const uint8_t *zh_decode(int size, int index) {
  int base = size == 20 ? 0 : 8, count = size == 20 ? 8 : 16, slot = base;
  uint32_t oldest = 0;
  zh_clock++;
  for (int i = base; i < base + count; i++) {
    uint32_t age = zh_clock - zh_cache_age[i];
    if (zh_cache_key[i] == index + 1) {
      zh_cache_age[i] = zh_clock;
      return size == 20 ? zh_big_cache[i] : zh_small_cache[i - 8];
    }
    if (age >= oldest) { oldest = age; slot = i; }
  }
  uint8_t *pixels = size == 20 ? zh_big_cache[slot] : zh_small_cache[slot - 8];
  const uint16_t *offset = size == 20 ? zh_offset_20 : zh_offset_12;
  const uint8_t *data = size == 20 ? zh_bits_20 : zh_bits_12;
  const uint8_t *counts = size == 20 ? zh_counts_20 : zh_counts_12;
  const uint8_t *symbols = size == 20 ? zh_symbols_20 : zh_symbols_12;
  const uint16_t *fast = size == 20 ? zh_fast_20 : zh_fast_12;
  data += offset[index];
  unsigned bitpos = 0;
  for (int pos = 0; pos < size * size / 4; pos++) {
    unsigned word = ((unsigned)data[bitpos >> 3] << 8) | data[(bitpos >> 3) + 1];
    unsigned entry = fast[(word >> (8 - (bitpos & 7))) & 255];
    if (entry & 15) { pixels[pos] = entry >> 4; bitpos += entry & 15; continue; }
    unsigned code = 0, first = 0, symbol = 0;
    int length;
    for (length = 1; length < 16; length++) {
      code = (code << 1) | ((data[bitpos >> 3] >> (7 - (bitpos & 7))) & 1); bitpos++;
      unsigned count = counts[length];
      if (code - first < count) { pixels[pos] = symbols[symbol + code - first]; break; }
      symbol += count; first = (first + count) << 1;
    }
    if (length == 16) return 0;
  }
  zh_cache_key[slot] = index + 1; zh_cache_age[slot] = zh_clock;
  return pixels;
}
