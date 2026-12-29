// Mario Time for PBT2 — emery (200x228) reference design; every screen
// variant gets a static, hand-tuned layout (see s_variants).
// Recreated from the Mario Time Watchface screenshots and documentation.
// Original concept: Denis Dzyubenko; color mod: Alexey Avdyukhin (GPLv2+).

#include <pebble.h>

#define BLOCK_SIZE 70
#define MARIO_SIZE 67

#define ANIM_TICK_MS 30
#define ANIM_TOTAL_MS 420
#define BLOCK_DELAY_MS 70
#define BLOCK_UP_DY -48
#define DIGIT_UP_DY -40
#define DIGIT_DOWN_DY 61
#define JUMP_HEIGHT 54

#define WEATHER_MAX_AGE (60 * 60 * 3)
#define WEATHER_UPDATE_INTERVAL (60 * 60)

#define PERSIST_SHOW_NO_PHONE 0
#define PERSIST_SHOW_BATTERY 1
#define PERSIST_SHOW_PHONE_BATTERY 2
#define PERSIST_SHOW_WEATHER 3
#define PERSIST_VIBE 4
#define PERSIST_VIBE_HOUR 5
#define PERSIST_BACKGROUND 6
#define PERSIST_CHARACTER 7

#define PERSIST_WEATHER_LAST_UPDATE 9
#define PERSIST_WEATHER_ICON_ID 10
#define PERSIST_WEATHER_TEMPERATURE 11
#define PERSIST_TEMP_UNITS 12
#define PERSIST_RANDOM_CHARACTER 13
#define PERSIST_RANDOM_SEED 14

// Number of selectable characters (Mario, Luigi, Bowser, Peach, Toad,
// Yoshi, Wario); used for the random-character mode, which rerolls on
// every background change. Keep in sync with the config page dropdown.
#define CHARACTER_COUNT 7

// Random-character mode strongly prefers a different character on each
// reroll, while still allowing the same one to come up again.
#define RANDOM_CHAR_CHANGE_PERCENT 85

// Static per-variant layout: every screen resolution gets hand-tuned values
// instead of proportional scaling. Proportional scaling distorted the pixel
// art (fractionally scaled blocks looked incomplete) and left the character
// floating on round/small screens. Small screens use pre-scaled sprite/font
// tiers (_144 = 0.7x, _180 = 0.8x); emery/gabbro draw the 1:1 art.
#define REF_W 200
#define REF_H 228

typedef struct {
  int block_size;   // one time block (square)
  int digit_px;     // digit font size for this tier
  int one_fix;      // kerning correction for the narrow "1" glyph
  int block_x;
  int block_y;
  int mario_x;
  int mario_size;       // sprite tier size for this resolution (see s_variants)
  int mario_ground_y;
  int bg_x;             // background bitmap anchor (see s_variants)
  int bg_y;
  int date_x;
  int bat_y;         // watch battery symbol y (mid-edge on round screens)
  int digit_dx;     // horizontal offset of the digits inside the block row
  int digit_y;      // vertical offset of the digits inside the time layer
  int digit_gap1;   // hour tens -> hour ones
  int digit_gap2;   // hour ones -> minute tens
  int digit_gap3;   // minute tens -> minute ones
  int block_up_dy;
  int digit_up_dy;
  int digit_down_dy;
  int jump_height;
} Layout;

typedef struct {
  int w, h;
  int block_size, mario_size, digit_px;  // sprite tier sizes for this resolution
  int bg_x, bg_y;              // background bitmap anchor (drawn 1:1, clipped)
  int block_x, block_y;        // two-block time row
  int mario_x, mario_ground_y; // character placement
  int date_x;                  // date side inset (non-round screens)
  int digit_dx, digit_y;
  int digit_gap1, digit_gap2, digit_gap3;
  int block_up_dy, digit_up_dy, digit_down_dy, jump_height;
} VariantLayout;

// graphics_draw_bitmap_in_rect does NOT scale: it blits the bitmap 1:1 and
// clips to the destination rect — a negative anchor would simply clip the
// ground away. Therefore every resolution uses an exactly-sized background
// bitmap (bg_*_144 / bg_*_180, pre-resized with nearest neighbour); bg_x/bg_y
// stay 0 except for gabbro, whose 260px screen centers the 200x228 art and
// fills the margins with sky. mario_ground_y places the character's feet
// 6 px below the top of the ground-brick row (emery convention).
static const VariantLayout s_variants[] = {
  // 144x168 — aplite, basalt, diorite, flint: exact-size bg (_144),
  // sprites at 0.7x tier (block 49, char 47, digits 24).
  { 144, 168,  49, 47, 24,   0,   0,  23, 24,   48, 111, 27,  3,  7, 20, 29, 20, -34, -28, 43, 38 },
  // 180x180 — chalk (round): exact-size bg (_180), sprites at 0.8x tier
  // (block 56, char 54, digits 27); block row at y=34 keeps the top corners
  // inside the circular mask.
  { 180, 180,  56, 54, 27,   0,   0,  34, 34,   63, 115,  0,  3,  9, 23, 34, 23, -30, -26, 39, 34 },
  // 200x228 — emery (reference design; identical to the original values)
  { 200, 228,  70, 67, 34,   0,   0,  31, 34,   64, 145, 38,  0, 19, 29, 42, 29, -48, -40, 61, 54 },
  // 260x260 — gabbro (round): bg centered horizontally, bottom-aligned;
  // the leftover margins are filled with sky. Sprites stay 1:1.
  { 260, 260,  70, 67, 34,  30,  32,  60, 60,   96, 177,  0,  0, 19, 29, 42, 29, -55, -46, 70, 62 },
};

static Layout s_lay;
static int s_screen_h = 0;    // screen height; selects the bg resource variant
static bool s_round_screen;  // square bounds => circular mask (chalk, gabbro)
static bool s_compact_date;  // narrow/round screens: short date without weekday

