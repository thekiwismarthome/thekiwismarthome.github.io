// nESP screen and behaviour, drawn straight onto an LVGL 9 layer.
//
// Everything is one struct with in-class functions so that build.py can paste it
// inside an ESPHome lambda. Keep it free of static data members and templates.
// It knows nothing about ESPHome: the YAML feeds it values and inputs, and reads
// back what it wants sent to Home Assistant. preview/render.cpp draws it on a PC.

struct NespUI {
  enum Screen { HOME, MENU, MODES, FANS, TIMER, IDLE };
  enum Mode { COOL, HEAT, AUTO, DRY, OFF };

  const lv_font_t *f_huge = nullptr, *f_large = nullptr, *f_mid = nullptr, *f_title = nullptr, *f_body = nullptr,
                  *f_small = nullptr, *f_icon_l = nullptr, *f_icon_m = nullptr, *f_icon_s = nullptr;
  lv_obj_t *obj = nullptr;
  lv_layer_t *layer = nullptr;
  uint16_t *glow_pixels = nullptr;
  lv_image_dsc_t glow_image = {};
  uint32_t glow_key = 0;

  float t_min = 16, t_max = 31, t_step = 1;

  // What Home Assistant reports
  bool connected = false;
  int ha_mode = OFF, ha_fan = 0;
  float ha_target = 21, room = NAN, humidity = NAN, outside = NAN;
  char condition[24] = "";
  int fc_temp[12] = {0};
  int fc_hour[12] = {0};
  int fc_count = 0;
  bool have_time = false;
  int hour = 12, minute = 0, wday = 0;  // wday 0 = Sunday

  // What the dial shows (ahead of Home Assistant while you are turning)
  int mode = OFF, last_mode = HEAT, fan = 0;
  float target = 21;
  bool locked = false;

  int screen = HOME, sel = 0;
  float sel_anim = 0;
  int timer_draft = 45;
  uint32_t now = 0, last_input = 0, last_frame = 0, down_at = 0, nudge_at = 0;
  uint32_t temp_due = 0, temp_quiet = 0, mode_quiet = 0, fan_quiet = 0, toast_until = 0;
  uint32_t boost_end = 0, timer_end = 0;
  int boost_fan = 0;
  float boost_target = 21;
  bool down = false, swallow = false, dirty = true, partial = false;
  uint32_t signature = 0;
  char toast[40] = "";

  // Requests for the device to carry out, cleared by whoever handles them
  bool send_temp = false, send_mode = false, send_fan = false;
  int haptic = 0;  // 1 = tick, 2 = bump
  int vibration = 1;  // strength: 0 off, 1 light, 2 medium, 3 strong

  // ---------------------------------------------------------------- helpers
  bool passed(uint32_t t) const { return (int32_t) (now - t) >= 0; }
  bool pending(uint32_t t) const { return t != 0 && !passed(t); }
  uint32_t later(uint32_t ms) const { uint32_t t = now + ms; return t ? t : 1; }
  int minutes_left(uint32_t end) const { return (int) ((end - now + 59999) / 60000); }

  static const char *mode_key(int m) {
    static const char *const K[] = {"cool", "heat", "auto", "dry", "off"};
    return K[m];
  }
  static const char *mode_name(int m) {
    static const char *const N[] = {"Cool", "Heat", "Auto", "Dry", "Off"};
    return N[m];
  }
  static const char *mode_icon(int m) {
    static const char *const I[] = {"\U000F0717", "\U000F0238", "\U000F1A79", "\U000F058E", "\U000F0425"};
    return I[m];
  }
  static uint32_t mode_colour(int m) {
    static const uint32_t C[] = {0x45B4FF, 0xFF7A45, 0xB9A2FF, 0xF2C14E, 0x8A97A8};
    return C[m];
  }
  static const char *fan_key(int i) {
    static const char *const K[] = {"auto", "quiet", "low", "med", "high", "super high"};
    return K[i];
  }
  static const char *fan_name(int i) {
    static const char *const N[] = {"Auto", "Quiet", "Low", "Medium", "High", "Max"};
    return N[i];
  }
  static int mode_from(const char *s) {
    if (strcmp(s, "cool") == 0) return COOL;
    if (strcmp(s, "heat") == 0) return HEAT;
    if (strcmp(s, "dry") == 0) return DRY;
    if (strcmp(s, "auto") == 0 || strcmp(s, "heat_cool") == 0) return AUTO;
    return OFF;
  }
  static int fan_from(const char *s) {
    for (int i = 0; i < 6; i++)
      if (strcmp(s, fan_key(i)) == 0) return i;
    return 0;
  }

