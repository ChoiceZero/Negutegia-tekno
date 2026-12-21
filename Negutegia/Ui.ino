#include "Ui.h"
#include <math.h>
#include "Config.h"

namespace {
const uint8_t ICON_WRENCH[] PROGMEM = {0x0E, 0x06, 0x0B, 0x1C, 0x38, 0x70, 0xE0, 0x40};
const uint8_t ICON_GEAR[] PROGMEM = {0x18, 0x7E, 0x66, 0xC3, 0xC3, 0x66, 0x7E, 0x18};
constexpr uint8_t CHAR_W = 6;  // 5x7 font + 1px spacing
constexpr uint16_t ACTION_PAGE_MS = 2000;
constexpr uint8_t ACTION_LINES = 3;

// Settings carousel below home skips the system items (they live under KONTROL MANUALA)
SettingId userId(uint8_t pos) {
  return static_cast<SettingId>(pos < S_SYS_FIRST ? pos : pos + SYS_SETTING_COUNT);
}
uint8_t userPos(SettingId id) { return id < S_SYS_FIRST ? id : id - SYS_SETTING_COUNT; }
}  // namespace

bool Ui::begin() {
  ok_ = d_.begin(SSD1306_SWITCHCAPVCC, Cfg::OLED_ADDR);
  if (!ok_) return false;
  d_.cp437(true);  // correct CP437 mapping (degree sign = 0xF8)
  d_.setTextColor(SSD1306_WHITE);
  d_.setTextWrap(false);
  d_.clearDisplay();
  d_.display();
  return true;
}

void Ui::showSplash(const __FlashStringHelper* msg) {
  if (!ok_) return;
  d_.clearDisplay();
  centerText("NEGUTEGIA", 14, 2);
  d_.setTextSize(1);
  int16_t w = strlen_P(reinterpret_cast<const char*>(msg)) * CHAR_W;
  d_.setCursor((128 - w) / 2, 42);
  d_.print(msg);
  d_.display();
}

// ---------------------------------------------------------------------------
// Navigation (Interfaz_diagrama)
// ---------------------------------------------------------------------------
void Ui::go(Screen s, uint8_t index) {
  screen_ = s;
  index_ = index;
  dirty_ = true;
}