static void compute_layout(int w, int h) {
  s_screen_h = h;
  s_round_screen = (w == h);
  s_compact_date = (w == h) || (w < REF_W);
  s_lay.bat_y = s_round_screen ? (h - 13) / 2 : 7;

  const VariantLayout *v = NULL;
  for (unsigned i = 0; i < sizeof(s_variants) / sizeof(s_variants[0]); i++) {
    if (s_variants[i].w == w && s_variants[i].h == h) { v = &s_variants[i]; break; }
  }
  if (!v) {
    // Unknown resolution: scale the emery reference proportionally.
    int sx = w * 256 / REF_W;
    int sy = h * 256 / REF_H;
    const VariantLayout *e = &s_variants[2];
    s_lay.block_size = (BLOCK_SIZE * sx) >> 8;
    s_lay.mario_size = (MARIO_SIZE * sy) >> 8;
    s_lay.digit_px = (34 * sy) >> 8;
    s_lay.one_fix = (s_lay.digit_px * 3 + 17) / 34;
    s_lay.block_x = (e->block_x * sx) >> 8;
    s_lay.block_y = (e->block_y * sy) >> 8;
    s_lay.mario_x = (e->mario_x * sx) >> 8;
    s_lay.mario_ground_y = h - s_lay.mario_size -
        (((REF_H - e->mario_ground_y - MARIO_SIZE) * sy) >> 8);
    s_lay.bg_x = (w > REF_W) ? (w - REF_W) / 2 : 0;
    s_lay.bg_y = h - REF_H;
    s_lay.date_x = (e->date_x * sx) >> 8;
    s_lay.digit_dx = (e->digit_dx * sx) >> 8;
    s_lay.digit_y = (e->digit_y * sy) >> 8;
    s_lay.digit_gap1 = (e->digit_gap1 * sx) >> 8;
    s_lay.digit_gap2 = (e->digit_gap2 * sx) >> 8;
    s_lay.digit_gap3 = (e->digit_gap3 * sx) >> 8;
    s_lay.block_up_dy = (e->block_up_dy * sy) >> 8;
    s_lay.digit_up_dy = (e->digit_up_dy * sy) >> 8;
    s_lay.digit_down_dy = (e->digit_down_dy * sy) >> 8;
    s_lay.jump_height = (e->jump_height * sy) >> 8;
    return;
  }
  s_lay.block_size = v->block_size;
  s_lay.mario_size = v->mario_size;
  s_lay.digit_px = v->digit_px;
  s_lay.one_fix = (v->digit_px * 3 + 17) / 34;
  s_lay.block_x = v->block_x;
  s_lay.block_y = v->block_y;
  s_lay.mario_x = v->mario_x;
  s_lay.mario_ground_y = v->mario_ground_y;
  s_lay.bg_x = v->bg_x;
  s_lay.bg_y = v->bg_y;
  s_lay.date_x = v->date_x;
  s_lay.digit_dx = v->digit_dx;
  s_lay.digit_y = v->digit_y;
  s_lay.digit_gap1 = v->digit_gap1;
  s_lay.digit_gap2 = v->digit_gap2;
  s_lay.digit_gap3 = v->digit_gap3;
  s_lay.block_up_dy = v->block_up_dy;
  s_lay.digit_up_dy = v->digit_up_dy;
  s_lay.digit_down_dy = v->digit_down_dy;
  s_lay.jump_height = v->jump_height;
}

typedef enum {
  ANIM_IDLE = 0,
  ANIM_RISE,
  ANIM_FALL,
} AnimPhase;

static const char digits[10][15] = {
  {1,1,1,1,0,1,1,0,1,1,0,1,1,1,1}, {0,0,1,0,0,1,0,0,1,0,0,1,0,0,1},
  {1,1,1,0,0,1,1,1,1,1,0,0,1,1,1}, {1,1,1,0,0,1,1,1,1,0,0,1,1,1,1},
  {1,0,1,1,0,1,1,1,1,0,0,1,0,0,1}, {1,1,1,1,0,0,1,1,1,0,0,1,1,1,1},
  {1,1,1,1,0,0,1,1,1,1,0,1,1,1,1}, {1,1,1,0,0,1,0,0,1,0,0,1,0,0,1},
  {1,1,1,1,0,1,1,1,1,1,0,1,1,1,1}, {1,1,1,1,0,1,1,1,1,0,0,1,1,1,1}
};

static Window *s_window;
static Layer *s_bg_layer;
static Layer *s_top_layer;
static Layer *s_left_layer;
static Layer *s_blocks_layer;
static Layer *s_time_layer;
static Layer *s_mario_layer;

static GFont s_digit_font;
static GFont s_small_font;

static GBitmap *s_bg_bmp;
static GColor s_bg_sky = GColorBlack;  // fill color for bg margins
static GBitmap *s_block_bmp;
static GBitmap *s_mario_normal_bmp;
static GBitmap *s_mario_jump_bmp;
static GBitmap *s_watch_battery_bmp;
static GBitmap *s_charging_bmp;
static GBitmap *s_no_phone_bmp;
static GBitmap *s_phone_battery_bmp;
static GBitmap *s_phone_battery_unknown_bmp;
static GBitmap *s_weather_bmp;

static char s_hour_text[3] = "00";
static char s_minute_text[3] = "00";
static char s_date_text[16] = "";
static char s_pending_hour[3] = "00";
static char s_pending_minute[3] = "00";

static AnimPhase s_phase = ANIM_IDLE;
static int s_anim_ms = 0;
static AppTimer *s_anim_timer = NULL;
static int s_block_dy = 0;
static int s_digit_dy = 0;
static int s_mario_dy = 0;
static bool s_mario_airborne = false;

static int s_battery_percent = 100;
static bool s_charging = false;
static bool s_phone_connected = true;
static int s_phone_battery_level = -1;
static int s_background_hour = -1;

static bool s_show_no_phone = true;
static bool s_show_battery = true;
static bool s_show_phone_battery = false;
static bool s_show_weather = true;
static bool s_vibe = false;
static bool s_vibe_hour = false;
static int s_background_mode = 0;   // 0=auto, 1=day, 2=night, 3=underground, 4=castle
static int s_character = 0;         // index into s_characters
static bool s_random_character = false;
static uint32_t s_rng_state = 0;    // xorshift32 state, persisted across restarts
static uint32_t s_bg_last_res = 0;  // last background resource id, for change detection
static bool s_bg_first_load = true;

static int s_weather_icon_id = -1;
static int s_weather_temperature = -100;
static time_t s_weather_last_update = 0;

static int ease_out(int t) {
  return 100 - (100 - t) * (100 - t) / 100;
}

static int ease_in(int t) {
  return t * t / 100;
}

static void to_upcase(char *str) {
  while (*str) {
    if (*str >= 'a' && *str <= 'z') *str -= 'a' - 'A';
    str++;
  }
}

static void request_phone_data(void);

static void request_phone_data_timer(void *data) {
  (void)data;
  request_phone_data();
}

static void request_phone_data(void) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_uint8(iter, MESSAGE_KEY_hello, 1);
  app_message_outbox_send();
}