  // The colour of what the system is doing; Auto borrows heat or cool
  uint32_t accent() const {
    if (mode == AUTO && !std::isnan(room)) {
      if (target > room + 0.2f) return mode_colour(HEAT);
      if (target < room - 0.2f) return mode_colour(COOL);
    }
    return mode_colour(mode);
  }
  // How far the room has to move, in the direction this mode can move it
  float gap() const {
    if (std::isnan(room) || mode == OFF) return 0;
    float d = target - room;
    if (mode == HEAT) return d > 0 ? d : 0;
    if (mode == AUTO) return std::fabs(d);
    return d < 0 ? -d : 0;
  }
  bool working() const { return gap() > 0.3f; }
  bool night() const { return have_time && (hour >= 22 || hour < 7); }
  float backlight() const {
    if (screen == IDLE) return night() ? 0.08f : 0.35f;
    return night() ? 0.45f : 0.85f;
  }

  // ---------------------------------------------------------------- actions
  void say(const char *text) {
    snprintf(toast, sizeof(toast), "%s", text);
    toast_until = later(2200);
    dirty = true;
  }
  void go(int s, int index = 0) {
    screen = s;
    sel = index;
    sel_anim = index;
    dirty = true;
  }
  void set_mode(int m) {
    if (m != OFF) last_mode = m;
    else if (mode != OFF) last_mode = mode;
    mode = m;
    if (m == OFF) {
      boost_end = 0;
      timer_end = 0;
    }
    send_mode = true;
    mode_quiet = later(6000);
    dirty = true;
  }
  void set_fan(int i) {
    int n = i < 0 ? 0 : (i > 5 ? 5 : i);
    if (n != i) haptic = 2;
    if (n != fan) {
      fan = n;
      send_fan = true;
      fan_quiet = later(6000);
    }
    dirty = true;
  }
  float clamp_temp(float t) const { return t < t_min ? t_min : (t > t_max ? t_max : t); }
  void set_target(float t, uint32_t delay) {
    target = clamp_temp(t);
    temp_due = later(delay);
    dirty = true;
  }
  // Boost: fan on full and two degrees further, then back to how it was
  void start_boost() {
    if (mode == OFF) set_mode(last_mode);
    boost_fan = fan;
    boost_target = target;
    bool warming = mode == HEAT || (mode == AUTO && !std::isnan(room) && target > room);
    set_fan(5);
    set_target(target + (warming ? 2 : -2), 0);
    boost_end = later(20 * 60000);
  }
  void end_boost(bool restore_target) {
    boost_end = 0;
    set_fan(boost_fan);
    if (restore_target) set_target(boost_target, 0);
  }

  static const char *vibration_name(int v) {
    static const char *const N[] = {"Off", "Light", "Medium", "Strong"};
    return N[v];
  }
  // How long to run the motor for the buzz that is waiting, in milliseconds
  int pulse_ms() const {
    static const int TICK[] = {0, 12, 20, 35};
    static const int BUMP[] = {0, 30, 45, 70};
    return haptic == 2 ? BUMP[vibration] : TICK[vibration];
  }

  // ---------------------------------------------------------------- input
  void turn(int dir) {
    last_input = now;
    dirty = true;
    if (locked) {
      nudge_at = later(1800);
      haptic = 2;
      return;
    }
    haptic = 1;
    switch (screen) {
      case IDLE:
        go(HOME);  // the first click only wakes the screen
        break;
      case HOME:
        if (mode == OFF) {
          haptic = 0;  // turning never switches it on: hold, or pick a mode in the menu
          say("Hold to turn on");
        } else {
          if (boost_end) end_boost(false);
          float next = clamp_temp(target + dir * t_step);
          if (next == target) {
            haptic = 2;
            char b[32];
            snprintf(b, sizeof(b), "%.0f° is the %s", next, dir > 0 ? "highest" : "lowest");
            say(b);
          } else {
            set_target(next, 700);  // send once the knob stops, so fast turns lose nothing
          }
        }
        break;
      case MENU:
        sel = (sel + dir + 8) % 8;
        break;
      case MODES:
        sel = (sel + dir + 5) % 5;
        break;
      case FANS:
        set_fan(fan + dir);
        break;
      case TIMER:
        timer_draft += dir * 15;
        if (timer_draft < 0) timer_draft = 0;
        if (timer_draft > 180) timer_draft = 180;
        break;
    }
  }

  void press() {
    last_input = now;
    dirty = true;
    if (locked) {
      nudge_at = later(1800);
      haptic = 2;
      return;
    }
    haptic = 1;
    switch (screen) {
      case HOME:
        go(MENU);
        break;
      case MENU:
        pick(sel);
        break;
      case MODES:
        set_mode(sel);
        go(HOME);
        break;
      case TIMER:
        timer_end = timer_draft ? later(timer_draft * 60000) : 0;
        if (timer_draft && mode == OFF) set_mode(last_mode);
        go(HOME);
        say(timer_draft ? "Sleep timer started" : "Timer cleared");
        break;
      default:
        go(HOME);
    }
  }