void Ui::handle(Input in, bool repeat) {
  lastInputMs_ = millis();
  if (asleep_) {  // the first press only wakes the screen
    asleep_ = false;
    if (ok_) d_.ssd1306_command(SSD1306_DISPLAYON);
    dirty_ = true;
    return;
  }
  // Auto-repeat is only useful while changing a value
  if (repeat && screen_ != SETTING_EDIT) return;

  switch (screen_) {
    case HOME:
      if (in == IN_OK_LONG) go(MANUAL_MODE);                       // [OK] denbora bat
      else if (in == IN_FWD && ctl_.manualMode()) go(MANUAL_LIST);  // manual on + [aurrera]
      else if (in == IN_BACK) go(SETTINGS_LIST);                    // [atzera]
      break;

    case MANUAL_MODE:  // Kontrol manuala aktibatzeko pantaila
      if (in == IN_OK) {
        ctl_.setManualMode(!ctl_.manualMode());
        dirty_ = true;
      } else if (in == IN_FWD) {
        go(HOME);
      } else if (in == IN_BACK) {
        go(SYS_LIST);                               // behera: system carousel
      }
      break;

    case MANUAL_LIST:  // carousel above home, bottom -> top
      if (in == IN_FWD) {
        go(MANUAL_LIST, (index_ + 1) % ACT_COUNT);  // zerrendan gora
      } else if (in == IN_BACK) {
        if (index_ == 0) go(HOME);                  // atzera + first element
        else go(MANUAL_LIST, index_ - 1);           // zerrendan behera
      } else if (in == IN_OK) {
        ctl_.toggleManualCommand(static_cast<Act>(index_));  // kontrola on/off
        dirty_ = true;
      }
      break;

    case SETTINGS_LIST:  // carousel below home, top -> bottom
    case SYS_LIST: {    // same, below the KONTROL MANUALA page
      bool sys = screen_ == SYS_LIST;
      uint8_t count = sys ? SYS_SETTING_COUNT : USER_SETTING_COUNT;
      if (in == IN_BACK) {
        go(screen_, (index_ + 1) % count);          // zerrendan behera
      } else if (in == IN_FWD) {
        if (index_ > 0) go(screen_, index_ - 1);    // zerrendan gora
        else go(sys ? MANUAL_MODE : HOME);          // aurrera + first element
      } else if (in == IN_OK) {
        SettingId id = sys ? static_cast<SettingId>(S_SYS_FIRST + index_) : userId(index_);
        editValue_ = set_.get(id);
        go(SETTING_EDIT, id);                       // balore aldaketa orria
      }
      break;
    }

    case SETTING_EDIT: {
      SettingId id = static_cast<SettingId>(index_);
      int16_t lo, hi;
      set_.limits(id, lo, hi);
      int16_t step = SETTING_META[id].step;
      if (in == IN_BACK) {
        editValue_ = (editValue_ - step < lo) ? lo : editValue_ - step;  // balorea -1
      } else if (in == IN_FWD) {
        editValue_ = (editValue_ + step > hi) ? hi : editValue_ + step;  // balorea +1
      } else if (in == IN_OK) {
        set_.set(id, editValue_);                           // ezarri
        if (id >= S_SYS_FIRST && id < S_PERSIST_COUNT) go(SYS_LIST, id - S_SYS_FIRST);
        else go(SETTINGS_LIST, userPos(id));
      }
      dirty_ = true;
      break;
    }
  }
}

void Ui::update(uint32_t now) {
  // Leaving manual mode (e.g. with the physical switch) closes its carousel
  if (screen_ == MANUAL_LIST && !ctl_.manualMode()) go(HOME);

  // Inactivity: return home, discarding an unfinished edit
  if (screen_ != HOME && now - lastInputMs_ >= Cfg::UI_TIMEOUT_MS) go(HOME);

  // Burn-in protection: sleep after the screen timeout (0 min 0 s = never)
  uint32_t sleepMs = (set_.get(S_SCREEN_MIN) * 60UL + set_.get(S_SCREEN_SEC)) * 1000UL;
  if (!asleep_ && !set_.get(S_SCREEN_AWAKE) && sleepMs && now - lastInputMs_ >= sleepMs) {
    asleep_ = true;
    if (ok_ && !set_.get(S_SCREEN_SAVER)) d_.ssd1306_command(SSD1306_DISPLAYOFF);
  }

  if (dirty_ || now - lastDrawMs_ >= Cfg::UI_REFRESH_MS) {
    lastDrawMs_ = now;
    dirty_ = false;
    render();
  }
}

// ---------------------------------------------------------------------------
// Screens (LCD diseinua 3)
// ---------------------------------------------------------------------------
void Ui::render() {
  if (!ok_ || (asleep_ && !set_.get(S_SCREEN_SAVER))) return;  // panel off: no I2C traffic
  d_.clearDisplay();
  if (asleep_) {
    drawScreensaver();
    d_.display();
    return;
  }
  switch (screen_) {
    case HOME: drawHome(); break;
    case MANUAL_MODE: drawManualMode(); break;
    case MANUAL_LIST: drawManualList(); break;
    case SETTINGS_LIST:
    case SYS_LIST: drawSettingsList(); break;
    case SETTING_EDIT: drawSettingEdit(); break;
  }
  d_.display();
}