// Resources with a downscaled tier variant (_144 / _180) are mapped here;
// res_for_screen() picks the tier matching the screen height. Sprites and the
// digit font are pre-scaled assets because graphics_draw_bitmap_in_rect never
// scales — smaller screens get smaller art instead of oversized art.
typedef struct {
  uint32_t base, h168, h180;
} ResMap;
static const ResMap s_res_map[] = {
  { RESOURCE_ID_IMAGE_BG_DAY, RESOURCE_ID_IMAGE_BG_DAY_144, RESOURCE_ID_IMAGE_BG_DAY_180 },
  { RESOURCE_ID_IMAGE_BG_NIGHT, RESOURCE_ID_IMAGE_BG_NIGHT_144, RESOURCE_ID_IMAGE_BG_NIGHT_180 },
  { RESOURCE_ID_IMAGE_BG_UNDERGROUND, RESOURCE_ID_IMAGE_BG_UNDERGROUND_144, RESOURCE_ID_IMAGE_BG_UNDERGROUND_180 },
  { RESOURCE_ID_IMAGE_BG_CASTLE, RESOURCE_ID_IMAGE_BG_CASTLE_144, RESOURCE_ID_IMAGE_BG_CASTLE_180 },
  { RESOURCE_ID_IMAGE_BLOCK, RESOURCE_ID_IMAGE_BLOCK_144, RESOURCE_ID_IMAGE_BLOCK_180 },
  { RESOURCE_ID_IMAGE_MARIO_NORMAL, RESOURCE_ID_IMAGE_MARIO_NORMAL_144, RESOURCE_ID_IMAGE_MARIO_NORMAL_180 },
  { RESOURCE_ID_IMAGE_MARIO_JUMP, RESOURCE_ID_IMAGE_MARIO_JUMP_144, RESOURCE_ID_IMAGE_MARIO_JUMP_180 },
  { RESOURCE_ID_IMAGE_LUIGI_NORMAL, RESOURCE_ID_IMAGE_LUIGI_NORMAL_144, RESOURCE_ID_IMAGE_LUIGI_NORMAL_180 },
  { RESOURCE_ID_IMAGE_LUIGI_JUMP, RESOURCE_ID_IMAGE_LUIGI_JUMP_144, RESOURCE_ID_IMAGE_LUIGI_JUMP_180 },
  { RESOURCE_ID_IMAGE_BOWSER_NORMAL, RESOURCE_ID_IMAGE_BOWSER_NORMAL_144, RESOURCE_ID_IMAGE_BOWSER_NORMAL_180 },
  { RESOURCE_ID_IMAGE_BOWSER_JUMP, RESOURCE_ID_IMAGE_BOWSER_JUMP_144, RESOURCE_ID_IMAGE_BOWSER_JUMP_180 },
  { RESOURCE_ID_IMAGE_PEACH_NORMAL, RESOURCE_ID_IMAGE_PEACH_NORMAL_144, RESOURCE_ID_IMAGE_PEACH_NORMAL_180 },
  { RESOURCE_ID_IMAGE_PEACH_JUMP, RESOURCE_ID_IMAGE_PEACH_JUMP_144, RESOURCE_ID_IMAGE_PEACH_JUMP_180 },
  { RESOURCE_ID_IMAGE_TOAD_NORMAL, RESOURCE_ID_IMAGE_TOAD_NORMAL_144, RESOURCE_ID_IMAGE_TOAD_NORMAL_180 },
  { RESOURCE_ID_IMAGE_TOAD_JUMP, RESOURCE_ID_IMAGE_TOAD_JUMP_144, RESOURCE_ID_IMAGE_TOAD_JUMP_180 },
  { RESOURCE_ID_IMAGE_YOSHI_NORMAL, RESOURCE_ID_IMAGE_YOSHI_NORMAL_144, RESOURCE_ID_IMAGE_YOSHI_NORMAL_180 },
  { RESOURCE_ID_IMAGE_YOSHI_JUMP, RESOURCE_ID_IMAGE_YOSHI_JUMP_144, RESOURCE_ID_IMAGE_YOSHI_JUMP_180 },
  { RESOURCE_ID_IMAGE_WARIO_NORMAL, RESOURCE_ID_IMAGE_WARIO_NORMAL_144, RESOURCE_ID_IMAGE_WARIO_NORMAL_180 },
  { RESOURCE_ID_IMAGE_WARIO_JUMP, RESOURCE_ID_IMAGE_WARIO_JUMP_144, RESOURCE_ID_IMAGE_WARIO_JUMP_180 },
  { RESOURCE_ID_FONT_DIGITS_34, RESOURCE_ID_FONT_DIGITS_24, RESOURCE_ID_FONT_DIGITS_27 },
};

static uint32_t res_for_screen(uint32_t id) {
  for (unsigned i = 0; i < sizeof(s_res_map) / sizeof(s_res_map[0]); i++) {
    if (s_res_map[i].base == id) {
      if (s_screen_h == 168) return s_res_map[i].h168;
      if (s_screen_h == 180) return s_res_map[i].h180;
      break;
    }
  }
  return id;
}

// Returns true when the visible background actually changed (first load
// counts as "no change"), so the random-character mode can reroll exactly
// on background switches.
static bool load_background(void) {
  uint32_t id = RESOURCE_ID_IMAGE_BG_DAY;
  int hour = s_background_mode;
  if (hour == 0) {
    time_t now = time(NULL);
    hour = localtime(&now)->tm_hour;
    if (hour == s_background_hour) return false;
    s_background_hour = hour;
    if (hour < 4) id = RESOURCE_ID_IMAGE_BG_UNDERGROUND;
    else if (hour < 8) id = RESOURCE_ID_IMAGE_BG_CASTLE;
    else if (hour >= 20) id = RESOURCE_ID_IMAGE_BG_NIGHT;
  } else {
    s_background_hour = -1;
    switch (s_background_mode) {
      case 2: id = RESOURCE_ID_IMAGE_BG_NIGHT; break;
      case 3: id = RESOURCE_ID_IMAGE_BG_UNDERGROUND; break;
      case 4: id = RESOURCE_ID_IMAGE_BG_CASTLE; break;
      default: break;
    }
  }
  bool changed = !s_bg_first_load && (id != s_bg_last_res);
  s_bg_first_load = false;
  s_bg_last_res = id;
  s_bg_sky = (id == RESOURCE_ID_IMAGE_BG_DAY)
      ? GColorFromRGB(29, 114, 252) : GColorBlack;
  id = res_for_screen(id);  // swap in the tier variant for this screen
  if (s_bg_bmp) gbitmap_destroy(s_bg_bmp);
  s_bg_bmp = gbitmap_create_with_resource(id);
  APP_LOG(APP_LOG_LEVEL_INFO, "bg: mode=%d hour=%d res=%u bmp=%s changed=%d",
          s_background_mode, hour, (unsigned)id, s_bg_bmp ? "ok" : "NULL", changed);
  layer_mark_dirty(s_bg_layer);
  return changed;
}

