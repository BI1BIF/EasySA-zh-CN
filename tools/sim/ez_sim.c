/*
 * EasySA PC simulator: draws every screen with made-up measurements and saves
 * screenshots (PPM) to ./out. Uses the same ez_screens.c and dt_gfx.c as the firmware.
 *
 *   cd tools/sim
 *   gcc -O1 -DDT_LANDSCAPE -I../../ez -o ez_sim ez_sim.c ../../ez/ez_screens.c \
 *       ../../ez/dt_gfx.c ../../ez/dt_fonts.c -lm
 *   mkdir -p out && ./ez_sim
 *
 * GPL v3 or later.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ez_screens.h"

static uint8_t fb[DT_DH][DT_DW][3];
static uint16_t band[DT_DW * 32];
static uint8_t gfx_mem[5000];      // as much as the firmware has (plot.c buffers)
static int shot_n;

static void flush(int y, int h, const uint16_t *buf) {
  for (int r = 0; r < h; r++)
    for (int x = 0; x < DT_DW; x++) {
      uint16_t v = buf[r * DT_DW + x];
      v = (uint16_t)((v >> 8) | (v << 8));
      fb[y + r][x][0] = ((v >> 11) & 31) * 255 / 31;
      fb[y + r][x][1] = ((v >> 5) & 63) * 255 / 63;
      fb[y + r][x][2] = (v & 31) * 255 / 31;
    }
}

static void shot(const ez_model_t *m, const char *name) {
  ez_build(m);
  dt_gfx_render(0, DT_H, band, sizeof band / 2, flush);
  if (dt_gfx_overflow()) printf("WARNING: %s overflowed the display list\n", name);
  char path[96];
  snprintf(path, sizeof path, "out/%02d_%s.ppm", ++shot_n, name);
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6 %d %d 255\n", DT_DW, DT_DH);
  fwrite(fb, 1, sizeof fb, f);
  fclose(f);
  printf("%s  (%d prims, %d point values, %d text bytes)\n", path, dt_gfx_prim_count(), dt_gfx_points_used(), dt_gfx_text_used());
}

static float trace_buf[450];        // as many points as the tinySA Ultra sweeps

static float noise(void) { return (rand() % 1000) / 1000.0f * 6.0f - 3.0f; }

// A spectrum: noise floor plus Gaussian-shaped carriers (as an RBW filter draws them)
static void fake_trace(ez_model_t *m, int n, float floor_db, const ez_freq_t *f, const float *lv, int nc, float rbw) {
  m->n_trace = n;
  m->trace = trace_buf;
  for (int i = 0; i < n; i++) {
    float fi = m->f_start + (float)(m->f_stop - m->f_start) * i / (n - 1);
    float p = powf(10, (floor_db + noise()) / 10);
    for (int c = 0; c < nc; c++) {
      float d = (fi - f[c]) / rbw;
      p += powf(10, lv[c] / 10) * expf(-d * d * 2.8f);
    }
    trace_buf[i] = 10 * log10f(p);
  }
}

static void base(ez_model_t *m, int screen, const char *title) {
  memset(m, 0, sizeof *m);
  m->screen = screen;
  m->title = title;
  m->battery = 83;
  m->marker = -1;
  m->limit = NAN;
  m->span_lo = m->span_hi = -1;
  m->main_key = -1;
}

int main(void) {
  ez_model_t m;
  dt_gfx_set_memory(gfx_mem, sizeof gfx_mem);
  srand(7);

  // Main menu
  base(&m, EZ_SCR_MENU, "主菜单");
  m.help = 1;
  m.chip[0] = "LOW 0-800 MHz";
  const char *menu[][2] = {
    {"信号检测", "433.920 MHz"}, {"频段扫描", "2 m"}, {"发射检测", "20 m"},
    {"信号发生器", "关闭"}, {"滤波器测试", "10.7 MHz"}, {"设置", NULL}};
  for (int i = 0; i < 6; i++) { m.items[i].label = menu[i][0]; m.items[i].value = menu[i][1]; }
  m.n_items = 6; m.sel = 0;
  m.note = "选择频率，查看信号强度和频偏。";
  m.keys[0] = "上移"; m.keys[1] = "下移"; m.keys[2] = "打开"; m.main_key = 2;
  shot(&m, "menu");

  // Signal Check
  base(&m, EZ_SCR_SIGNAL, "信号检测");
  m.help = 1;
  m.chip[0] = "RBW 3 kHz"; m.chip[1] = "ATT 0 dB";
  m.big_label = "峰值电平"; m.big = "-23.4"; m.big_unit = "dBm";
  m.verdict = "较强"; m.verdict_good = 1; m.rating = 5; m.sub = "S9+50  " "\x81" "  4.6 " "uW";
  m.f_start = 433820000; m.f_stop = 434020000; m.target = 433920000;
  { ez_freq_t f[] = {433921200}; float lv[] = {-23.4f}; fake_trace(&m, 450, -98, f, lv, 1, 3000); }
  m.ref = -10; m.range = 100;
  int best = 0; for (int i = 1; i < m.n_trace; i++) if (m.trace[i] > m.trace[best]) best = i;
  m.marker = best;
  m.rows[0] = (ez_item_t){"目标频率", "433.9200 MHz"};
  m.rows[1] = (ez_item_t){"峰值频率", "433.9212 MHz"};
  m.rows[2] = (ez_item_t){"频偏", "+1.2 kHz", 1};
  m.rows[3] = (ez_item_t){"跨度", "200 kHz"};
  m.n_rows = 4;
  m.keys[0] = EZ_KEY_LEFT; m.keys[1] = "频率"; m.keys[2] = EZ_KEY_RIGHT; m.keys[3] = "保持"; m.keys[4] = "菜单";
  m.main_key = 1;
  shot(&m, "signal_check");

  // Band Scan
  base(&m, EZ_SCR_SCAN, "频段扫描");
  m.help = 1;
  m.chip[0] = "2 m  144-146 MHz"; m.chip[1] = "RBW 10 kHz";
  m.f_start = 144000000; m.f_stop = 146000000;
  {
    ez_freq_t f[] = {145500000, 144800000, 145600000, 144300000, 145212500};
    float lv[] = {-41.2f, -58.7f, -63.0f, -77.5f, -82.1f};
    fake_trace(&m, 450, -104, f, lv, 5, 12000);
    const char *nm[] = {"FM 呼叫", "APRS", "Repeater R0", "SSB 呼叫", "Repeater RV50"};
    for (int i = 0; i < 5; i++) m.peaks[i] = (ez_peak_t){f[i], lv[i], nm[i]};
    m.n_peaks = 5;
  }
  m.ref = -20; m.range = 100; m.sel = 0;
  m.keys[0] = EZ_KEY_LEFT; m.keys[1] = "频段"; m.keys[2] = EZ_KEY_RIGHT; m.keys[3] = "检测"; m.keys[4] = "菜单";
  m.main_key = 3;
  shot(&m, "band_scan");

  // Transmitter Check: passes
  base(&m, EZ_SCR_TX, "发射检测");
  m.help = 1;
  m.chip[0] = "20 m"; m.chip[1] = "EXT ATT 40 dB";
  m.big_label = "FUNDAMENTAL"; m.big = "37.0"; m.big_unit = "dBm";
  m.verdict = "谐波合格"; m.verdict_good = 1; m.sub = "5.0 W at 14.2003 MHz";
  m.harm[0] = -52; m.harm[1] = -61; m.harm[2] = -67; m.harm[3] = -74; m.harm[4] = -78; m.n_harm = 5;
  m.limit = -43; m.limit_label = "limit -43 dBc";
  m.rows[0] = (ez_item_t){"最差值", "2H  -52 dBc", 1};
  m.rows[1] = (ez_item_t){"余量", "9 dB", 1};
  m.rows[2] = (ez_item_t){"EXTERNAL ATTENUATOR", "40 dB"};
  m.rows[3] = (ez_item_t){"限值", "-43 dBc"};
  m.n_rows = 4;
  m.keys[0] = "衰减"; m.keys[1] = "限值"; m.keys[2] = "频段"; m.keys[3] = "测量"; m.keys[4] = "菜单";
  m.main_key = 3;
  shot(&m, "tx_check_pass");

  // Transmitter Check: fails, and no attenuator set
  m.chip[1] = "未接衰减器"; m.chip_warn = 2;
  m.big = "-3.1"; m.verdict = "谐波过高"; m.verdict_good = 0; m.verdict_warn = 1;
  m.sub = "0.49 mW at 14.2003 MHz";
  m.harm[0] = -38; m.harm[1] = -47;
  m.rows[0] = (ez_item_t){"最差值", "2H  -38 dBc", 0, 1};
  m.rows[1] = (ez_item_t){"余量", "-5 dB", 0, 1};
  m.rows[2] = (ez_item_t){"EXTERNAL ATTENUATOR", "none", 0, 1};
  m.banner = "Use an attenuator: a transmitter straight into RF destroys the tinySA";
  shot(&m, "tx_check_fail");

  // Transmitter Check as the firmware fills it: a 2 m radio, 6f out of range, the danger banner
  base(&m, EZ_SCR_TX, "发射检测");
  m.chip[0] = "2 m"; m.chip[1] = "EXT ATT 30 dB";
  m.big_label = "FUNDAMENTAL"; m.big = "36.2"; m.big_unit = "dBm";
  m.verdict = "谐波合格"; m.verdict_good = 1; m.sub = "4.17 W at 145.5000 MHz";
  m.harm[0] = -64; m.harm[1] = -91; m.harm[2] = -77; m.harm[3] = -85; m.n_harm = 4;
  m.limit = -60; m.limit_label = "limit -60 dBc";
  m.rows[0] = (ez_item_t){"最差值", "2H  -64 dBc", 1, 0};
  m.rows[1] = (ez_item_t){"余量", "4 dB", 1, 0};
  m.rows[2] = (ez_item_t){"外接衰减 (滚轮调整)", "30 dB", 0, 0};
  m.rows[3] = (ez_item_t){"RF 输入电平", "6.2 dBm", 0, 1};
  m.n_rows = 4;
  m.banner = "危险：输入超过 0 dBm，请立即增加衰减";
  m.keys[0] = "衰减"; m.keys[1] = "限值"; m.keys[2] = "频段"; m.keys[3] = "菜单";
  shot(&m, "tx_check_firmware");

  // Signal Generator
  base(&m, EZ_SCR_GEN, "信号发生器");
  m.help = 1;
  m.chip[0] = "LOW OUTPUT";
  m.chip[0] = "方波"; m.chip_warn = 1;
  m.gen_freq = "1234.57"; m.gen_level = "-115.0"; m.gen_mod = "FM 75 kHz";
  m.gen_field = 1; m.gen_on = 1; m.gen_step = "100 kHz";
  m.note = "Level -115 to -18 dBm. Above 800 MHz: square wave, level not calibrated.";
  m.keys[0] = "选项"; m.keys[1] = "步进"; m.keys[2] = "TYPE"; m.keys[3] = "ON / OFF"; m.keys[4] = "菜单";
  m.main_key = 3;
  shot(&m, "generator");

  // Filter Test: the reference, as the firmware fills it (longest note)
  base(&m, EZ_SCR_NORMALIZE, "滤波器测试");
  m.note = "Range 5300.000 MHz to 5400.000 MHz. Press REFERENCE, wait, then put the filter in.";
  m.verdict = "MEASURING THE REFERENCE  7 / 16";
  m.keys[0] = "开始"; m.keys[1] = "停止"; m.keys[2] = "参考"; m.keys[3] = "菜单"; m.main_key = 2;
  shot(&m, "filter_reference");

  // Filter Test: result
  base(&m, EZ_SCR_FILTER, "滤波器测试");
  m.help = 1;
  m.chip[0] = "已归一化";
  m.big_label = EZ_MINUS "3 dB 带宽"; m.big = "2.41"; m.big_unit = "MHz";
  m.verdict = "带通"; m.sub = "centre 10.700 MHz";
  m.f_start = 5700000; m.f_stop = 15700000;
  m.n_trace = 450; m.trace = trace_buf;
  for (int i = 0; i < m.n_trace; i++) {
    float f = 5.7f + 10.0f * i / (m.n_trace - 1), d = (f - 10.7f) / 1.205f;
    float db = -1.3f - 10 * log10f(1 + powf(d * d, 3));
    trace_buf[i] = (db < -70 ? -70 : db) + noise() * 0.3f;
  }
  m.ref = 5; m.range = 80;
  m.span_lo = (int)((9.495f - 5.7f) / 10 * 449); m.span_hi = (int)((11.905f - 5.7f) / 10 * 449);
  m.limit = -4.3f; m.limit_label = EZ_MINUS "3 dB";
  m.rows[0] = (ez_item_t){"插入损耗", "1.3 dB", 1};
  m.rows[1] = (ez_item_t){EZ_MINUS "3 dB 边界", "9.495 / 11.905 MHz"};
  m.rows[2] = (ez_item_t){EZ_MINUS "40 dB 带宽", "11.6 MHz"};
  m.rows[3] = (ez_item_t){"SHAPE FACTOR", "4.8"};
  m.n_rows = 4;
  m.chip[1] = "RBW 30.0 kHz";
  m.rows[3] = (ez_item_t){"矩形系数 40/3", "4.8"};
  m.banner = "参考信号弱，请开启噪声源后重测参考";
  m.keys[0] = "开始"; m.keys[1] = "停止"; m.keys[2] = "参考"; m.keys[3] = "测量"; m.keys[4] = "菜单";
  m.main_key = 3;
  shot(&m, "filter_test");

  // Keypad
  base(&m, EZ_SCR_KEYPAD, "SIGNAL CHECK: FREQUENCY");
  m.kp_value = "433.92"; m.kp_sel = 11;
  shot(&m, "keypad");

  // Band list (the longest list: 10 rows)
  base(&m, EZ_SCR_LIST, "频段扫描：频段");
  {
    const char *bl[][2] = {{"CB", "26.9-27.4 MHz"}, {"调频广播", "87.5-108 MHz"}, {"航空频段", "118-137 MHz"},
      {"PMR446", "446-446.2 MHz"}, {"ISM 433", "433.1-434.8 MHz"}, {"SRD 868", "863-870 MHz"},
      {"LTE 800", "791-821 MHz"}, {"GSM 900", "925-960 MHz"}, {"DAB+", "174-240 MHz"}, {"WiFi 2.4", "2400-2483.5 MHz"}};
    for (int i = 0; i < 10; i++) { m.items[i].label = bl[i][0]; m.items[i].value = bl[i][1]; m.items[i].warn = i >= 5 && i != 8 ? 1 : 0; }
    m.n_items = 10; m.sel = 3;
  }
  m.keys[0] = "上移"; m.keys[1] = "下移"; m.keys[2] = "打开"; m.keys[3] = "返回"; m.main_key = 2;
  shot(&m, "band_list");

  // Band Scan above the range of the mode
  base(&m, EZ_SCR_SCAN, "频段扫描");
  m.chip[0] = "GSM 900  925-960 MHz";
  m.f_start = 925000000; m.f_stop = 960000000; m.ref = -20; m.range = 100;
  m.note = "扫描此频段前，请在设置中开启 Ultra 模式";
  m.banner = "This band is above 800 MHz";
  m.keys[0] = "频段"; m.keys[1] = "保持"; m.keys[2] = "检测"; m.keys[3] = "菜单";
  shot(&m, "band_scan_range");

  // The fullest status bar: a long band, RBW and MAX HOLD (MAX HOLD must give way)
  base(&m, EZ_SCR_SCAN, "频段扫描");
  m.chip[0] = "WiFi 2.4  2400-2483.5 MHz"; m.chip[1] = "RBW 100.0 kHz"; m.chip[2] = "峰值保持";
  m.f_start = 2400000000ULL; m.f_stop = 2483500000ULL; m.ref = -20; m.range = 100;
  m.keys[0] = "频段"; m.keys[1] = "实时"; m.keys[2] = "检测"; m.keys[3] = "菜单";
  shot(&m, "status_full");

  // Self test: instructions, running with a failure waiting for a touch, done
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_cur = -1;
  m.note = "The tinySA checks itself with its own test signal, about a minute. "
           "设置与校准保留，接好线后按开始。";
  m.keys[0] = "开始"; m.keys[1] = "返回"; m.main_key = 0;
  shot(&m, "selftest_start");
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_n = 14; m.st_cur = -1;
  for (int i = 0; i < 14; i++) { m.st_status[i] = i < 6 ? 1 : 0; m.st_cause[i] = ""; }
  m.st_status[6] = 2; m.st_cause[6] = "Signal level ";
  m.st_status[3] = 3; m.st_cause[3] = "Frequency ";
  m.verdict = "RUNNING TEST 7 OF 14";
  m.banner = "Touch screen to continue";
  shot(&m, "selftest_running");
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_n = 14; m.st_cur = -1;
  for (int i = 0; i < 14; i++) { m.st_status[i] = 1; m.st_cause[i] = ""; }
  m.verdict = "ALL 14 TESTS PASSED"; m.verdict_good = 1;
  m.keys[0] = "重测"; m.keys[1] = "返回"; m.main_key = 0;
  shot(&m, "selftest_done");

  // A screen that is not built yet
  base(&m, EZ_SCR_SOON, "频段扫描");
  m.keys[0] = "菜单"; m.main_key = 0;
  shot(&m, "soon");

  // Frequency formatting
  {
    char b[32];
    ez_freq_t t[] = {0, 999, 1000, 433920000, 433921200, 5300000000ULL, 999999999, 1000000000};
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) { ez_fmt_freq(b, t[i], 4); printf("fmt %llu -> %s\n", (unsigned long long)t[i], b); }
  }

  // Settings list
  base(&m, EZ_SCR_LIST, "设置");
  const char *st[][2] = {{"主题", "橙色"}, {"IARU 分区 (频段范围)", "3 亚洲、太平洋"}, {"日期与时间", "2026-12-17 14:30"},
                         {"Ultra 模式 (800 MHz 以上)", "开启"}, {"自检", "通过"}, {"触摸校准", "五点校准"},
                         {"开机问候", "关闭"}, {"SD 卡连接电脑", NULL}, {"从 SD 卡安装固件", NULL},
                         {"固件更新 (DFU)", NULL}, {"EasySA 0.30 ZH2", "EasySA4_0.30_ZH2"}};
  for (int i = 0; i < 11; i++) { m.items[i].label = st[i][0]; m.items[i].value = st[i][1]; }
  m.n_items = 11; m.sel = 2;
  m.keys[0] = "上移"; m.keys[1] = "下移"; m.keys[2] = "修改"; m.keys[3] = "返回"; m.main_key = 2;
  shot(&m, "settings");

  return 0;
}