void Ui::drawHome() {
  const Readings& r = sens_.readings();
  char buf[12];
  d_.setTextSize(1);

  // Readings, top-left
  if (r.bmeOk) {
    snprintf(buf, sizeof(buf), "%d\xF8" "C", static_cast<int>(lroundf(r.tempC)));
    d_.setCursor(0, 0);
    d_.print(buf);
    snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(lroundf(r.humidity)));
    d_.setCursor(0, 8);
    d_.print(buf);
  } else {
    d_.setCursor(0, 0);
    d_.print(F("--\xF8" "C"));
    d_.setCursor(0, 8);
    d_.print(F("--%"));
  }
  if (r.lux < 10000) snprintf(buf, sizeof(buf), "%ulx", r.lux);
  else snprintf(buf, sizeof(buf), "%uklx", r.lux / 1000);
  d_.setCursor(0, 16);
  d_.print(buf);

  // Clock, top-right
  snprintf(buf, sizeof(buf), "%02u:%02u", clk_.hour(), clk_.minute());
  d_.setCursor(128 - 5 * CHAR_W, 0);
  d_.print(buf);

  // Up: manual-control carousel (available while manual mode is on)
  if (ctl_.manualMode()) {
    chevronUp(64, 0);
    d_.drawBitmap(60, 5, ICON_WRENCH, 8, 8, SSD1306_WHITE);
  }

  // Running systems, centre (pages of 3 if more are active)
  const char* running[ACT_COUNT];
  uint8_t n = 0;
  for (uint8_t i = 0; i < ACT_COUNT; i++) {
    if (act_.isOn(static_cast<Act>(i))) running[n++] = ACT_RUNNING[i];
  }
  const int16_t cx = 58;
  if (n == 0) {
    const char* idle = ctl_.manualMode() ? "MANUALA" : "GELDIRIK";
    d_.setCursor(cx - strlen(idle) * CHAR_W / 2, 33);
    d_.print(idle);
  } else {
    uint8_t pages = (n + ACTION_LINES - 1) / ACTION_LINES;
    uint8_t first = ((millis() / ACTION_PAGE_MS) % pages) * ACTION_LINES;
    uint8_t lines = (n - first < ACTION_LINES) ? n - first : ACTION_LINES;
    int16_t y = 24 + (ACTION_LINES - lines) * 9 / 2;
    for (uint8_t i = 0; i < lines; i++, y += 9) {
      const char* s = running[first + i];
      d_.setCursor(cx - strlen(s) * CHAR_W / 2, y);
      d_.print(s);
    }
  }

  // Right: [OK] > manual-mode page
  d_.setCursor(94, 33);
  d_.print(F("[OK]"));
  chevronRight(121, 36);

  // Down: settings carousel
  d_.drawBitmap(60, 51, ICON_GEAR, 8, 8, SSD1306_WHITE);
  chevronDown(64, 60);
}

void Ui::drawManualMode() {
  chevronUp(64, 0);  // [aurrera] home, [atzera] system carousel
  title("KONTROL MANUALA", 5);
  bool on = ctl_.manualMode();
  toggle(64, 19, on);
  centerText(on ? "ON" : "OFF", 36, 2);
  centerText("[OK] Aldatu", 51);
  chevronDown(64, 60);
}

void Ui::drawManualList() {
  Act a = static_cast<Act>(index_);
  bool on = ctl_.manualCommand(a);
  chevronUp(64, 0);
  title(ACT_TITLE[a], 5);
  toggle(64, 19, on);
  centerText(on ? "ON" : "OFF", 36, 2);
  centerText("[OK] Aldatu", 51);
  chevronDown(64, 60);
}

void Ui::formatValue(char* buf, size_t len, SettingId id, int16_t v) const {
  if (id == S_SW_DEBOUNCE || id == S_SCREEN_AWAKE) snprintf(buf, len, "%s", v ? "ON" : "OFF");
  else if (id == S_SCREEN_SAVER) snprintf(buf, len, "%s", v ? "BABESA" : "ITZALI");
  else snprintf(buf, len, "%d%s", v, SETTING_META[id].unit);
}