// Character sprite pairs in config-dropdown order. Base IDs are mapped to
// the pre-scaled tier for the current resolution by res_for_screen().
typedef struct {
  uint32_t normal, jump;
} CharacterResources;
static const CharacterResources s_characters[CHARACTER_COUNT] = {
#ifdef PBL_BW
  // B/W displays map every colour but white to black. Yoshi, Toad and Peach
  // need a visible border there; their _BW twins carry a white silhouette
  // border (tools/make_bw_outline.py). The other characters read well
  // without one and keep the shared colour sprites.
  { RESOURCE_ID_IMAGE_MARIO_NORMAL, RESOURCE_ID_IMAGE_MARIO_JUMP },
  { RESOURCE_ID_IMAGE_LUIGI_NORMAL, RESOURCE_ID_IMAGE_LUIGI_JUMP },
  { RESOURCE_ID_IMAGE_BOWSER_NORMAL, RESOURCE_ID_IMAGE_BOWSER_JUMP },
  { RESOURCE_ID_IMAGE_PEACH_NORMAL_BW, RESOURCE_ID_IMAGE_PEACH_JUMP_BW },
  { RESOURCE_ID_IMAGE_TOAD_NORMAL_BW, RESOURCE_ID_IMAGE_TOAD_JUMP_BW },
  { RESOURCE_ID_IMAGE_YOSHI_NORMAL_BW, RESOURCE_ID_IMAGE_YOSHI_JUMP_BW },
  { RESOURCE_ID_IMAGE_WARIO_NORMAL, RESOURCE_ID_IMAGE_WARIO_JUMP },
#else
  { RESOURCE_ID_IMAGE_MARIO_NORMAL, RESOURCE_ID_IMAGE_MARIO_JUMP },
  { RESOURCE_ID_IMAGE_LUIGI_NORMAL, RESOURCE_ID_IMAGE_LUIGI_JUMP },
  { RESOURCE_ID_IMAGE_BOWSER_NORMAL, RESOURCE_ID_IMAGE_BOWSER_JUMP },
  { RESOURCE_ID_IMAGE_PEACH_NORMAL, RESOURCE_ID_IMAGE_PEACH_JUMP },
  { RESOURCE_ID_IMAGE_TOAD_NORMAL, RESOURCE_ID_IMAGE_TOAD_JUMP },
  { RESOURCE_ID_IMAGE_YOSHI_NORMAL, RESOURCE_ID_IMAGE_YOSHI_JUMP },
  { RESOURCE_ID_IMAGE_WARIO_NORMAL, RESOURCE_ID_IMAGE_WARIO_JUMP },
#endif
};

static void load_character(void) {
  if (s_mario_normal_bmp) gbitmap_destroy(s_mario_normal_bmp);
  if (s_mario_jump_bmp) gbitmap_destroy(s_mario_jump_bmp);
  int idx = (s_character >= 0 && s_character < CHARACTER_COUNT) ? s_character : 0;
  s_mario_normal_bmp = gbitmap_create_with_resource(res_for_screen(s_characters[idx].normal));
  s_mario_jump_bmp = gbitmap_create_with_resource(res_for_screen(s_characters[idx].jump));
  APP_LOG(APP_LOG_LEVEL_INFO, "char: mode=%d normal=%s jump=%s",
          s_character, s_mario_normal_bmp ? "ok" : "NULL", s_mario_jump_bmp ? "ok" : "NULL");
  layer_mark_dirty(s_mario_layer);
}

static uint32_t next_random_u32(void) {
  if (s_rng_state == 0) {
    // Mix clock, persisted state and battery charge so app starts that are
    // only seconds apart do not produce the same first draw.
    uint32_t seed = (uint32_t)time(NULL);
    if (persist_exists(PERSIST_RANDOM_SEED)) {
      seed ^= (uint32_t)persist_read_int(PERSIST_RANDOM_SEED) * 2654435761u;
    }
    seed ^= (uint32_t)battery_state_service_peek().charge_percent << 16;
    s_rng_state = seed ? seed : 0x9e3779b9u;
  }
  s_rng_state ^= s_rng_state << 13;
  s_rng_state ^= s_rng_state >> 17;
  s_rng_state ^= s_rng_state << 5;
  return s_rng_state;
}

// Pick a character for random mode: 85% of rerolls force a different one
// (uniform over the other 6), 15% roll freely over all 7. Repeats stay
// possible (~2% overall) while the chance of a change rises to ~98%.
static int pick_random_character(void) {
  int current = (s_character >= 0 && s_character < CHARACTER_COUNT) ? s_character : 0;
  int next;
  if ((next_random_u32() % 100) < RANDOM_CHAR_CHANGE_PERCENT) {
    int offset = 1 + (int)(next_random_u32() % (CHARACTER_COUNT - 1));
    next = (current + offset) % CHARACTER_COUNT;
  } else {
    next = (int)(next_random_u32() % CHARACTER_COUNT);
  }
  persist_write_int(PERSIST_RANDOM_SEED, (int)s_rng_state);
  return next;
}

