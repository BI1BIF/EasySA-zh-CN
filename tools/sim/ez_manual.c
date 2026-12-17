/*
 * Screenshots for the user manual (doc/manual/): every EasySA screen, filled the way
 * the firmware (ez_ui.c) fills it, with made-up measurements.
 *
 *   cd tools/sim
 *   gcc -m32 -O1 -DDT_LANDSCAPE -DDT_MAX_PRIMS=135 -DDT_MAX_POINTS=560 -I../../ez -o ez_manual \
 *       ez_manual.c ../../ez/ez_screens.c ../../ez/dt_gfx.c ../../ez/dt_fonts.c -lm
 *   mkdir -p ../../doc/manual && ./ez_manual
 *
 * Writes PPM files to ../../doc/manual; convert them to PNG (e.g. with Python's PIL).
 * GPL v3 or later.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef DT_CACHE_AUDIT
#include <assert.h>
#endif
#include "ez_screens.h"

#ifndef EZ_DOC_VERSION
#define EZ_DOC_VERSION "0.30"
#endif
#ifndef EZ_DOC_HASH
#define EZ_DOC_HASH "0000000"
#endif

static uint8_t fb[DT_DH][DT_DW][3];
static uint16_t band[DT_DW * 32];
static uint8_t gfx_mem[5000];      // as much as the firmware has (plot.c plot_memory)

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

static void (*after_render)(void);   // draws on the display directly, as the firmware does

static void put_px(int x, int y, uint16_t v) {   // v in the display's byte order
  v = (uint16_t)((v >> 8) | (v << 8));
  fb[y][x][0] = ((v >> 11) & 31) * 255 / 31;
  fb[y][x][1] = ((v >> 5) & 63) * 255 / 63;
  fb[y][x][2] = (v & 31) * 255 / 31;
}

#ifdef DT_CACHE_AUDIT
static void flush_rect(int x,int y,int w,int h,const uint16_t *buf) {
  for(int r=0;r<h;r++)for(int c=0;c<w;c++)put_px(x+c,y+r,buf[r*w+c]);
}
#endif
static void shot_built(const char *name) {
#ifdef DT_CACHE_AUDIT
  dt_gfx_render_cached(0,DT_H,band,sizeof band/2,flush_rect);
  uint32_t stats[3];
  dt_gfx_render_cached(0,DT_H,band,sizeof band/2,flush_rect);
  dt_gfx_cache_stats(stats);assert(stats[0]==0 && stats[1]==120);
#else
  dt_gfx_render(0, DT_H, band, sizeof band / 2, flush);
#endif
  if (after_render) { after_render(); after_render = NULL;dt_gfx_invalidate(); }
  if (dt_gfx_overflow()) printf("WARNING: %s overflowed the display list\n", name);
  char path[128];
  const char *outdir = getenv("EZ_PREVIEW_DIR");
  if (!outdir) outdir = "../../doc/manual";
  snprintf(path, sizeof path, "%s/%s.ppm", outdir, name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  fprintf(f, "P6 %d %d 255\n", DT_DW, DT_DH);
  fwrite(fb, 1, sizeof fb, f);
  fclose(f);
  printf("%-28s %3d prims\n", name, dt_gfx_prim_count());
}

static void shot(const ez_model_t *m, const char *name) {
  ez_build(m);
  shot_built(name);
}

static float trace_buf[450];
static float noise(void) { return (rand() % 1000) / 1000.0f * 6.0f - 3.0f; }

static void fake_trace(ez_model_t *m, float floor_db, const ez_freq_t *f, const float *lv, int nc, float rbw) {
  m->n_trace = 450;
  m->trace = trace_buf;
  for (int i = 0; i < 450; i++) {
    float fi = m->f_start + (float)(m->f_stop - m->f_start) * i / 449;
    float p = powf(10, (floor_db + noise()) / 10);
    for (int c = 0; c < nc; c++) {
      float d = (fi - f[c]) / rbw;
      p += powf(10, lv[c] / 10) * expf(-d * d * 2.8f);
    }
    trace_buf[i] = 10 * log10f(p);
  }
}

// Band Scan waterfall: 2 m with an FM QSO, APRS bursts, a repeater and a weak SSB signal
static void paint_waterfall(void) {
  static uint16_t row[EZ_WF_W];
  ez_model_t t;
  memset(&t, 0, sizeof t);
  t.f_start = 144000000; t.f_stop = 146000000;
  ez_freq_t f[4];
  float lv[4];
  srand(11);
  int fm_on = 1, fm_left = 9;
  for (int r = 0; r < EZ_WF_BOT - EZ_WF_Y; r++) {
    int n = 0;
    if (--fm_left <= 0) { fm_on = !fm_on; fm_left = 6 + rand() % 13; }
    if (fm_on) { f[n] = 145500000; lv[n++] = -41; }
    if (r % 14 == 3) { f[n] = 144800000; lv[n++] = -58; }
    if ((r / 25) % 3 != 2) { f[n] = 145600000; lv[n++] = -63; }
    if (r > 20 && r < 80) { f[n] = 144300000; lv[n++] = -77 + 4 * sinf(r / 3.0f); }
    fake_trace(&t, -104, f, lv, n, 12000);
    ez_wf_row(row, EZ_WF_W, trace_buf, 450, -110);
    for (int x = 0; x < EZ_WF_W; x++) put_px(EZ_WF_X + x, EZ_WF_Y + r, row[x]);
  }
  static uint16_t bar[EZ_WF_BAR_W * EZ_WF_BAR_H];
  ez_wf_bar(bar, -110);
  for (int y = 0; y < EZ_WF_BAR_H; y++)
    for (int x = 0; x < EZ_WF_BAR_W; x++) put_px(EZ_WF_BAR_X + x, EZ_WF_BAR_Y + y, bar[y * EZ_WF_BAR_W + x]);
}

static void base(ez_model_t *m, int screen, const char *title) {
  memset(m, 0, sizeof *m);
  m->screen = screen;
  m->title = title;
  m->battery = 83;
  m->marker = -1;
  m->st_cur = -1;
  m->limit = NAN;
  m->span_lo = m->span_hi = -1;
  m->main_key = -1;
  m->save_keys = 1 << EZ_SAVE_BMP;
  if (screen == EZ_SCR_SIGNAL || screen == EZ_SCR_SCAN || screen == EZ_SCR_TX ||
      screen == EZ_SCR_TXDETAIL || screen == EZ_SCR_FILTER)
    m->save_keys |= 1 << EZ_SAVE_CSV;
  if (screen == EZ_SCR_KEYPAD) m->save_keys = 0;
}

static void list_keys(ez_model_t *m, const char *action) {
  m->keys[0] = "上移"; m->keys[1] = "下移"; m->keys[2] = action; m->keys[3] = "返回"; m->main_key = 2;
}

int main(void) {
  ez_model_t m;
  dt_gfx_set_memory(gfx_mem, sizeof gfx_mem);
  srand(7);

  // Main menu
  // the greeting at power on (a frame of its own, not a model)
  ez_build_greeting(0, "欢迎使用 EasySA 中文版", strlen("欢迎使用 EasySA 中文版"), "开始探索无线电世界", strlen("开始探索无线电世界"), 1);
  shot_built("00-greeting");
  base(&m, EZ_SCR_MENU, "主菜单");
  const char *menu[][2] = {{"信号检测", "433.920 MHz"}, {"频段扫描", "2 m"}, {"发射检测", "20 m"},
                           {"信号发生器", "关闭"}, {"滤波器测试", "1 MHz - 30 MHz"}, {"设置", NULL}};
  for (int i = 0; i < 6; i++) { m.items[i].label = menu[i][0]; m.items[i].value = menu[i][1]; }
  m.n_items = 6;
  m.note = "选择频率，查看信号强度和频偏。";
  m.keys[0] = "上移"; m.keys[1] = "下移"; m.keys[2] = "打开"; m.keys[3] = EZ_KEY_FLIP; m.main_key = 2;
  shot(&m, "01-main-menu");
  {
    ez_model_t q = m;
    q.info_title = "旋转屏幕？";
    q.info_big[0] = "屏幕将旋转180度。";
    q.info2 = "触摸与滚轮随之旋转，再按旋转屏幕即可恢复。"
              "关机后保留此设置。";
    memset(q.keys, 0, sizeof q.keys);
    q.keys[0] = "旋转"; q.keys[1] = "取消"; q.main_key = 1;
    q.save_keys = 0;
    shot(&q, "01c-turn-display");
  }
  m.sel = 2;
  m.note = "经衰减器测量发射功率及2至6次谐波，与限值比较。";
  shot(&m, "01b-main-menu-transmitter");
  m.sel = 0;

  // Signal Check
  base(&m, EZ_SCR_SIGNAL, "信号检测");
  m.chip[0] = "RBW 3.0 kHz";
  m.big_label = "峰值电平"; m.big = "-23.4"; m.big_unit = "dBm";
  m.verdict = "较强"; m.verdict_good = 1; m.rating = 5; m.sub = "S9+70  " EZ_MINUS "  4.57 uW";
  m.f_start = 433420000; m.f_stop = 434420000; m.target = 433920000;
  { ez_freq_t f[] = {433921200}; float lv[] = {-23.4f}; fake_trace(&m, -98, f, lv, 1, 4000); }
  m.ref = -10; m.range = 100;
  { int b = 0; for (int i = 1; i < 450; i++) if (trace_buf[i] > trace_buf[b]) b = i; m.marker = b; }
  m.rows[0] = (ez_item_t){"目标频率", "433.9200 MHz"};
  m.rows[1] = (ez_item_t){"峰值频率", "433.9212 MHz"};
  m.rows[2] = (ez_item_t){"频偏", "+1.2 kHz"};
  m.rows[3] = (ez_item_t){"跨度 (按滚轮切换)", "1 MHz"};
  m.n_rows = 4;
  m.keys[0] = EZ_KEY_LEFT; m.keys[1] = "频率"; m.keys[2] = EZ_KEY_RIGHT; m.keys[3] = "跨度"; m.keys[4] = "菜单";
  m.main_key = 1;
  shot(&m, "02-signal-check");
  { ez_model_t q=m;q.big="-106.2";q.verdict="极弱";q.rating=1;q.sub="S1 / 24.0 fW";q.verdict_good=0;
    shot(&q,"02b-signal-weak");
    q.big="-118.0";q.verdict="无信号";q.rating=0;q.verdict_warn=1;q.sub="未发现有效信号";q.marker=-1;
    shot(&q,"02c-signal-none");
  }

  // Keypad
  base(&m, EZ_SCR_KEYPAD, "频率");
  m.kp_value = "145.5"; m.kp_sel = 11;
  shot(&m, "03-keypad");

  // Band Scan
  base(&m, EZ_SCR_SCAN, "频段扫描");
  m.chip[0] = "2 m  144-146 MHz"; m.chip[1] = "RBW 10.0 kHz";
  m.f_start = 144000000; m.f_stop = 146000000;
  {
    ez_freq_t f[] = {145500000, 144800000, 145600000, 144300000};
    float lv[] = {-41.2f, -58.7f, -63.0f, -77.5f};
    fake_trace(&m, -104, f, lv, 4, 12000);
    const char *nm[] = {"FM 呼叫", "APRS", "中继", "SSB 呼叫"};
    for (int i = 0; i < 4; i++) m.peaks[i] = (ez_peak_t){f[i], lv[i], nm[i]};
    m.n_peaks = 4;
  }
  m.ref = -20; m.range = 100;
  m.keys[0] = "频段"; m.keys[1] = "保持"; m.keys[2] = "检测"; m.keys[3] = "瀑布图"; m.keys[4] = "菜单";
  m.main_key = 2;
  shot(&m, "04-band-scan");
  m.wf = 1; m.wf_lo = -110; m.keys[3] = "列表";
  after_render = paint_waterfall;
  shot(&m, "04c-waterfall");
  m.wf = 0;
  {
    ez_model_t i = m;
    i.info_title = "功率单位说明 (mW)";
    i.info_big[0] = "-41.2 dBm  =  7.59e-5 mW";
    i.info_big[1] = "=  0.0000759 mW  =  75.9 nW";
    i.info = "e-5 表示乘以10的 -5 次方，即小数点向左移5位。";
    i.info2 = "每10 dB相差10倍：0 dBm=1 mW，-10 dBm=0.1 mW，-20 dBm=0.01 mW"
              "，-30 dBm=0.001 mW，以此类推。轻触关闭。";
    memset(i.keys, 0, sizeof i.keys);
    i.keys[0] = "关闭"; i.main_key = 0;
    shot(&i, "04b-band-scan-power-info");
  }

  // Band groups and bands
  base(&m, EZ_SCR_LIST, "频段扫描：类别");
  m.items[0] = (ez_item_t){"业余短波", "160 m 至 10 m"};
  m.items[1] = (ez_item_t){"业余 VHF/UHF", "6 m 至 23 cm"};
  m.items[2] = (ez_item_t){"广播与设备", "CB 至 ISM、移动通信"};
  m.items[3] = (ez_item_t){"自定义范围", "433.05-434.79 MHz"};
  m.n_items = 4; m.sel = 1;
  list_keys(&m, "打开");
  shot(&m, "05-band-groups");
  base(&m, EZ_SCR_LIST, "频段扫描：频段");
  m.items[0] = (ez_item_t){"6 m", "50-52 MHz"};
  m.items[1] = (ez_item_t){"2 m", "144-146 MHz"};
  m.items[2] = (ez_item_t){"70 cm", "430-440 MHz"};
  m.items[3] = (ez_item_t){"23 cm", "1240-1300 MHz"};
  m.n_items = 4; m.sel = 1;
  list_keys(&m, "打开");
  shot(&m, "06-band-list");
  // LTE / NR, inside Radio and devices; and the Custom range
  base(&m, EZ_SCR_LIST, "频段扫描：移动通信");
  {
    static const char *const n[11] = {"700 MHz", "800 MHz", "850 MHz", "900 MHz", "1800 MHz", "1900 MHz", "2100 MHz", "2300 MHz", "2600 MHz", "3500 MHz", "3700 MHz"};
    static const char *const v[11] = {"729-803 MHz", "791-821 MHz", "869-894 MHz", "925-960 MHz", "1805-1880 MHz", "1930-1995 MHz", "2110-2200 MHz",
                                      "2300-2400 MHz", "2496-2690 MHz", "3300-3800 MHz", "3700-4200 MHz"};
    for (int i = 0; i < 11; i++) m.items[i] = (ez_item_t){n[i], v[i], 0, i > 3};
  }
  m.n_items = 11; m.sel = 3;
  list_keys(&m, "打开");
  shot(&m, "06e-cellular");
  base(&m, EZ_SCR_LIST, "频段扫描：自定义");
  m.items[0] = (ez_item_t){"起始频率", "433.05 MHz"};
  m.items[1] = (ez_item_t){"终止频率", "434.79 MHz"};
  m.items[2] = (ez_item_t){"使用此范围", "433.05-434.79 MHz"};
  m.n_items = 3; m.sel = 2;
  list_keys(&m, "选择");
  shot(&m, "06f-custom-range");
  // The same group with IARU Region 2 chosen in Settings
  base(&m, EZ_SCR_LIST, "频段扫描：频段");
  m.items[0] = (ez_item_t){"6 m", "50-54 MHz"};
  m.items[1] = (ez_item_t){"2 m", "144-148 MHz"};
  m.items[2] = (ez_item_t){"1.25 m", "222-225 MHz"};
  m.items[3] = (ez_item_t){"70 cm", "420-450 MHz"};
  m.items[4] = (ez_item_t){"33 cm", "902-928 MHz"};
  m.items[5] = (ez_item_t){"23 cm", "1240-1300 MHz"};
  m.n_items = 6; m.sel = 1;
  list_keys(&m, "打开");
  shot(&m, "06b-band-list-region2");
  base(&m, EZ_SCR_LIST, "频段扫描：频段");
  m.items[0] = (ez_item_t){"CB", "26.965-27.405 MHz"};
  m.items[1] = (ez_item_t){"调频广播", "88-108 MHz"};
  m.items[2] = (ez_item_t){"航空频段", "118-137 MHz"};
  m.items[3] = (ez_item_t){"MURS", "151.82-154.6 MHz"};
  m.items[4] = (ez_item_t){"NOAA WX", "162.4-162.55 MHz"};
  m.items[5] = (ez_item_t){"FRS/GMRS", "462.55-467.725 MHz"};
  m.items[6] = (ez_item_t){"LTE 700", "729-756 MHz"};
  m.items[7] = (ez_item_t){"Cell 850", "869-894 MHz"};
  m.items[8] = (ez_item_t){"ISM 915", "902-928 MHz"};
  m.items[9] = (ez_item_t){"WiFi 2.4", "2400-2483.5 MHz"};
  m.n_items = 10; m.sel = 5;
  list_keys(&m, "打开");
  shot(&m, "06c-devices-region2");
  base(&m, EZ_SCR_LIST, "频段扫描：频段");
  {
    static const char *const n[8] = {"CB", "调频广播", "航空频段", "DAB+", "PMR446", "WiFi 2.4", "ISM", "移动通信"};
    static const char *const v[8] = {"26.965-27.405 MHz", "87.5-108 MHz", "118-137 MHz", "174-240 MHz", "446-446.2 MHz",
                                     "2400-2483.5 MHz", "3 个频段 >", "11 个频段 >"};
    for (int i = 0; i < 8; i++) m.items[i] = (ez_item_t){n[i], v[i]};
  }
  m.n_items = 8; m.sel = 7;
  list_keys(&m, "打开");
  shot(&m, "06d-devices-region1");

  // Transmitter Check: clean
  base(&m, EZ_SCR_TX, "发射检测");
  m.chip[0] = "20 m"; m.chip[1] = "外接衰减 40 dB";
  m.big_label = "基波 (1H)"; m.big = "27.0"; m.big_unit = "dBm";
  m.verdict = "谐波合格"; m.verdict_good = 1; m.sub = "0.50 W / 14.2003 MHz";
  m.harm[0] = -52; m.harm[1] = -61; m.harm[2] = -67; m.harm[3] = -74; m.harm[4] = -78; m.n_harm = 5;
  m.limit = -43; m.limit_label = "限值 -43 dBc";
  m.rows[0] = (ez_item_t){"最差值", "2H  -52 dBc", 1, 0};
  m.rows[1] = (ez_item_t){"余量", "9 dB", 1, 0};
  m.rows[2] = (ez_item_t){"外接衰减 (滚轮调整)", "40 dB"};
  m.rows[3] = (ez_item_t){"RF 输入电平", "-13.0 dBm", 1, 0};
  m.n_rows = 4;
  m.keys[0] = "衰减"; m.keys[1] = "限值"; m.keys[2] = "频段"; m.keys[3] = "重置"; m.keys[4] = "菜单";
  shot(&m, "07-transmitter-check");

  // The same, PTT released: held
  m.chip[2] = "已保持";
  shot(&m, "07b-transmitter-check-held");

  // Full screen harmonics
  {
    ez_model_t d = m;
    d.screen = EZ_SCR_TXDETAIL; d.title = "谐波详情";
    memset(d.keys, 0, sizeof d.keys);
    d.keys[0] = "重置"; d.keys[1] = "衰减测试"; d.keys[2] = "返回"; d.main_key = 2;
    float lv[] = {27.0f, -25.0f, -34.0f, -40.0f, -47.0f, -51.0f};
    ez_freq_t f0 = 14200300;
    d.hn = 6;
    for (int k = 0; k < 6; k++) { d.hval[k] = 1; d.hf[k] = f0 * (k + 1); d.hdbm[k] = lv[k]; }
    d.sub = "最差 2H -52 dBc，余量 9 dB";
    shot(&d, "07c-harmonics");
    // ATT TEST: running, passed, failed
    d.verdict = "衰减测试"; d.verdict_good = 0; d.verdict_warn = 0;
    d.keys[1] = "停止测试";
    d.banner = "衰减测试中，请保持发射";
    d.sub = "衰减测试 2/2，内置 31 dB：4H";
    shot(&d, "07d-att-test-running");
    d.keys[1] = "衰减测试"; d.banner = NULL;
    d.verdict = "谐波合格"; d.verdict_good = 1;
    d.chip[2] = "衰减测试通过";
    d.sub = "衰减测试通过，最大变化 0.8 dB";
    shot(&d, "07e-att-test-ok");
    d.chip[2] = NULL;
    d.verdict = "仪器自身谐波"; d.verdict_good = 0; d.verdict_warn = 1;
    d.banner = "检测到仪器自身谐波，请增加外接衰减";
    d.sub = "内置衰减增加 10 dB，2H 变化 9.6 dB";
    shot(&d, "07f-att-test-fail");
  }
  m.chip[2] = NULL;

  // Transmitter Check: too much at the input
  m.big = "33.5"; m.sub = "2.24 W / 14.2003 MHz";
  m.verdict = "输入过强"; m.verdict_good = 0; m.verdict_warn = 1;
  m.harm[0] = -45; m.harm[1] = -55;
  m.rows[0] = (ez_item_t){"最差值", "2H  -45 dBc", 1, 0};
  m.rows[1] = (ez_item_t){"余量", "2 dB", 1, 0};
  m.rows[3] = (ez_item_t){"RF 输入电平", "-6.5 dBm", 0, 1};
  m.banner = "输入超过 -10 dBm，请加衰减或轻触柱状图测试";
  shot(&m, "08-transmitter-check-too-strong");

  // Signal Generator
  base(&m, EZ_SCR_GEN, "信号发生器");
  m.chip[0] = "正弦波";
  m.gen_freq = "145.500"; m.gen_level = "-30.0"; m.gen_mod = "FM 5 kHz";
  m.gen_field = 0; m.gen_on = 1; m.gen_step = "10 kHz";
  m.note = "电平 -115 至 -19 dBm。滚轮调整选中值，轻触输出开关信号。";
  m.keys[0] = "选项"; m.keys[1] = "步进"; m.keys[2] = "频率"; m.keys[3] = "菜单";
  m.main_key = -1;
  shot(&m, "09-signal-generator");
  m.gen_on=0;shot(&m,"09b-signal-generator-off");

  // Filter Test: reference
  base(&m, EZ_SCR_NORMALIZE, "滤波器测试");
  m.note = "范围 5.700 MHz 至 15.700 MHz。先测参考，再接入滤波器。";
  m.verdict = "参考测量中 7 / 16";
  m.keys[0] = "开始"; m.keys[1] = "停止"; m.keys[2] = "参考"; m.keys[3] = "菜单"; m.main_key = 2;
  shot(&m, "10-filter-reference");

  // Filter Test: band pass
  base(&m, EZ_SCR_FILTER, "滤波器测试");
  m.chip[0] = "已归一化"; m.chip[1] = "RBW 30.0 kHz";
  m.big_label = EZ_MINUS "3 dB 带宽"; m.big = "2.41"; m.big_unit = "MHz";
  m.verdict = "带通"; m.sub = "中心 10.700 MHz";
  m.f_start = 5700000; m.f_stop = 15700000;
  m.n_trace = 450; m.trace = trace_buf;
  for (int i = 0; i < 450; i++) {
    float f = 5.7f + 10.0f * i / 449, d = (f - 10.7f) / 1.205f;
    float db = -1.3f - 10 * log10f(1 + powf(d * d, 3));
    trace_buf[i] = (db < -55 ? -55 : db) + noise() * 0.4f;
  }
  m.ref = 5; m.range = 80;
  m.span_lo = (int)((9.495f - 5.7f) / 10 * 449); m.span_hi = (int)((11.905f - 5.7f) / 10 * 449);
  m.limit = -4.3f; m.limit_label = EZ_MINUS "3 dB";
  m.rows[0] = (ez_item_t){"插入损耗", "1.3 dB"};
  m.rows[1] = (ez_item_t){EZ_MINUS "3 dB 边界", "9.495 MHz / 11.905 MHz"};
  m.rows[2] = (ez_item_t){EZ_MINUS "40 dB 带宽", "11.587 MHz"};
  m.rows[3] = (ez_item_t){"矩形系数 40/3", "4.8"};
  m.n_rows = 4;
  m.keys[0] = "开始"; m.keys[1] = "停止"; m.keys[2] = "参考"; m.keys[3] = "测量"; m.keys[4] = "菜单";
  m.main_key = 3;
  shot(&m, "11-filter-test");
  m.f_start=1000000;m.f_stop=50000000;m.big="10.700";m.big_label="截止频率";m.big_unit="MHz";
  m.sub="截止点 10.700 MHz";m.span_lo=m.span_hi=-1;m.n_rows=3;
  m.rows[1]=(ez_item_t){"3 dB 频率","10.700 MHz"};
  m.rows[2]=(ez_item_t){"40 dB 频率","33.835 MHz"};
  for(int i=0;i<450;i++){float f=1.0f+49.0f*i/449;trace_buf[i]=-1.3f-10*log10f(1+powf(f/10.7f,8));}
  m.verdict="低通";shot(&m,"11b-filter-lowpass");
  for(int i=0;i<450;i++){float f=1.0f+49.0f*i/449;trace_buf[i]=-1.3f-10*log10f(1+powf(10.7f/f,8));}
  m.rows[2]=(ez_item_t){"40 dB 频率","3.383 MHz"};
  m.verdict="高通";shot(&m,"11c-filter-highpass");
  for(int i=0;i<450;i++)trace_buf[i]=-1.3f;
  m.big="-";m.big_unit=NULL;m.verdict="平坦";m.sub="未找到 3 dB 边界";m.limit=NAN;m.n_rows=1;
  shot(&m,"11d-filter-flat");

  // Settings
  base(&m, EZ_SCR_LIST, "设置");
  m.items[0] = (ez_item_t){"主题", "橙色"};
  m.items[1] = (ez_item_t){"IARU 分区 (频段范围)", "1 欧洲、非洲"};
  m.items[2] = (ez_item_t){"日期与时间", "2026-12-17 14:30"};
  m.items[3] = (ez_item_t){"Ultra 模式 (800 MHz 以上)", "开启", 1, 0};
  m.items[4] = (ez_item_t){"自检", "通过", 1, 0};
  m.items[5] = (ez_item_t){"触摸校准", "五点校准"};
  m.items[6] = (ez_item_t){"开机问候", "开启"};
  m.items[7] = (ez_item_t){"SD 卡连接电脑", NULL};
  m.items[8] = (ez_item_t){"从 SD 卡安装固件", NULL};
  m.items[9] = (ez_item_t){"固件更新 (DFU)", NULL};
  m.items[10] = (ez_item_t){"EasySA " EZ_DOC_VERSION, "EasySA4_" EZ_DOC_HASH};
  m.n_items = 11; m.sel = 7;
  list_keys(&m, "修改");
  shot(&m, "12-settings");
  base(&m, EZ_SCR_KEYPAD, "日期");
  m.kp_value = "2026-12-1"; m.kp_sel = 11; m.kp_plain = true;
  m.kp_hint = "输入日期 YYYYMMDD 后确定，当前 2026-12-17 14:30";
  shot(&m, "12b-date");
  m.title="时间";m.kp_value="14:30";m.kp_hint="输入时间 HHMM 后确定，当前 2026-12-17 14:30";
  shot(&m,"12f-time");
  ez_build_touchcal(1,5,16,16,"左上角");shot_built("12g-touch-calibration");
  ez_build_touchcal(5,5,240,160,"中央");shot_built("12h-touch-calibration-center");
  // the SD card as a USB drive
  base(&m, EZ_SCR_LIST, "USB 磁盘");
  m.save_keys = 0;
  m.info_title = "USB 磁盘";
  m.info_big[0] = "SD 卡已连接电脑";
  m.info_big[1] = "SD 卡，30436 MB";
  m.info2 = "可在电脑上复制文件，测量已暂停。完成后先弹出磁盘，"
            "再轻触屏幕或按滚轮返回。";
  m.keys[0] = "完成"; m.main_key = 0;
  shot(&m, "12c-usb-disk");
  // a program on the computer uses the tinySA ("ui off")
  base(&m, EZ_SCR_MENU, "远程控制");
  m.save_keys = 0;
  m.info_title = "远程控制";
  m.info_big[0] = "当前由";
  m.info_big[1] = "电脑控制";
  m.info2 = "电脑程序正在使用仪器，轻触屏幕或按滚轮"
            "可恢复本机操作。";
  m.main_key = -1;
  shot(&m, "16b-remote");
  // install firmware from the SD card: the files, then the question
  base(&m, EZ_SCR_LIST, "安装固件：选择文件");
  m.items[0] = (ez_item_t){"EasySA-0.21-tinySA-Ultra.bin", NULL};
  m.items[1] = (ez_item_t){"EasySA-0.20-tinySA-Ultra.bin", NULL};
  m.items[2] = (ez_item_t){"tinySA4_v1.4-345.bin", NULL};
  m.n_items = 3; m.sel = 2;
  list_keys(&m, "选择");
  shot(&m, "12d-firmware-files");
  base(&m, EZ_SCR_LIST, "安装固件");
  m.save_keys = 0;
  m.info_title = "安装此固件？";
  m.info_big[0] = "当前：EasySA4_" EZ_DOC_HASH;
  m.info_big[1] = "新版：tinySA4_v1.4-345-gf38c7d7";
  m.info = "tinySA4_v1.4-345.bin";
  m.info2 = "保留设置和校准，约需15秒，随后自动重启。"
            "更新期间请勿关机。";
  m.keys[0] = "安装"; m.keys[1] = "取消"; m.main_key = 1;
  shot(&m, "12e-firmware-ask");
  ez_build_update("EasySA4_0.30_ZH2","EasySA4_0.30_ZH_preview",42);shot_built("12i-firmware-progress");

  // Self test
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.note = "仪器使用内部信号进行自检，请稍候。"
           "设置与校准保留，接好线后按开始。";
  m.keys[0] = "开始"; m.keys[1] = "返回"; m.main_key = 0;
  shot(&m, "13-self-test-start");
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_n = 14;
  for (int i = 0; i < 14; i++) { m.st_status[i] = i < 4 ? 1 : 0; m.st_cause[i] = ""; }
  m.st_cur = 4;
  m.verdict = "正在测试 5 / 14";
  shot(&m, "14-self-test-running");
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_n = 14;
  for (int i = 0; i < 14; i++) { m.st_status[i] = i < 2 ? 1 : 0; m.st_cause[i] = ""; }
  m.st_status[2] = 2; m.st_cause[2] = "信号电平";
  m.verdict = "正在测试 3 / 14";
  m.banner = "请检查连接线，轻触屏幕继续";
  shot(&m, "15-self-test-no-cable");
  base(&m, EZ_SCR_SELFTEST, "自检");
  m.st_n = 14;
  for (int i = 0; i < 14; i++) { m.st_status[i] = 1; m.st_cause[i] = ""; }
  m.verdict = "全部 14 项测试通过"; m.verdict_good = 1;
  m.keys[0] = "重测"; m.keys[1] = "返回"; m.main_key = 0;
  shot(&m, "16-self-test-done");
  dt_gfx_begin(DT_RGB(0,0,0));
  dt_text(12,6,&dt_font_bar,DT_RGB(255,160,0),DT_LEFT,"13px / RGB565 / 16-level AA");
  const char *samples[]={
    "0123456789   -100.0   +12.5   83%   1e-10",
    "0O  1Il  2Z  5S  8B   ABCDEFGH  abcdefgh",
    "Hz kHz MHz GHz   dB dBm dBc   mW µW Ω",
    ". , : ; / \\ ( ) [ ] { }  + - = %  ° ± ×",
    "频率 433.9200 MHz   频偏 +1.2 kHz",
    "衰减 40 dB   功率 -23.4 dBm   带宽 3.0 kHz"
  };
  for(int i=0;i<6;i++)dt_text(12,45+i*27,&dt_font_micro,DT_RGB(255,255,255),DT_LEFT,samples[i]);
  for(int i=0;i<16;i++)dt_rect(12+i*28,236,27,28,DT_RGB(i*17,i*17,i*17));
  dt_text(12,282,&dt_font_micro,DT_RGB(230,230,230),DT_LEFT,"Native size. No resize, sharpening or blur.");
  shot_built("17-small-type-specimen");
  return 0;
}