  void pick(int item) {
    switch (item) {
      case 0:
        go(MODES, mode);
        break;
      case 1:
        go(FANS);
        break;
      case 2:
        if (boost_end) {
          end_boost(true);
          go(HOME);
          say("Boost stopped");
        } else {
          start_boost();
          go(HOME);
        }
        break;
      case 3:
        timer_draft = timer_end ? ((minutes_left(timer_end) + 14) / 15) * 15 : 45;
        go(TIMER);
        break;
      case 4:
        go(IDLE);
        break;
      case 5:
        locked = true;
        go(HOME);
        say("Locked");
        break;
      case 6:  // stays in the menu, so each strength can be felt before leaving
        vibration = (vibration + 1) % 4;
        haptic = 2;
        break;
      default:
        go(HOME);
    }
  }

  void hold() {
    last_input = now;
    dirty = true;
    haptic = 2;
    if (locked) {
      locked = false;
      nudge_at = 0;
      go(HOME);
      say("Unlocked");
    } else if (screen == HOME) {
      set_mode(mode == OFF ? last_mode : OFF);
      say(mode == OFF ? "Turned off" : "Turned on");
    } else {
      go(HOME);
    }
  }

  uint32_t hold_time() const { return locked ? 1600 : 650; }

  void button(bool pressed) {
    last_input = now;
    dirty = true;
    if (pressed) {
      down = true;
      down_at = now;
      swallow = screen == IDLE;  // waking up is all this press does
      if (swallow) go(HOME);
    } else {
      if (down && !swallow) press();
      down = false;
    }
  }

  // Next twelve hours from the weather entity's forecast_hourly attribute.
  // utc_offset is whole hours between local time and UTC.
  void parse_forecast(const char *s, int utc_offset) {
    fc_count = 0;
    const char *p = s;
    while (fc_count < 12 && (p = strstr(p, "'temperature':")) != nullptr) {
      p += 14;
      float t = strtof(p, nullptr);
      const char *d = strstr(p, "'datetime':");
      if (d == nullptr) break;
      const char *tee = strchr(d + 11, 'T');
      if (tee == nullptr) break;
      fc_temp[fc_count] = (int) std::lround(t);
      fc_hour[fc_count] = (atoi(tee + 1) + utc_offset + 24) % 24;
      fc_count++;
    }
    dirty = true;
  }

  // ---------------------------------------------------------------- clock
  // Call often. Returns true when the screen needs drawing again.
  bool tick(uint32_t ms) {
    now = ms;
    if (temp_due == 0 && !pending(temp_quiet)) target = ha_target;
    if (!pending(mode_quiet)) {
      mode = ha_mode;
      if (mode != OFF) last_mode = mode;
      else boost_end = timer_end = 0;
    }
    if (!pending(fan_quiet)) fan = ha_fan;

    if (down && !swallow && now - down_at >= hold_time()) {
      swallow = true;
      hold();
    }
    if (boost_end && passed(boost_end)) {
      end_boost(true);
      say("Boost finished");
    }
    if (timer_end && passed(timer_end)) {
      set_mode(OFF);
      say("Sleep timer finished");
    }
    if (temp_due && passed(temp_due)) {
      temp_due = 0;
      temp_quiet = later(6000);
      send_temp = true;
    }
    uint32_t quiet = now - last_input;
    if (screen != HOME && screen != IDLE && quiet > 15000) go(HOME);
    else if (screen == HOME && quiet > 45000 && !down) go(IDLE);
    if (toast_until && passed(toast_until)) {
      toast_until = 0;
      dirty = true;
    }
    if (nudge_at && passed(nudge_at)) {
      nudge_at = 0;
      dirty = true;
    }

    // Redraw when anything on screen has changed
    uint32_t sig = (uint32_t) mode * 31 + fan;
    auto mix = [&sig](float v) { sig = sig * 131 + (std::isnan(v) ? 7u : (uint32_t) (int) (v * 10)); };
    mix(target);
    mix(room);
    mix(humidity);
    mix(outside);
    mix(minute);
    mix(connected);
    mix(boost_end ? minutes_left(boost_end) : 0);
    mix(timer_end ? minutes_left(timer_end) : 0);
    for (const char *c = condition; *c; c++) sig = sig * 131 + *c;
    if (sig != signature) {
      signature = sig;
      dirty = true;
    }

    uint32_t every = 0;  // frame interval for anything animated
    if (down && !swallow) every = 40;
    else if ((screen == MENU || screen == MODES) && std::fabs(sel_anim - sel) > 0.02f) every = 30;
    else if (screen == HOME && working() && !locked) every = 110;
    else if (screen == FANS && fan == 0) every = 110;

    if (dirty || (every && now - last_frame >= every)) {
      // The heating or cooling shimmer only moves along part of the ring
      partial = !dirty && !down && screen == HOME && working() && !locked;
      dirty = false;
      last_frame = now;
      return true;
    }
    return false;
  }