static void load_weather_icon(void) {
  if (time(NULL) - s_weather_last_update > WEATHER_MAX_AGE && s_weather_icon_id >= 0) {
    s_weather_icon_id = -1;
    s_weather_temperature = -100;
  }
  if (s_weather_bmp) gbitmap_destroy(s_weather_bmp);
  int icon_id = s_weather_icon_id;
  time_t now = time(NULL);
  int hour = localtime(&now)->tm_hour;
  bool is_night = (hour < 6 || hour >= 20);
  if (is_night && (icon_id == 1 || icon_id == 2 || icon_id == 10)) icon_id += 100;

  uint32_t id = RESOURCE_ID_IMAGE_WEATHER_UNKNOWN;
  switch (icon_id) {
    case 1: id = RESOURCE_ID_IMAGE_WEATHER_CLEAR_SKY_DAY; break;
    case 101: id = RESOURCE_ID_IMAGE_WEATHER_CLEAR_SKY_NIGHT; break;
    case 2: id = RESOURCE_ID_IMAGE_WEATHER_FEW_CLOUDS_DAY; break;
    case 102: id = RESOURCE_ID_IMAGE_WEATHER_FEW_CLOUDS_NIGHT; break;
    case 3: case 103: id = RESOURCE_ID_IMAGE_WEATHER_SCATTERED_CLOUDS; break;
    case 4: case 104: id = RESOURCE_ID_IMAGE_WEATHER_BROKEN_CLOUDS; break;
    case 9: case 109: id = RESOURCE_ID_IMAGE_WEATHER_SHOWER_RAIN; break;
    case 10: id = RESOURCE_ID_IMAGE_WEATHER_RAIN_DAY; break;
    case 110: id = RESOURCE_ID_IMAGE_WEATHER_RAIN_NIGHT; break;
    case 11: case 111: id = RESOURCE_ID_IMAGE_WEATHER_THUNDERSTORM; break;
    case 13: case 113: id = RESOURCE_ID_IMAGE_WEATHER_SNOW; break;
    case 50: case 150: id = RESOURCE_ID_IMAGE_WEATHER_MIST; break;
    default: break;
  }
  s_weather_bmp = gbitmap_create_with_resource(id);
  APP_LOG(APP_LOG_LEVEL_INFO, "weather: icon_id=%d res=%u bmp=%s",
          icon_id, (unsigned)id, s_weather_bmp ? "ok" : "NULL");
  layer_mark_dirty(s_left_layer);
}

static void draw_background(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  // Fill first: areas outside the background bitmap (gabbro's margins) show
  // the matching sky color instead of the window background.
  graphics_context_set_fill_color(ctx, s_bg_sky);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  if (s_bg_bmp) {
    graphics_draw_bitmap_in_rect(ctx, s_bg_bmp,
        GRect(bounds.origin.x + s_lay.bg_x, bounds.origin.y + s_lay.bg_y,
              bounds.size.w, bounds.size.h));
  }
}

static void draw_top(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_text_color(ctx, GColorWhite);
  // Round screens (square bounds: chalk, gabbro) clip their corners with the
  // circular mask, so the date is centred and the battery symbol moves to the
  // middle of the right edge — the same adaptation the original face used.
  bool round_screen = s_round_screen;
  GRect date_rect = round_screen
      ? GRect(0, 7, bounds.size.w, 20)
      : GRect(s_lay.date_x, 7, bounds.size.w - 2 * s_lay.date_x, 20);
  graphics_draw_text(ctx, s_date_text, s_small_font, date_rect,
                     GTextOverflowModeFill,
                     round_screen ? GTextAlignmentCenter : GTextAlignmentLeft, NULL);

  if (s_show_battery && s_watch_battery_bmp) {
    GRect bat_rect = gbitmap_get_bounds(s_watch_battery_bmp);
    bat_rect.origin.x = bounds.size.w - bat_rect.size.w - 5;
    bat_rect.origin.y = s_lay.bat_y;
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_bitmap_in_rect(ctx, s_charging ? s_charging_bmp : s_watch_battery_bmp,
                                 bat_rect);
    // Same interior geometry as the phone battery symbol: the hollow
    // body spans x=11..27, y=1..11 relative to the bitmap origin.
    int percent = s_battery_percent;
    if (percent > 100) percent = 100;
    if (percent < 0) percent = 0;
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, GRect(bat_rect.origin.x + 11, bat_rect.origin.y + 1,
                                  (percent * 17) / 100, 11), 0, GCornerNone);
  }
}

static void draw_tiny_digits(GContext *ctx, int temp, int x, int y) {
  int d1 = (temp / 10) % 10;
  int d2 = temp % 10;
  if (d1 < 0) d1 = -d1;
  if (d2 < 0) d2 = -d2;
  graphics_context_set_fill_color(ctx, GColorWhite);
  for (int dy = 0; dy < 5; dy++) {
    for (int dx = 0; dx < 3; dx++) {
      if (digits[d1][dx + dy * 3]) graphics_draw_pixel(ctx, GPoint(x + dx * 2, y + dy * 2));
      if (digits[d2][dx + dy * 3]) graphics_draw_pixel(ctx, GPoint(x + 10 + dx * 2, y + dy * 2));
    }
  }
  graphics_draw_pixel(ctx, GPoint(x + 18, y - 3));
  graphics_draw_pixel(ctx, GPoint(x + 18, y - 2));
  if (temp < 0) {
    graphics_draw_pixel(ctx, GPoint(x - 4, y + 4));
    graphics_draw_pixel(ctx, GPoint(x - 6, y + 4));
  }
}

static void draw_left_info(Layer *layer, GContext *ctx) {
  (void)layer;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  if (s_show_no_phone && !s_phone_connected) {
    if (s_no_phone_bmp) {
      GRect r = gbitmap_get_bounds(s_no_phone_bmp);
      r.origin.x = 4;
      r.origin.y = 4;
      graphics_draw_bitmap_in_rect(ctx, s_no_phone_bmp, r);
    }
    return;
  }

  if (s_show_weather) {
    if (s_weather_bmp) {
      GRect r = gbitmap_get_bounds(s_weather_bmp);
      r.origin.x = 4;
      r.origin.y = 4 + (16 - r.size.h) / 2;
      graphics_draw_bitmap_in_rect(ctx, s_weather_bmp, r);
    }
    if (s_weather_temperature > -100) {
      draw_tiny_digits(ctx, s_weather_temperature, 25, 4);
    }
  }
  // With both options enabled the phone battery stacks below the weather
  // icon instead of tap-switching against it, so both read at a glance.
  if (s_show_phone_battery) {
    int bat_y = s_show_weather ? 24 : 4;
    if (s_phone_battery_level >= 0) {
      if (s_phone_battery_bmp) {
        GRect r = gbitmap_get_bounds(s_phone_battery_bmp);
        r.origin.x = 4;
        r.origin.y = bat_y;
        graphics_draw_bitmap_in_rect(ctx, s_phone_battery_bmp, r);
      }
      // The charge bar must fill exactly the hollow interior of the
      // 31x13 battery symbol: x=11..27 (17 px), y=1..11 (11 px),
      // relative to the bitmap origin. Width scales with the level so
      // the bar never grows beyond the symbol.
      int level = s_phone_battery_level;
      if (level > 100) level = 100;
      if (level < 0) level = 0;
      graphics_context_set_fill_color(ctx, GColorWhite);
      graphics_fill_rect(ctx, GRect(4 + 11, bat_y + 1, (level * 17) / 100, 11),
                         0, GCornerNone);
    } else if (s_phone_battery_unknown_bmp) {
      GRect r = gbitmap_get_bounds(s_phone_battery_unknown_bmp);
      r.origin.x = 4;
      r.origin.y = bat_y;
      graphics_draw_bitmap_in_rect(ctx, s_phone_battery_unknown_bmp, r);
    }
  }
}

