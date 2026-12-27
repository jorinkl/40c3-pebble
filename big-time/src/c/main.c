/**
 * Big Time - a large-digit digital watchface for Pebble Time 2 (emery)
 * and Pebble Time (basalt).
 *
 * Time is drawn with seven-segment style digits, with the date underneath.
 * Updates once a minute (MINUTE_UNIT) to save battery.
 */

#include <pebble.h>

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

#if defined(PBL_PLATFORM_BASALT)
// Pebble Time: 144x168
#define DIGIT_W 24
#define DIGIT_H 42
#define THICK 6
#define GAP 5
#define COLON_W THICK
#define TIME_TOP 46
#define RULE_GAP 12
#define RULE_W 48
#define RULE_H 2
#define DATE_TOP (TIME_TOP + DIGIT_H + 20)
#define DATE_H 20
#define DATE_FONT_KEY FONT_KEY_GOTHIC_14_BOLD
#define AMPM_TOP 6
#define AMPM_W 40
#define AMPM_H 20
#define AMPM_FONT_KEY FONT_KEY_GOTHIC_14_BOLD
#else
// Pebble Time 2: 200x228
#define DIGIT_W 34
#define DIGIT_H 58
#define THICK 8
#define GAP 6
#define COLON_W THICK
#define TIME_TOP 64
#define RULE_GAP 14
#define RULE_W 64
#define RULE_H 3
#define DATE_TOP (TIME_TOP + DIGIT_H + 25)
#define DATE_H 26
#define DATE_FONT_KEY FONT_KEY_GOTHIC_18_BOLD
#define AMPM_TOP 12
#define AMPM_W 44
#define AMPM_H 20
#define AMPM_FONT_KEY FONT_KEY_GOTHIC_14_BOLD
#endif

// Segment bits
#define SEG_A (1 << 0)
#define SEG_B (1 << 1)
#define SEG_C (1 << 2)
#define SEG_D (1 << 3)
#define SEG_E (1 << 4)
#define SEG_F (1 << 5)
#define SEG_G (1 << 6)

static const uint8_t s_segments[10] = {
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,          // 0
    SEG_B | SEG_C,                                          // 1
    SEG_A | SEG_B | SEG_G | SEG_E | SEG_D,                  // 2
    SEG_A | SEG_B | SEG_G | SEG_C | SEG_D,                  // 3
    SEG_F | SEG_G | SEG_B | SEG_C,                          // 4
    SEG_A | SEG_F | SEG_G | SEG_C | SEG_D,                  // 5
    SEG_A | SEG_F | SEG_G | SEG_E | SEG_C | SEG_D,          // 6
    SEG_A | SEG_B | SEG_C,                                  // 7
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,  // 8
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G,          // 9
};

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static Window *s_window;
static Layer *s_time_layer;
static TextLayer *s_date_layer;
static TextLayer *s_ampm_layer;

static struct tm s_time;
static bool s_have_time;

// ---------------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------------

static void draw_hseg(GContext *ctx, int x, int y, int w) {
  graphics_fill_rect(ctx, GRect(x, y, w, THICK), THICK / 2, GCornersAll);
}

static void draw_vseg(GContext *ctx, int x, int y, int h) {
  graphics_fill_rect(ctx, GRect(x, y, THICK, h), THICK / 2, GCornersAll);
}

static void draw_digit(GContext *ctx, int value, int x, int y) {
  if (value < 0 || value > 9) {
    return;
  }

  uint8_t mask = s_segments[value];
  int mid = y + DIGIT_H / 2;
  int bar_x = x + THICK / 2;
  int bar_w = DIGIT_W - THICK;
  int top = y + THICK / 2;
  int vseg_h = DIGIT_H / 2;

  if (mask & SEG_A) draw_hseg(ctx, bar_x, y, bar_w);
  if (mask & SEG_G) draw_hseg(ctx, bar_x, mid - THICK / 2, bar_w);
  if (mask & SEG_D) draw_hseg(ctx, bar_x, y + DIGIT_H - THICK, bar_w);

  if (mask & SEG_F) draw_vseg(ctx, x, top, vseg_h);
  if (mask & SEG_E) draw_vseg(ctx, x, mid - THICK / 2, vseg_h);
  if (mask & SEG_B) draw_vseg(ctx, x + DIGIT_W - THICK, top, vseg_h);
  if (mask & SEG_C) draw_vseg(ctx, x + DIGIT_W - THICK, mid - THICK / 2, vseg_h);
}

static void draw_colon(GContext *ctx, int x, int y) {
  int cx = x + COLON_W / 2;
  int r = THICK / 2;

  graphics_context_set_fill_color(ctx, GColorVividCerulean);
  graphics_fill_circle(ctx, GPoint(cx, y + DIGIT_H * 3 / 10), r);
  graphics_fill_circle(ctx, GPoint(cx, y + DIGIT_H * 7 / 10), r);
}

