/**
 * 40C3 Clock - an analog watchface for the 40th Chaos Communication Congress.
 *
 * Colors and logo follow the official 40C3 styleguide:
 *   green #75B54B, neutral #DFEED5, dark #031202.
 *
 * The green 40C3 logo sits in the center; the clock ring and hands are drawn
 * on top. Updates once a minute (MINUTE_UNIT) to save battery.
 */

#include <pebble.h>

// ---------------------------------------------------------------------------
// Platform-specific logo and hand/tick sizes
// ---------------------------------------------------------------------------

#if defined(PBL_PLATFORM_BASALT)
#define LOGO_RESOURCE RESOURCE_ID_LOGO_BASALT
#define LOGO_W 107
#define LOGO_H 140
#define TICK_LEN 6
#define CARDINAL_LEN 7
#define CARDINAL_WIDTH 2
#else
#define LOGO_RESOURCE RESOURCE_ID_LOGO_EMERY
#define LOGO_W 150
#define LOGO_H 196
#define TICK_LEN 7
#define CARDINAL_LEN 9
#define CARDINAL_WIDTH 3
#endif

// Distance between the marker bases and the screen edge.
#define EDGE_INSET 4

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static Window *s_window;
static Layer *s_canvas;
static GBitmap *s_logo;

static GPath *s_hour_path;
static GPath *s_minute_path;
static GPoint s_hour_points[5];
static GPoint s_minute_points[5];

static GPathInfo s_hour_info = {
    .num_points = 5,
    .points = s_hour_points,
};

static GPathInfo s_minute_info = {
    .num_points = 5,
    .points = s_minute_points,
};

static struct tm s_time;
static bool s_have_time;

// ---------------------------------------------------------------------------
// Geometry helpers
// ---------------------------------------------------------------------------

static int get_dial_radius(GRect bounds) {
  int min_dim = bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h;
  return min_dim / 2;
}

// Intersection of the hour ray with the screen edge (inset by EDGE_INSET).
static GPoint point_on_edge(GRect bounds, GPoint center, int32_t angle) {
  int32_t s = sin_lookup(angle);
  int32_t c = cos_lookup(angle);
  int half_w = bounds.size.w / 2 - EDGE_INSET;
  int half_h = bounds.size.h / 2 - EDGE_INSET;

  int32_t t = 32767;
  if (s != 0) {
    int32_t tw = (half_w * TRIG_MAX_RATIO) / (s < 0 ? -s : s);
    if (tw < t) t = tw;
  }
  if (c != 0) {
    int32_t th = (half_h * TRIG_MAX_RATIO) / (c < 0 ? -c : c);
    if (th < t) t = th;
  }

  return GPoint(center.x + (s * t) / TRIG_MAX_RATIO,
                center.y - (c * t) / TRIG_MAX_RATIO);
}

// ---------------------------------------------------------------------------
// Static dial
// ---------------------------------------------------------------------------

static void draw_dial(GContext *ctx, GRect bounds, GPoint center) {
  for (int i = 0; i < 12; i++) {
    int32_t angle = (i * TRIG_MAX_ANGLE) / 12;
    bool cardinal = (i % 3) == 0;
    int length = cardinal ? CARDINAL_LEN : TICK_LEN;

    int32_t s = sin_lookup(angle);
    int32_t c = cos_lookup(angle);
    GPoint outer = point_on_edge(bounds, center, angle);
    GPoint inner = GPoint(outer.x - (s * length) / TRIG_MAX_RATIO,
                          outer.y + (c * length) / TRIG_MAX_RATIO);

    graphics_context_set_stroke_color(ctx,
                                       cardinal ? GColorWhite : GColorMayGreen);
    graphics_context_set_stroke_width(ctx, cardinal ? CARDINAL_WIDTH : 2);
    graphics_draw_line(ctx, inner, outer);
  }
}

// ---------------------------------------------------------------------------
// Hands
// ---------------------------------------------------------------------------