static void draw_blocks(Layer *layer, GContext *ctx) {
  (void)layer;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  graphics_draw_bitmap_in_rect(ctx, s_block_bmp, GRect(0, 0, s_lay.block_size, s_lay.block_size));
  graphics_draw_bitmap_in_rect(ctx, s_block_bmp, GRect(s_lay.block_size, 0, s_lay.block_size, s_lay.block_size));
}

static void draw_time(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  char buf[3];

  // Dark drop shadow + maroon foreground, as in the original color face.
  // The "1" glyph is narrow, so it gets a small kerning correction like the
  // original face to keep the four digits evenly spaced.
  const int one_fix = s_lay.one_fix;
  for (int pass = 0; pass < 2; pass++) {
    graphics_context_set_text_color(ctx, pass == 0 ? GColorBlack : GColorBulgarianRose);
    GRect r = bounds;
    r.origin.x += (pass == 0 ? 3 : 2);
    r.origin.y += s_lay.digit_y;
    r.size.w = s_lay.digit_px;

    if (s_hour_text[0] == '1') r.origin.x -= one_fix;
    snprintf(buf, sizeof(buf), "%c", s_hour_text[0]);
    graphics_draw_text(ctx, buf, s_digit_font, r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    if (s_hour_text[0] == '1') r.origin.x += one_fix;
    r.origin.x += s_lay.digit_gap1;

    if (s_hour_text[1] == '1') r.origin.x += one_fix;
    snprintf(buf, sizeof(buf), "%c", s_hour_text[1]);
    graphics_draw_text(ctx, buf, s_digit_font, r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    if (s_hour_text[1] == '1') r.origin.x -= one_fix;
    r.origin.x += s_lay.digit_gap2;

    if (s_minute_text[0] == '1') r.origin.x -= one_fix;
    snprintf(buf, sizeof(buf), "%c", s_minute_text[0]);
    graphics_draw_text(ctx, buf, s_digit_font, r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    if (s_minute_text[0] == '1') r.origin.x += one_fix;
    r.origin.x += s_lay.digit_gap3;

    if (s_minute_text[1] == '1') r.origin.x += one_fix;
    snprintf(buf, sizeof(buf), "%c", s_minute_text[1]);
    graphics_draw_text(ctx, buf, s_digit_font, r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }
}

static void draw_mario(Layer *layer, GContext *ctx) {
  GBitmap *bmp = s_mario_airborne ? s_mario_jump_bmp : s_mario_normal_bmp;
  if (!bmp) return;
  GRect b = gbitmap_get_bounds(bmp);
  GRect dest = GRect((layer_get_bounds(layer).size.w - b.size.w) / 2,
                     layer_get_bounds(layer).size.h - b.size.h,
                     b.size.w, b.size.h);
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  graphics_draw_bitmap_in_rect(ctx, bmp, dest);
}

static void apply_animation_frames(void) {
  layer_set_frame(s_blocks_layer,
                  GRect(s_lay.block_x, s_lay.block_y + s_block_dy,
                       s_lay.block_size * 2, s_lay.block_size));
  layer_set_frame(s_time_layer,
                  GRect(s_lay.digit_dx, s_digit_dy,
                       s_lay.block_size * 2, s_lay.block_size));
  layer_set_frame(s_mario_layer,
                  GRect(s_lay.mario_x, s_lay.mario_ground_y + s_mario_dy,
                       s_lay.mario_size, s_lay.mario_size));
}

static void animation_timer_callback(void *data) {
  (void)data;
  s_anim_timer = NULL;  // This one-shot timer has fired.
  s_anim_ms += ANIM_TICK_MS;

  int rise_end = 190;
  int fall_end = ANIM_TOTAL_MS;

  if (s_anim_ms < rise_end) {
    s_phase = ANIM_RISE;
    s_mario_airborne = true;
    s_mario_dy = -s_lay.jump_height * ease_out(s_anim_ms * 100 / rise_end) / 100;

    int block_t = (s_anim_ms - BLOCK_DELAY_MS) * 100 / (rise_end - BLOCK_DELAY_MS);
    if (block_t < 0) block_t = 0;
    s_block_dy = s_lay.block_up_dy * ease_out(block_t) / 100;
    s_digit_dy = s_lay.digit_up_dy * ease_out(block_t) / 100;
  } else if (s_anim_ms < fall_end) {
    if (s_phase == ANIM_RISE) {
      s_phase = ANIM_FALL;
      strcpy(s_hour_text, s_pending_hour);
      strcpy(s_minute_text, s_pending_minute);
      s_digit_dy = s_lay.digit_down_dy;
      layer_mark_dirty(s_time_layer);
    }
    int t = (s_anim_ms - rise_end) * 100 / (fall_end - rise_end);
    s_mario_dy = -s_lay.jump_height * (100 - ease_in(t)) / 100;
    s_mario_airborne = true;
    s_block_dy = s_lay.block_up_dy * (100 - ease_in(t)) / 100;
    s_digit_dy = s_lay.digit_down_dy * (100 - ease_in(t)) / 100;
  } else {
    s_anim_ms = 0;
    s_phase = ANIM_IDLE;
    s_block_dy = 0;
    s_digit_dy = 0;
    s_mario_dy = 0;
    s_mario_airborne = false;
    apply_animation_frames();
    layer_mark_dirty(s_mario_layer);
    return;
  }

  apply_animation_frames();
  layer_mark_dirty(s_mario_layer);
  s_anim_timer = app_timer_register(ANIM_TICK_MS, animation_timer_callback, NULL);
}

static void update_time(struct tm *tick_time, bool animate) {
  char hour[3];
  char minute[3];
  strftime(hour, sizeof(hour), clock_is_24h_style() ? "%H" : "%I", tick_time);
  strftime(minute, sizeof(minute), "%M", tick_time);

  // Narrow and round screens have no room for the weekday next to the
  // battery symbol / top arc; use the short form there.
  strftime(s_date_text, sizeof(s_date_text),
           s_compact_date ? "%b %d" : "%a, %b %d", tick_time);
  to_upcase(s_date_text);
  layer_mark_dirty(s_top_layer);

  if (animate) {
    strcpy(s_pending_hour, hour);
    strcpy(s_pending_minute, minute);
    if (s_anim_timer) app_timer_cancel(s_anim_timer);
    s_anim_ms = 0;
    s_phase = ANIM_IDLE;
    s_anim_timer = app_timer_register(ANIM_TICK_MS, animation_timer_callback, NULL);
  } else {
    strcpy(s_hour_text, hour);
    strcpy(s_minute_text, minute);
    layer_mark_dirty(s_time_layer);
  }
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time(tick_time, true);
  if (units_changed & HOUR_UNIT) {
    if (load_background() && s_random_character) {
      s_character = pick_random_character();
      persist_write_int(PERSIST_CHARACTER, s_character);
    }
    load_character();
    if (s_vibe_hour) {
      static const uint32_t segments[] = {50, 100, 50, 100, 50, 100, 50};
      VibePattern pat = { .durations = segments, .num_segments = ARRAY_LENGTH(segments) };
      vibes_enqueue_custom_pattern(pat);
    }
  }
  if (s_show_weather && (tick_time->tm_min % 5 == 0) &&
      (time(NULL) - s_weather_last_update > WEATHER_UPDATE_INTERVAL)) {
    request_phone_data();
  }
  if (s_show_weather && (time(NULL) - s_weather_last_update > WEATHER_MAX_AGE) &&
      (s_weather_icon_id >= 0)) {
    load_weather_icon();
  }
}

static void battery_handler(BatteryChargeState state) {
  s_battery_percent = state.charge_percent;
  s_charging = state.is_charging;
  layer_mark_dirty(s_top_layer);
}

static void connection_handler(bool connected) {
  s_phone_connected = connected;
  if (!connected) {
    s_phone_battery_level = -1;
    if (s_vibe) {
      static const uint32_t segments[] = {100, 200, 100, 200, 100};
      VibePattern pat = { .durations = segments, .num_segments = ARRAY_LENGTH(segments) };
      vibes_enqueue_custom_pattern(pat);
    }
  } else {
    app_timer_register(5000, request_phone_data_timer, NULL);
  }
  layer_mark_dirty(s_left_layer);
}



static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  (void)context;
  Tuple *t;
  bool changed_bg = false, changed_char = false, changed_weather = false;

  t = dict_find(iter, MESSAGE_KEY_show_no_phone);
  if (t) { s_show_no_phone = t->value->int8 != 0; persist_write_bool(PERSIST_SHOW_NO_PHONE, s_show_no_phone); }

  t = dict_find(iter, MESSAGE_KEY_show_battery);
  if (t) { s_show_battery = t->value->int8 != 0; persist_write_bool(PERSIST_SHOW_BATTERY, s_show_battery); }

  t = dict_find(iter, MESSAGE_KEY_show_phone_battery);
  if (t) {
    s_show_phone_battery = t->value->int8 != 0;
    APP_LOG(APP_LOG_LEVEL_INFO, "inbox: show_phone_battery -> %d (unknown bmp %s)",
            s_show_phone_battery, s_phone_battery_unknown_bmp ? "set" : "NULL");
    persist_write_bool(PERSIST_SHOW_PHONE_BATTERY, s_show_phone_battery);
  }

  t = dict_find(iter, MESSAGE_KEY_show_weather);
  if (t) { s_show_weather = t->value->int8 != 0; persist_write_bool(PERSIST_SHOW_WEATHER, s_show_weather); }

  t = dict_find(iter, MESSAGE_KEY_vibe);
  if (t) { s_vibe = t->value->int8 != 0; persist_write_bool(PERSIST_VIBE, s_vibe); }

  t = dict_find(iter, MESSAGE_KEY_vibe_hour);
  if (t) { s_vibe_hour = t->value->int8 != 0; persist_write_bool(PERSIST_VIBE_HOUR, s_vibe_hour); }

  t = dict_find(iter, MESSAGE_KEY_temperature_units);
  if (t) { persist_write_int(PERSIST_TEMP_UNITS, t->value->int8); }

  t = dict_find(iter, MESSAGE_KEY_background);
  if (t) {
    s_background_mode = t->value->int8;
    changed_bg = true;
    persist_write_int(PERSIST_BACKGROUND, s_background_mode);
  }

  t = dict_find(iter, MESSAGE_KEY_random_character);
  if (t) {
    bool was_random = s_random_character;
    s_random_character = t->value->int8 != 0;
    persist_write_bool(PERSIST_RANDOM_CHARACTER, s_random_character);
    if (s_random_character && !was_random) {
      // Roll once when random mode is enabled so it never falls back to Mario.
      s_character = pick_random_character();
      persist_write_int(PERSIST_CHARACTER, s_character);
      load_character();
    }
  }

  t = dict_find(iter, MESSAGE_KEY_character);
  if (t) {
    // While random-character mode is on, the watch owns the choice and
    // rerolls on every background change; manual picks are ignored.
    if (!s_random_character) {
      s_character = t->value->int8;
      changed_char = true;
      persist_write_int(PERSIST_CHARACTER, s_character);
    }
  }

  t = dict_find(iter, MESSAGE_KEY_battery_answer);
  if (t) { s_phone_battery_level = t->value->int8; }

  t = dict_find(iter, MESSAGE_KEY_weather_icon_id);
  if (t) {
    s_weather_icon_id = t->value->int8;
    t = dict_find(iter, MESSAGE_KEY_weather_temperature);
    if (t) s_weather_temperature = t->value->int8;
    APP_LOG(APP_LOG_LEVEL_INFO, "inbox: weather_icon_id=%d temp=%d",
            s_weather_icon_id, s_weather_temperature);
    s_weather_last_update = time(NULL);
    changed_weather = true;
    persist_write_int(PERSIST_WEATHER_LAST_UPDATE, s_weather_last_update);
    persist_write_int(PERSIST_WEATHER_ICON_ID, s_weather_icon_id);
    persist_write_int(PERSIST_WEATHER_TEMPERATURE, s_weather_temperature);
  }

  if (changed_bg) {
    if (load_background() && s_random_character) {
      s_character = pick_random_character();
      persist_write_int(PERSIST_CHARACTER, s_character);
      load_character();
    }
  }
  if (changed_char) load_character();
  if (changed_weather) load_weather_icon();
  layer_mark_dirty(s_left_layer);
  layer_mark_dirty(s_top_layer);
}

static void load_config(void) {
  if (persist_exists(PERSIST_SHOW_NO_PHONE)) s_show_no_phone = persist_read_bool(PERSIST_SHOW_NO_PHONE);
  if (persist_exists(PERSIST_SHOW_BATTERY)) s_show_battery = persist_read_bool(PERSIST_SHOW_BATTERY);
  if (persist_exists(PERSIST_SHOW_PHONE_BATTERY)) s_show_phone_battery = persist_read_bool(PERSIST_SHOW_PHONE_BATTERY);
  if (persist_exists(PERSIST_SHOW_WEATHER)) s_show_weather = persist_read_bool(PERSIST_SHOW_WEATHER);
  if (persist_exists(PERSIST_VIBE)) s_vibe = persist_read_bool(PERSIST_VIBE);
  if (persist_exists(PERSIST_VIBE_HOUR)) s_vibe_hour = persist_read_bool(PERSIST_VIBE_HOUR);
  if (persist_exists(PERSIST_BACKGROUND)) s_background_mode = persist_read_int(PERSIST_BACKGROUND);
  if (persist_exists(PERSIST_CHARACTER)) s_character = persist_read_int(PERSIST_CHARACTER);
  if (persist_exists(PERSIST_RANDOM_CHARACTER)) s_random_character = persist_read_bool(PERSIST_RANDOM_CHARACTER);

  if (persist_exists(PERSIST_WEATHER_LAST_UPDATE)) s_weather_last_update = persist_read_int(PERSIST_WEATHER_LAST_UPDATE);
  if (persist_exists(PERSIST_WEATHER_ICON_ID)) s_weather_icon_id = persist_read_int(PERSIST_WEATHER_ICON_ID);
  if (persist_exists(PERSIST_WEATHER_TEMPERATURE)) s_weather_temperature = persist_read_int(PERSIST_WEATHER_TEMPERATURE);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  compute_layout(bounds.size.w, bounds.size.h);
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: layout %dx%d -> block=%d@(%d,%d) mario=%d@(%d,%d)",
          bounds.size.w, bounds.size.h, s_lay.block_size, s_lay.block_x, s_lay.block_y,
          s_lay.mario_size, s_lay.mario_x, s_lay.mario_ground_y);

  load_config();
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: config loaded");

  // Create ALL layers before loading bitmaps: load_character(),
  // load_weather_icon() and load_background() call layer_mark_dirty()
  // on them; on the real device those pointers must not be NULL yet.
  s_bg_layer = layer_create(bounds);
  layer_set_update_proc(s_bg_layer, draw_background);
  layer_add_child(root, s_bg_layer);

  // On round screens the watch battery symbol sits at mid-height (outside the
  // 21px top strip), so the top layer must span down to it.
  int top_h = s_round_screen ? s_lay.bat_y + 15 : 21;
  s_top_layer = layer_create(GRect(0, 0, bounds.size.w, top_h));
  layer_set_update_proc(s_top_layer, draw_top);
  layer_add_child(root, s_top_layer);

  // Height 40 so the stacked phone battery (y=24..36) is not clipped.
  // On round screens the slot sits at mid-height, where the circular mask
  // is widest, instead of in the clipped top-left corner.
  GRect left_frame = GRect(0, 0, 50, 40);
  if (s_round_screen) {
    left_frame.origin.y = (bounds.size.h - 40) / 2;
  }
  s_left_layer = layer_create(left_frame);
  layer_set_update_proc(s_left_layer, draw_left_info);
  layer_add_child(root, s_left_layer);

  s_blocks_layer = layer_create(GRect(s_lay.block_x, s_lay.block_y,
                                      s_lay.block_size * 2, s_lay.block_size));
  layer_set_update_proc(s_blocks_layer, draw_blocks);
  layer_add_child(root, s_blocks_layer);

  s_time_layer = layer_create(GRect(0, 0, s_lay.block_size * 2, s_lay.block_size));
  layer_set_update_proc(s_time_layer, draw_time);
  layer_add_child(s_blocks_layer, s_time_layer);

  s_mario_layer = layer_create(GRect(s_lay.mario_x, s_lay.mario_ground_y,
                                     s_lay.mario_size, s_lay.mario_size));
  layer_set_update_proc(s_mario_layer, draw_mario);
  layer_add_child(root, s_mario_layer);
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: layers created");

  s_digit_font = fonts_load_custom_font(resource_get_handle(res_for_screen(RESOURCE_ID_FONT_DIGITS_34)));
  s_small_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_SMALL_11));
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: fonts loaded (%p, %p)", (void *)s_digit_font, (void *)s_small_font);

  s_block_bmp = gbitmap_create_with_resource(res_for_screen(RESOURCE_ID_IMAGE_BLOCK));
  s_watch_battery_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_WATCH_BATTERY);
  s_charging_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BATTERY_CHARGING);
  s_no_phone_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_NO_PHONE);
  s_phone_battery_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_PHONE_BATTERY);
  s_phone_battery_unknown_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_PHONE_BATTERY_UNKNOWN);
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: static bitmaps loaded");

  load_character();
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: character loaded");
  load_weather_icon();
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: weather icon loaded");
  load_background();
  APP_LOG(APP_LOG_LEVEL_INFO, "wl: background loaded");

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  update_time(t, false);

  BatteryChargeState charge = battery_state_service_peek();
  s_battery_percent = charge.charge_percent;
  s_charging = charge.is_charging;
  s_phone_connected = connection_service_peek_pebble_app_connection();

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(256, 128);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = connection_handler,
  });
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  app_timer_register(1000, request_phone_data_timer, NULL);
}

static void window_unload(Window *window) {
  (void)window;
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  app_message_deregister_callbacks();
  if (s_anim_timer) app_timer_cancel(s_anim_timer);

  layer_destroy(s_mario_layer);
  layer_destroy(s_time_layer);
  layer_destroy(s_blocks_layer);
  layer_destroy(s_left_layer);
  layer_destroy(s_top_layer);
  layer_destroy(s_bg_layer);

  gbitmap_destroy(s_weather_bmp);
  gbitmap_destroy(s_phone_battery_unknown_bmp);
  gbitmap_destroy(s_phone_battery_bmp);
  gbitmap_destroy(s_no_phone_bmp);
  gbitmap_destroy(s_charging_bmp);
  gbitmap_destroy(s_watch_battery_bmp);
  gbitmap_destroy(s_mario_jump_bmp);
  gbitmap_destroy(s_mario_normal_bmp);
  gbitmap_destroy(s_block_bmp);
  if (s_bg_bmp) gbitmap_destroy(s_bg_bmp);
  fonts_unload_custom_font(s_small_font);
  fonts_unload_custom_font(s_digit_font);
}

static void init(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
}

static void deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