// ---------------------------------------------------------------------------
// Time layer
// ---------------------------------------------------------------------------

static void time_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);

  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  if (!s_have_time) {
    return;
  }

  bool is_24h = clock_is_24h_style();
  int hour = s_time.tm_hour;

  if (!is_24h) {
    hour %= 12;
    if (hour == 0) {
      hour = 12;
    }
  }

  bool show_tens = is_24h || hour >= 10;
  int digits = show_tens ? 4 : 3;
  int total_w = digits * DIGIT_W + digits * GAP + COLON_W;
  int x = (bounds.size.w - total_w) / 2;

  graphics_context_set_fill_color(ctx, GColorWhite);

  if (show_tens) {
    draw_digit(ctx, hour / 10, x, TIME_TOP);
    x += DIGIT_W + GAP;
  }
  draw_digit(ctx, hour % 10, x, TIME_TOP);
  x += DIGIT_W + GAP;

  draw_colon(ctx, x, TIME_TOP);
  x += COLON_W + GAP;

  graphics_context_set_fill_color(ctx, GColorWhite);
  draw_digit(ctx, s_time.tm_min / 10, x, TIME_TOP);
  x += DIGIT_W + GAP;
  draw_digit(ctx, s_time.tm_min % 10, x, TIME_TOP);

  // Accent rule between the time and the date
  graphics_context_set_fill_color(ctx, GColorVividCerulean);
  graphics_fill_rect(ctx,
                     GRect(bounds.size.w / 2 - RULE_W / 2,
                           TIME_TOP + DIGIT_H + RULE_GAP, RULE_W, RULE_H),
                     1, GCornersAll);
}

// ---------------------------------------------------------------------------
// Date + AM/PM
// ---------------------------------------------------------------------------

static void update_labels(void) {
  if (!s_have_time) {
    return;
  }

  static char date_buf[24];
  strftime(date_buf, sizeof(date_buf), "%a %d %b", &s_time);
  for (char *c = date_buf; *c; c++) {
    if (*c >= 'a' && *c <= 'z') {
      *c -= ('a' - 'A');
    }
  }
  text_layer_set_text(s_date_layer, date_buf);

  if (clock_is_24h_style()) {
    text_layer_set_text(s_ampm_layer, "");
  } else {
    text_layer_set_text(s_ampm_layer, s_time.tm_hour >= 12 ? "PM" : "AM");
  }
}

static void refresh(void) {
  if (s_time_layer) {
    layer_mark_dirty(s_time_layer);
  }
  update_labels();
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  s_time = *tick_time;
  s_have_time = true;
  refresh();
}

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  window_set_background_color(window, GColorBlack);

  s_time_layer = layer_create(bounds);
  layer_set_update_proc(s_time_layer, time_update_proc);
  layer_add_child(window_layer, s_time_layer);

  s_date_layer = text_layer_create(
      GRect(0, DATE_TOP, bounds.size.w, DATE_H));
  text_layer_set_background_color(s_date_layer, GColorClear);
  text_layer_set_text_color(s_date_layer, GColorLightGray);
  text_layer_set_font(s_date_layer,
                      fonts_get_system_font(DATE_FONT_KEY));
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  layer_add_child(window_layer, text_layer_get_layer(s_date_layer));

  s_ampm_layer = text_layer_create(
      GRect(bounds.size.w - AMPM_W - 8, AMPM_TOP, AMPM_W, AMPM_H));
  text_layer_set_background_color(s_ampm_layer, GColorClear);
  text_layer_set_text_color(s_ampm_layer, GColorVividCerulean);
  text_layer_set_font(s_ampm_layer,
                      fonts_get_system_font(AMPM_FONT_KEY));
  text_layer_set_text_alignment(s_ampm_layer, GTextAlignmentRight);
  layer_add_child(window_layer, text_layer_get_layer(s_ampm_layer));

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (t) {
    s_time = *t;
    s_have_time = true;
  }

  refresh();
}

static void main_window_unload(Window *window) {
  text_layer_destroy(s_ampm_layer);
  text_layer_destroy(s_date_layer);
  layer_destroy(s_time_layer);

  s_ampm_layer = NULL;
  s_date_layer = NULL;
  s_time_layer = NULL;
}

// ---------------------------------------------------------------------------
// App lifecycle
// ---------------------------------------------------------------------------

static void init(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
      .load = main_window_load,
      .unload = main_window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
  s_window = NULL;
}

int main(void) {
  init();
  app_event_loop();
  deinit();
  return 0;
}