static void create_hand_paths(int radius) {
  int hour_len = radius * 58 / 100;
  int minute_len = radius * 84 / 100;
  int hour_w = 9;
  int minute_w = 7;

  int hw = hour_w / 2;
  s_hour_points[0] = GPoint(-hw, 0);
  s_hour_points[1] = GPoint(-hw, -(hour_len - 8));
  s_hour_points[2] = GPoint(0, -hour_len);
  s_hour_points[3] = GPoint(hw, -(hour_len - 8));
  s_hour_points[4] = GPoint(hw, 0);

  int mw = minute_w / 2;
  s_minute_points[0] = GPoint(-mw, 0);
  s_minute_points[1] = GPoint(-mw, -(minute_len - 8));
  s_minute_points[2] = GPoint(0, -minute_len);
  s_minute_points[3] = GPoint(mw, -(minute_len - 8));
  s_minute_points[4] = GPoint(mw, 0);

  s_hour_path = gpath_create(&s_hour_info);
  s_minute_path = gpath_create(&s_minute_info);
}

static void draw_hand(GContext *ctx, GPath *path, int32_t angle, GPoint center) {
  gpath_rotate_to(path, angle);
  gpath_move_to(path, center);

  graphics_context_set_fill_color(ctx, GColorWhite);
  gpath_draw_filled(ctx, path);

  // Thin dark outline keeps the hand readable on top of the green logo.
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_stroke_width(ctx, 1);
  gpath_draw_outline(ctx, path);
}

static void draw_hands(GContext *ctx, GPoint center) {
  int32_t minute_angle = (s_time.tm_min * TRIG_MAX_ANGLE) / 60;
  int32_t hour_angle = ((s_time.tm_hour % 12) * TRIG_MAX_ANGLE) / 12 +
                       (s_time.tm_min * TRIG_MAX_ANGLE) / (12 * 60);

  draw_hand(ctx, s_hour_path, hour_angle, center);
  draw_hand(ctx, s_minute_path, minute_angle, center);
}

static void draw_cap(GContext *ctx, GPoint center, int radius) {
  int cap_r = radius / 19;
  if (cap_r < 4) cap_r = 4;

  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_circle(ctx, center, cap_r);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, center, cap_r > 4 ? 2 : 1);
}

// ---------------------------------------------------------------------------
// Canvas
// ---------------------------------------------------------------------------

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);

  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  GPoint center = GPoint(bounds.size.w / 2, bounds.size.h / 2);
  int radius = get_dial_radius(bounds);

  draw_dial(ctx, bounds, center);

  GRect logo_rect = GRect(center.x - LOGO_W / 2, center.y - LOGO_H / 2,
                          LOGO_W, LOGO_H);
  if (s_logo) {
    graphics_draw_bitmap_in_rect(ctx, s_logo, logo_rect);
  }

  if (s_have_time) {
    draw_hands(ctx, center);
  }
  draw_cap(ctx, center, radius);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  s_time = *tick_time;
  s_have_time = true;
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  window_set_background_color(window, GColorBlack);

  s_logo = gbitmap_create_with_resource(LOGO_RESOURCE);

  create_hand_paths(get_dial_radius(bounds));

  s_canvas = layer_create(bounds);
  layer_set_update_proc(s_canvas, canvas_update_proc);
  layer_add_child(window_layer, s_canvas);

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (t) {
    s_time = *t;
    s_have_time = true;
  }

  layer_mark_dirty(s_canvas);
}

static void main_window_unload(Window *window) {
  if (s_hour_path) {
    gpath_destroy(s_hour_path);
    s_hour_path = NULL;
  }
  if (s_minute_path) {
    gpath_destroy(s_minute_path);
    s_minute_path = NULL;
  }
  if (s_logo) {
    gbitmap_destroy(s_logo);
    s_logo = NULL;
  }
  if (s_canvas) {
    layer_destroy(s_canvas);
    s_canvas = NULL;
  }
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