void Ui::drawSettingsList() {
  SettingId id = screen_ == SYS_LIST ? static_cast<SettingId>(S_SYS_FIRST + index_) : userId(index_);
  char buf[16];
  chevronUp(64, 0);
  title(SETTING_META[id].title, 5);
  formatValue(buf, sizeof(buf), id, set_.get(id));
  centerText(buf, 23, 2);
  centerText("[OK] Aldatu", 46);
  chevronDown(64, 60);
}

void Ui::drawSettingEdit() {
  SettingId id = static_cast<SettingId>(index_);
  char buf[16];
  const int16_t areaW = 110;  // leave room for the +/- boxes
  title(SETTING_META[id].title, 5, areaW);

  formatValue(buf, sizeof(buf), id, editValue_);
  int16_t w = strlen(buf) * CHAR_W * 2;
  int16_t x = (areaW - w) / 2;
  d_.drawRect(x - 4, 20, w + 7, 20, SSD1306_WHITE);
  d_.setTextSize(2);
  d_.setCursor(x, 23);
  d_.print(buf);

  centerText("[OK] Ezarri", 50, 1, areaW);

  // [+] = aurrera, [-] = atzera
  d_.drawRect(113, 2, 14, 14, SSD1306_WHITE);
  d_.drawFastHLine(116, 8, 8, SSD1306_WHITE);
  d_.drawFastVLine(119, 5, 8, SSD1306_WHITE);
  d_.drawRect(113, 48, 14, 14, SSD1306_WHITE);
  d_.drawFastHLine(116, 54, 8, SSD1306_WHITE);
}

// Clock that jumps to a new spot every few seconds, so no pixel stays lit
void Ui::drawScreensaver() {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", clk_.hour(), clk_.minute());
  uint32_t k = millis() / Cfg::SCREEN_SAVER_MOVE_MS;
  d_.setTextSize(2);
  d_.setCursor(k * 37 % (128 - 59), k * 23 % (64 - 15));  // 5 chars x 12 px, 16 px high
  d_.print(buf);
}

// ---------------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------------
void Ui::centerText(const char* s, int16_t y, uint8_t size, int16_t areaW) {
  int16_t w = strlen(s) * CHAR_W * size - size;  // no trailing gap
  d_.setTextSize(size);
  d_.setCursor((areaW - w) / 2, y);
  d_.print(s);
}

void Ui::title(const char* s, int16_t y, int16_t areaW) {
  centerText(s, y, 1, areaW);
  int16_t w = strlen(s) * CHAR_W - 1;
  d_.drawFastHLine((areaW - w) / 2, y + 9, w, SSD1306_WHITE);
}

void Ui::chevronUp(int16_t cx, int16_t y) {
  d_.drawLine(cx - 3, y + 3, cx, y, SSD1306_WHITE);
  d_.drawLine(cx, y, cx + 3, y + 3, SSD1306_WHITE);
}

void Ui::chevronDown(int16_t cx, int16_t y) {
  d_.drawLine(cx - 3, y, cx, y + 3, SSD1306_WHITE);
  d_.drawLine(cx, y + 3, cx + 3, y, SSD1306_WHITE);
}

void Ui::chevronRight(int16_t x, int16_t cy) {
  d_.drawLine(x, cy - 3, x + 3, cy, SSD1306_WHITE);
  d_.drawLine(x + 3, cy, x, cy + 3, SSD1306_WHITE);
}

void Ui::toggle(int16_t cx, int16_t y, bool on) {
  const int16_t w = 28, h = 14, x = cx - w / 2;
  if (on) {
    d_.fillRoundRect(x, y, w, h, h / 2, SSD1306_WHITE);
    d_.fillCircle(x + w - h / 2 - 1, y + h / 2, 4, SSD1306_BLACK);
  } else {
    d_.drawRoundRect(x, y, w, h, h / 2, SSD1306_WHITE);
    d_.fillCircle(x + h / 2, y + h / 2, 4, SSD1306_WHITE);
  }
}
