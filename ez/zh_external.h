/* Display-only translations for messages returned by the unmodified RF core. */
static const char *zh_external(const char *s) {
  if (!s) return s;
  static const char *const words[][2] = {
    {"Signal level ", "信号电平"}, {"Flatness ", "平坦度"},
    {"Frequency ", "频率"}, {"Above ", "超出上限"}, {"Passband ", "通带"},
    {"Attenuator ", "衰减器"}, {"Display ", "显示"}, {"Level ", "电平"}, {"Stopband ", "阻带"},
    {"Touch screen to continue", "轻触屏幕继续"},
    {"Cable connected? Touch screen to continue", "请检查连接线，轻触屏幕继续"},
    {"Self test complete. Touch the screen to continue", "自检完成，轻触屏幕继续"},
    {"busy, try again", "仪器忙，请重试"}, {"battery too low, charge first", "电量低，请先充电"},
    {"no SD card or card error", "未插卡或 SD 卡错误"}, {"file not found", "找不到文件"},
    {"file read error", "文件读取错误"}, {"not a firmware file for SD update", "不支持此固件文件"},
    {"firmware for another model", "固件机型不匹配"}, {"image size error", "固件大小错误"},
    {"vector table error", "向量表错误"}, {"file incomplete", "文件不完整"}, {"CRC error", "CRC 校验错误"},
    {"file too fragmented, copy it again", "文件碎片过多，请重新复制"},
    {"SD card sector read error", "SD 卡扇区读取错误"},
  };
  for (unsigned i = 0; i < sizeof words / sizeof words[0]; i++)
    if (!strcmp(s, words[i][0])) return words[i][1];
  return s;
}