  // Tells LVGL what to redraw after tick() returns true. A full frame is slow on
  // this chip, so the shimmer redraws only a few small boxes around the lit ticks.
  void invalidate() {
    if (!partial) {
      lv_obj_invalidate(obj);
      return;
    }
    float lo = std::fmin(target, room), hi = std::fmax(target, room);
    lv_area_t area = {0, 0, 0, 0};
    int ticks = 0;
    for (int i = 0; i <= 61; i++) {
      float t = t_min + (t_max - t_min) * i / 60.0f;
      bool lit = i <= 60 && t >= lo - 0.05f && t <= hi + 0.05f;
      if (lit) {
        float a = (135 + i * 4.5f) * 0.0174532925f;
        for (int end = 0; end < 2; end++) {
          float radius = end ? 233.0f : 205.0f;
          int x = (int) (240 + std::cos(a) * radius), y = (int) (240 + std::sin(a) * radius);
          if (ticks == 0 && end == 0) area = {x, y, x, y};
          if (x < area.x1) area.x1 = x;
          if (y < area.y1) area.y1 = y;
          if (x > area.x2) area.x2 = x;
          if (y > area.y2) area.y2 = y;
        }
        ticks++;
      }
      if (ticks && (!lit || ticks == 6)) {
        lv_area_t box_area = {area.x1 - 6, area.y1 - 6, area.x2 + 6, area.y2 + 6};
        lv_obj_invalidate_area(obj, &box_area);
        ticks = 0;
      }
    }
  }

  // ---------------------------------------------------------------- lights
  void leds(uint32_t *out) const {
    uint32_t colour = accent();
    for (int i = 0; i < 13; i++) {
      float v = 0.12f;
      if (nudge_at) {
        colour = 0xFF3030;
        v = 0.8f;
      } else if (screen == IDLE || mode == OFF) {
        v = 0;
      } else if (screen == TIMER) {
        v = i / 13.0f < timer_draft / 180.0f ? 0.7f : 0.02f;
      } else if (screen == FANS || boost_end) {
        float speed = boost_end ? 6.0f : 1.5f + (fan ? fan : 3);
        float w = (std::sin(now / 1000.0f * speed * 1.6f - i * 0.483f) + 1) / 2;
        v = 0.04f + 0.75f * w * w * w;
      } else if (working()) {
        v = 0.28f + 0.17f * std::sin(now / 900.0f);
      }
      if (night()) v *= 0.25f;
      uint32_t r = (uint32_t) (((colour >> 16) & 255) * v), g = (uint32_t) (((colour >> 8) & 255) * v),
               b = (uint32_t) ((colour & 255) * v);
      out[i] = (r << 16) | (g << 8) | b;
    }
  }

  // ---------------------------------------------------------------- drawing primitives
  void line(float angle, float r0, float r1, int width, uint32_t colour, int opa = 255) {
    float a = angle * 0.0174532925f;
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1.x = 240 + std::cos(a) * r0;
    d.p1.y = 240 + std::sin(a) * r0;
    d.p2.x = 240 + std::cos(a) * r1;
    d.p2.y = 240 + std::sin(a) * r1;
    d.width = width;
    d.color = lv_color_hex(colour);
    d.opa = opa;
    d.round_start = 1;
    d.round_end = 1;
    lv_draw_line(layer, &d);
  }
  // radius is the middle of the stroke, angles in degrees clockwise from 3 o'clock
  void arc(float radius, float a0, float a1, int width, uint32_t colour, int opa = 255, bool rounded = false) {
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center.x = 240;
    d.center.y = 240;
    d.radius = (uint16_t) (radius + width / 2.0f);
    d.width = width;
    if (a1 - a0 >= 359.5f) {
      d.start_angle = 0;
      d.end_angle = 360;
    } else {
      d.start_angle = (int) std::fmod(a0 + 720.0f, 360.0f);
      d.end_angle = (int) std::fmod(a1 + 720.0f, 360.0f);
    }
    d.color = lv_color_hex(colour);
    d.opa = opa;
    d.rounded = rounded;
    lv_draw_arc(layer, &d);
  }
  void box(int x, int y, int w, int h, int radius, uint32_t colour, int opa = 255, int border = 0) {
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = radius;
    if (border) {
      d.bg_opa = LV_OPA_TRANSP;
      d.border_width = border;
      d.border_color = lv_color_hex(colour);
      d.border_opa = opa;
    } else {
      d.bg_color = lv_color_hex(colour);
      d.bg_opa = opa;
    }
    lv_area_t area = {x, y, x + w - 1, y + h - 1};
    lv_draw_rect(layer, &d, &area);
  }
  void disc(float cx, float cy, int r, uint32_t colour, int opa = 255, int border = 0) {
    box((int) (cx - r), (int) (cy - r), r * 2, r * 2, LV_RADIUS_CIRCLE, colour, opa, border);
  }
  int width_of(const char *s, const lv_font_t *font) {
    lv_point_t size;
    lv_text_get_size(&size, s, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
  }
  void text_left(const char *s, float x, float cy, const lv_font_t *font, uint32_t colour, int opa = 255) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font = font;
    d.color = lv_color_hex(colour);
    d.opa = opa;
    d.text = s;
    d.text_local = 1;  // drawing happens later, so LVGL must keep its own copy
    int w = width_of(s, font), h = lv_font_get_line_height(font);
    lv_area_t area = {(int) x, (int) (cy - h / 2.0f), (int) x + w + 4, (int) (cy - h / 2.0f) + h - 1};
    lv_draw_label(layer, &d, &area);
  }
  void text(const char *s, float cx, float cy, const lv_font_t *font, uint32_t colour = 0xFFFFFF, int opa = 255) {
    text_left(s, cx - width_of(s, font) / 2.0f, cy, font, colour, opa);
  }
  // Soft radial light centred cy pixels down the screen. Dithered, because a plain
  // gradient in dark colours shows bands on a 16-bit panel. It is painted into an
  // image once and reused until the colour changes.
  void glow(uint32_t colour, int cy, int strength) {
    uint32_t key = (colour << 8) ^ (uint32_t) strength ^ ((uint32_t) cy << 21) ^ 0x80000000u;
    if (glow_pixels == nullptr) {
      glow_pixels = (uint16_t *) lv_malloc(480 * 480 * 2);
      if (glow_pixels == nullptr) return;  // no memory: stay black
      glow_image.header.magic = LV_IMAGE_HEADER_MAGIC;
      glow_image.header.cf = LV_COLOR_FORMAT_RGB565;
      glow_image.header.w = 480;
      glow_image.header.h = 480;
      glow_image.header.stride = 480 * 2;
      glow_image.data_size = 480 * 480 * 2;
      glow_image.data = (const uint8_t *) glow_pixels;
    }
    if (key != glow_key) {
      glow_key = key;
      static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
      // brightness by squared distance, so no square root per pixel
      float level[257];
      for (int i = 0; i <= 256; i++) {
        float d = std::sqrt(i / 256.0f);
        float f = d < 0.55f ? 1.0f - d / 0.55f * 0.7f : 0.3f * (1.0f - (d - 0.55f) / 0.45f);
        level[i] = f * strength / 255.0f;
      }
      float cr = ((colour >> 16) & 255) * 31 / 255.0f, cg = ((colour >> 8) & 255) * 63 / 255.0f,
            cb = (colour & 255) * 31 / 255.0f;
      const int reach = 340 * 340;
      for (int y = 0; y < 480; y++) {
        for (int x = 0; x < 480; x++) {
          int d2 = (x - 240) * (x - 240) + (y - cy) * (y - cy);
          float v = 0;
          if (d2 < reach) {  // blend between table entries to avoid a visible dot in the middle
            float at = d2 * (256.0f / reach);
            int i = (int) at;
            v = level[i] + (level[i + 1] - level[i]) * (at - i);
          }
          float t = (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.0f;
          int r = (int) (cr * v + t), g = (int) (cg * v + t), b = (int) (cb * v + t);
          glow_pixels[y * 480 + x] = (uint16_t) ((r << 11) | (g << 5) | b);
        }
      }
    }
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = &glow_image;
    lv_area_t area = {0, 0, 479, 479};
    lv_draw_image(layer, &d, &area);
  }
  float angle_of(float t) const { return 135 + (clamp_temp(t) - t_min) / (t_max - t_min) * 270; }
  static uint32_t temp_colour(float t) {
    static const float AT[] = {8, 14, 19, 23, 28};
    static const uint32_t C[] = {0x5078FF, 0x45B4FF, 0x6ED7B4, 0xFFBE50, 0xFF643C};
    if (t <= AT[0]) return C[0];
    for (int i = 1; i < 5; i++) {
      if (t <= AT[i]) {
        float f = (t - AT[i - 1]) / (AT[i] - AT[i - 1]);
        uint32_t out = 0;
        for (int shift = 16; shift >= 0; shift -= 8) {
          float a = (C[i - 1] >> shift) & 255, b = (C[i] >> shift) & 255;
          out |= (uint32_t) (a + (b - a) * f) << shift;
        }
        return out;
      }
    }
    return C[4];
  }
  void clock12(char *out, size_t n, int h, int m) { snprintf(out, n, "%d:%02d", h % 12 ? h % 12 : 12, m); }
  const char *weather_icon() const {
    if (strcmp(condition, "sunny") == 0) return "\U000F0599";
    if (strcmp(condition, "clear-night") == 0) return "\U000F0594";
    if (strcmp(condition, "partlycloudy") == 0) return "\U000F0595";
    if (strcmp(condition, "rainy") == 0) return "\U000F0597";
    if (strcmp(condition, "pouring") == 0) return "\U000F0596";
    if (strcmp(condition, "fog") == 0) return "\U000F0591";
    if (strncmp(condition, "windy", 5) == 0) return "\U000F059D";
    if (strncmp(condition, "lightning", 9) == 0) return "\U000F0593";
    if (strncmp(condition, "snowy", 5) == 0) return "\U000F0598";
    if (strcmp(condition, "hail") == 0) return "\U000F0592";
    return "\U000F0590";
  }

  // ---------------------------------------------------------------- screens
  void draw_off() {
    glow(mode_colour(OFF), 480, 70);
    for (int i = 0; i <= 60; i++) line(135 + i * 4.5f, 218, 228, 2, 0xFFFFFF, 30);
    text("\U000F0425", 240, 110, f_icon_m, mode_colour(OFF));
    char b[40];
    if (std::isnan(room)) snprintf(b, sizeof(b), "--");
    else snprintf(b, sizeof(b), "%.1f°", room);
    text(b, 240, 214, f_large);
    text("inside", 240, 289, f_body, 0xFFFFFF, 150);
    if (!std::isnan(outside)) {
      snprintf(b, sizeof(b), "%.0f° outside", outside);
      text(b, 240, 335, f_body);
    }
    text(connected ? "Hold to turn on" : "Waiting for Home Assistant", 240, 396, f_small, mode_colour(OFF));
  }

  void draw_home() {
    if (mode == OFF) {
      draw_off();
      return;
    }
    uint32_t c = accent();
    bool warming = mode == HEAT || (mode == AUTO && target > room);
    glow(c, warming ? 480 : 0, working() ? 140 : 80);

    bool have_room = !std::isnan(room);
    float lo = have_room ? std::fmin(target, room) : target, hi = have_room ? std::fmax(target, room) : target;
    for (int i = 0; i <= 60; i++) {
      float t = t_min + (t_max - t_min) * i / 60.0f, a = 135 + i * 4.5f;
      if (have_room && t >= lo - 0.05f && t <= hi + 0.05f) {
        int opa = 255;
        if (working()) {  // light flowing from room temperature towards the target
          float along = target > room ? t - lo : hi - t;
          float w = (std::sin(along * 3.2f - now / 220.0f) + 1) / 2;
          opa = 135 + (int) (120 * w * w);
        }
        line(a, 208, 230, 5, c, opa);
      } else {
        line(a, 215, 228, 3, 0xFFFFFF, 42);
      }
    }
    line(angle_of(target), 198, 232, 17, c, 80);
    line(angle_of(target), 198, 232, 9, 0xFFFFFF);

    char b[48];
    if (have_room) {
      float a = angle_of(room) * 0.0174532925f;
      disc(240 + std::cos(a) * 192, 240 + std::sin(a) * 192, 7, 0xFFFFFF, 255, 3);
    }

    static const char *const VERB[] = {"Cooling to", "Heating to", "Keeping at", "Drying at"};
    const char *verb = boost_end ? "Boosting to" : (working() || !have_room ? VERB[mode] : "Comfortable at");
    text(verb, 240, 120, f_title, c);

    snprintf(b, sizeof(b), "%d", (int) target);
    int w = width_of(b, f_huge);
    bool half = std::fabs(target - (int) target) > 0.05f;
    int tail = half ? width_of(".5", f_mid) : width_of("°", f_mid);
    float x = 240 - (w + tail + 4) / 2.0f;
    text_left(b, x, 222, f_huge, 0xFFFFFF);
    text_left("°", x + w + 4, 190, f_mid, 0xFFFFFF);
    if (half) text_left(".5", x + w + 4, 248, f_mid, 0xFFFFFF);

    if (have_room) {
      snprintf(b, sizeof(b), "Room %.1f°", room);
      text(b, 240, 329, f_body);
    }
    b[0] = 0;
    if (boost_end) snprintf(b, sizeof(b), "%d min of boost left", minutes_left(boost_end));
    else if (timer_end) snprintf(b, sizeof(b), "Turns off in %d min", minutes_left(timer_end));
    else if (!std::isnan(humidity)) snprintf(b, sizeof(b), "Humidity %.0f%%", humidity);
    if (b[0]) text(b, 240, 364, f_small, 0xFFFFFF, 175);

    if (connected) {
      int fw = width_of(fan_name(fan), f_small);
      float fx = 240 - (30 + 8 + fw) / 2.0f;
      text_left("\U000F0210", fx, 420, f_icon_s, 0xFFFFFF);
      text_left(fan_name(fan), fx + 38, 421, f_small, 0xFFFFFF);
    } else {
      text("No Home Assistant", 240, 420, f_small, 0xFFB02E);
    }
  }

  void draw_ring(int n, const char *const *icons, const uint32_t *colours, uint32_t c, const char *name,
                 const char *value) {
    glow(c, 240, 70);
    float d = sel - sel_anim;
    if (d > n / 2.0f) d -= n;
    if (d < -n / 2.0f) d += n;
    sel_anim += std::fabs(d) < 0.1f ? d : d * 0.75f;  // two or three frames: each one is slow
    sel_anim = std::fmod(sel_anim + n, (float) n);
    if (std::fabs(sel_anim - sel) < 0.1f) sel_anim = sel;
    arc(182, 0, 360, 2, 0xFFFFFF, 30);
    float step = 360.0f / n;
    for (int i = 0; i < n; i++) {
      float a = (-90 + i * step) * 0.0174532925f, x = 240 + std::cos(a) * 182, y = 240 + std::sin(a) * 182;
      disc(x, y, 31, 0x141A20);
      text(icons[i], x, y, f_icon_s, colours ? colours[i] : 0xDDE3E8);
    }
    float a = (-90 + sel_anim * step) * 0.0174532925f, x = 240 + std::cos(a) * 182, y = 240 + std::sin(a) * 182;
    disc(x, y, 49, c, 60);
    disc(x, y, 41, c);
    text(icons[sel], x, y, f_icon_m, 0x06090C);
    text(icons[sel], 240, 180, f_icon_l, c);
    text(name, 240, 264, f_title);
    text(value, 240, 308, f_small, 0xFFFFFF, 165);
  }

  void draw_menu() {
    const char *icons[8] = {mode == OFF ? mode_icon(COOL) : mode_icon(mode), "\U000F0210", "\U000F14DE",
                            "\U000F051B", "\U000F0150", "\U000F033E", "\U000F0566", "\U000F004D"};
    static const char *const NAMES[] = {"Mode",  "Fan speed",  "Boost",     "Sleep timer",
                                        "Clock", "Child lock", "Vibration", "Back"};
    char value[40] = "";
    switch (sel) {
      case 0: snprintf(value, sizeof(value), "%s", mode_name(mode)); break;
      case 1: snprintf(value, sizeof(value), "%s", fan_name(fan)); break;
      case 2: snprintf(value, sizeof(value), "%s", boost_end ? "Press to stop" : "Full power, 20 min"); break;
      case 3:
        if (timer_end) snprintf(value, sizeof(value), "Off in %d min", minutes_left(timer_end));
        else snprintf(value, sizeof(value), "Not set");
        break;
      case 4: snprintf(value, sizeof(value), "Time and forecast"); break;
      case 5: snprintf(value, sizeof(value), "Lock the knob"); break;
      case 6: snprintf(value, sizeof(value), "%s", vibration_name(vibration)); break;
    }
    draw_ring(8, icons, nullptr, mode == OFF ? mode_colour(OFF) : accent(), NAMES[sel], value);
  }

  void draw_modes() {
    const char *icons[5];
    uint32_t colours[5];
    for (int i = 0; i < 5; i++) {
      icons[i] = mode_icon(i);
      colours[i] = mode_colour(i);
    }
    draw_ring(5, icons, colours, mode_colour(sel), mode_name(sel), sel == mode ? "Current mode" : "Press to choose");
  }

  void draw_fans() {
    uint32_t c = mode == OFF ? mode_colour(OFF) : accent();
    glow(c, 240, 40 + fan * 18);
    for (int i = 0; i < 5; i++) {
      float a = 138 + i * 54.5f;
      int opa = 255;
      if (fan == 0) opa = 60 + (int) (90 * (std::sin(now / 350.0f - i * 0.8f) + 1) / 2);
      bool on = fan == 0 || i < fan;
      arc(212, a, a + 46, 16 + i * 4, on ? c : 0xFFFFFF, on ? opa : 35);
    }
    text("\U000F0210", 240, 190, f_icon_l, 0xFFFFFF);
    text(fan_name(fan), 240, 294, f_title);
    text("Fan speed", 240, 340, f_small, 0xFFFFFF, 165);
    text("Press to finish", 240, 418, f_small, c);
  }

  void draw_timer() {
    uint32_t c = mode == OFF ? mode_colour(AUTO) : accent();
    glow(c, 240, 70);
    for (int i = 0; i < 60; i++) {
      bool on = i < timer_draft / 3;
      line(-90 + i * 6, 206, 228, 5, on ? c : 0xFFFFFF, on ? 255 : 35);
    }
    text("\U000F051B", 240, 106, f_icon_m, c);
    char b[48];
    if (timer_draft) {
      snprintf(b, sizeof(b), "%d", timer_draft);
      text(b, 240, 208, f_large);
      text("minutes", 240, 292, f_body);
      if (have_time) {
        int total = hour * 60 + minute + timer_draft;
        char t[8];
        clock12(t, sizeof(t), (total / 60) % 24, total % 60);
        snprintf(b, sizeof(b), "Turns off at %s %s", t, (total / 60) % 24 < 12 ? "am" : "pm");
        text(b, 240, 334, f_small, 0xFFFFFF, 165);
      }
    } else {
      text("Off", 240, 208, f_large);
      text("No sleep timer", 240, 300, f_body);
    }
    text(timer_draft ? "Press to start" : "Press to save", 240, 390, f_small, c);
  }

  // Clock with the next twelve hours of weather, each at its own place on the face
  void draw_idle() {
    box(0, 0, 480, 480, 0, 0x000000);  // the other screens paint their own background
    char b[40];
    if (fc_count == 0) arc(223, 0, 360, 3, 0xFFFFFF, 30);
    for (int i = 0; i < fc_count; i++) {
      float a = -90 + (fc_hour[i] % 12) * 30;
      arc(223, a + 2, a + 28, i == 0 ? 18 : 9, temp_colour(fc_temp[i]), 255 - i * 11);
      float m = (a + 15) * 0.0174532925f;
      snprintf(b, sizeof(b), "%d°", fc_temp[i]);
      text(b, 240 + std::cos(m) * 190, 240 + std::sin(m) * 190, f_small, 0xFFFFFF, i == 0 ? 255 : 145);
    }
    if (have_time) clock12(b, sizeof(b), hour, minute);
    else snprintf(b, sizeof(b), "--:--");
    text(b, 240, 200, f_large);
    static const char *const DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    if (have_time) text(DAYS[wday % 7], 240, 270, f_small, 0xFFFFFF, 150);
    if (!std::isnan(outside)) {
      snprintf(b, sizeof(b), "%.0f°", outside);
      int w = width_of(b, f_body);
      float x = 240 - (30 + 10 + w) / 2.0f;
      text_left(weather_icon(), x, 315, f_icon_s, 0xFFFFFF);
      text_left(b, x + 40, 316, f_body, 0xFFFFFF);
    }
    if (!std::isnan(room)) {
      snprintf(b, sizeof(b), "%.1f° inside", room);
      text(b, 240, 357, f_small, mode == OFF ? mode_colour(OFF) : accent());
    }
  }

  void render() {
    switch (screen) {
      case HOME: draw_home(); break;
      case MENU: draw_menu(); break;
      case MODES: draw_modes(); break;
      case FANS: draw_fans(); break;
      case TIMER: draw_timer(); break;
      case IDLE: draw_idle(); break;
    }
    bool holding = down && !swallow && now - down_at > 180;
    if (locked) {
      if (nudge_at || holding) {
        box(0, 0, 480, 480, 0, 0x000000, 250);
        text("\U000F033E", 240, 170, f_icon_l, 0xFFFFFF);
        text("Locked", 240, 270, f_title);
        text("Keep holding to unlock", 240, 320, f_small, 0xFFFFFF, 180);
      } else if (screen == HOME) {
        text("\U000F033E", 240, 70, f_icon_s, 0xFFFFFF);
      }
    }
    if (holding) {
      float f = (now - down_at) / (float) hold_time();
      if (f > 0.99f) f = 0.99f;
      arc(233, -90, -90 + 360 * f, 11, 0xFFFFFF, 255, true);
    }
    if (toast_until) {
      int w = width_of(toast, f_small) + 40;
      box(240 - w / 2, 374, w, 44, 22, 0xFFFFFF);
      text(toast, 240, 396, f_small, 0x06090C);
    }
  }

  static void draw_event(lv_event_t *e) {
    NespUI *self = static_cast<NespUI *>(lv_event_get_user_data(e));
    self->layer = lv_event_get_layer(e);
    self->render();
  }

  void create(lv_obj_t *parent) {
    obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 480);
    lv_obj_set_scrollable(obj, false);
    lv_obj_add_event_cb(obj, draw_event, LV_EVENT_DRAW_MAIN, this);
  }
};
