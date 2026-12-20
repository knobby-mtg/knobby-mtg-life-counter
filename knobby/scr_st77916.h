#ifndef _SCR_ST77916_H_
#define _SCR_ST77916_H_

#include "pincfg.h"
#include <lvgl.h>
#include <ESP_Panel_Library.h>
// #include "bidi_switch_knob.h"
#include "knob.h"
#include "src/hw.h"

#define SCREEN_RES_HOR 360
#define SCREEN_RES_VER 360

#define EXAMPLE_TOUCH_I2C_SCL_PULLUP    (1)  // 0/1
#define EXAMPLE_TOUCH_I2C_SDA_PULLUP    (1)  // 0/1

#define CONFIG_KNOB_HIGH_LIMIT     1
#define CONFIG_KNOB_LOW_LIMIT      1

#define STAGE_BOUNCE_ROWS 72

static lv_color_t *disp_draw_buf;
/* PSRAM full-frame staging: rendered bands are assembled here and pushed
   to the panel back-to-back at SPI speed on the frame's last band, so the
   GRAM write is one fast wipe instead of a render-paced band-by-band
   sweep. SPI DMA cannot read PSRAM directly on this stack, so the push
   bounces through disp_draw_buf in synchronous chunks — safe because the
   last band is already staged, leaving the render buffer unused until the
   flush returns. NULL = staging unavailable, per-band pushes as before. */
static lv_color_t *frame_stage;
static int stage_dirty_y1;
static int stage_dirty_y2;
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t disp_drv;
static lv_indev_t *indev_touchpad;
static ESP_PanelLcd *lcd = NULL;
static ESP_PanelTouch *touch = NULL;
static volatile bool touch_irq_pending = false;
#define USE_CUSTOM_INIT_CMD 0 // 是否用自定义的初始化代码

IRAM_ATTR bool onTouchInterruptCallback(void *user_data)
{
  (void)user_data;
  touch_irq_pending = true;
  return false;
}

const esp_lcd_panel_vendor_init_cmd_t lcd_init_cmd[] = {
     {0xF0, (uint8_t[]){0x28}, 1, 0},
    {0xF2, (uint8_t[]){0x28}, 1, 0},
    {0x73, (uint8_t[]){0xF0}, 1, 0},
    {0x7C, (uint8_t[]){0xD1}, 1, 0},
    {0x83, (uint8_t[]){0xE0}, 1, 0},
    {0x84, (uint8_t[]){0x61}, 1, 0},
    {0xF2, (uint8_t[]){0x82}, 1, 0},
    {0xF0, (uint8_t[]){0x00}, 1, 0},
    {0xF0, (uint8_t[]){0x01}, 1, 0},
    {0xF1, (uint8_t[]){0x01}, 1, 0},
    {0xB0, (uint8_t[]){0x56}, 1, 0},
    {0xB1, (uint8_t[]){0x4D}, 1, 0},
    {0xB2, (uint8_t[]){0x24}, 1, 0},
    {0xB4, (uint8_t[]){0x87}, 1, 0},
    {0xB5, (uint8_t[]){0x44}, 1, 0},
    {0xB6, (uint8_t[]){0x8B}, 1, 0},
    {0xB7, (uint8_t[]){0x40}, 1, 0},
    {0xB8, (uint8_t[]){0x86}, 1, 0},
    {0xBA, (uint8_t[]){0x00}, 1, 0},
    {0xBB, (uint8_t[]){0x08}, 1, 0},
    {0xBC, (uint8_t[]){0x08}, 1, 0},
    {0xBD, (uint8_t[]){0x00}, 1, 0},
    {0xC0, (uint8_t[]){0x80}, 1, 0},
    {0xC1, (uint8_t[]){0x10}, 1, 0},
    {0xC2, (uint8_t[]){0x37}, 1, 0},
    {0xC3, (uint8_t[]){0x80}, 1, 0},
    {0xC4, (uint8_t[]){0x10}, 1, 0},
    {0xC5, (uint8_t[]){0x37}, 1, 0},
    {0xC6, (uint8_t[]){0xA9}, 1, 0},
    {0xC7, (uint8_t[]){0x41}, 1, 0},
    {0xC8, (uint8_t[]){0x01}, 1, 0},
    {0xC9, (uint8_t[]){0xA9}, 1, 0},
    {0xCA, (uint8_t[]){0x41}, 1, 0},
    {0xCB, (uint8_t[]){0x01}, 1, 0},
    {0xD0, (uint8_t[]){0x91}, 1, 0},
    {0xD1, (uint8_t[]){0x68}, 1, 0},
    {0xD2, (uint8_t[]){0x68}, 1, 0},
    {0xF5, (uint8_t[]){0x00, 0xA5}, 2, 0},
    {0xDD, (uint8_t[]){0x4F}, 1, 0},
    {0xDE, (uint8_t[]){0x4F}, 1, 0},
    {0xF1, (uint8_t[]){0x10}, 1, 0},
    {0xF0, (uint8_t[]){0x00}, 1, 0},
    {0xF0, (uint8_t[]){0x02}, 1, 0},
    {0xE0, (uint8_t[]){0xF0, 0x0A, 0x10, 0x09, 0x09, 0x36, 0x35, 0x33, 0x4A, 0x29, 0x15, 0x15, 0x2E, 0x34}, 14, 0},
    {0xE1, (uint8_t[]){0xF0, 0x0A, 0x0F, 0x08, 0x08, 0x05, 0x34, 0x33, 0x4A, 0x39, 0x15, 0x15, 0x2D, 0x33}, 14, 0},
    {0xF0, (uint8_t[]){0x10}, 1, 0},
    {0xF3, (uint8_t[]){0x10}, 1, 0},
    {0xE0, (uint8_t[]){0x07}, 1, 0},
    {0xE1, (uint8_t[]){0x00}, 1, 0},
    {0xE2, (uint8_t[]){0x00}, 1, 0},
    {0xE3, (uint8_t[]){0x00}, 1, 0},
    {0xE4, (uint8_t[]){0xE0}, 1, 0},
    {0xE5, (uint8_t[]){0x06}, 1, 0},
    {0xE6, (uint8_t[]){0x21}, 1, 0},
    {0xE7, (uint8_t[]){0x01}, 1, 0},
    {0xE8, (uint8_t[]){0x05}, 1, 0},
    {0xE9, (uint8_t[]){0x02}, 1, 0},
    {0xEA, (uint8_t[]){0xDA}, 1, 0},
    {0xEB, (uint8_t[]){0x00}, 1, 0},
    {0xEC, (uint8_t[]){0x00}, 1, 0},
    {0xED, (uint8_t[]){0x0F}, 1, 0},
    {0xEE, (uint8_t[]){0x00}, 1, 0},
    {0xEF, (uint8_t[]){0x00}, 1, 0},
    {0xF8, (uint8_t[]){0x00}, 1, 0},
    {0xF9, (uint8_t[]){0x00}, 1, 0},
    {0xFA, (uint8_t[]){0x00}, 1, 0},
    {0xFB, (uint8_t[]){0x00}, 1, 0},
    {0xFC, (uint8_t[]){0x00}, 1, 0},
    {0xFD, (uint8_t[]){0x00}, 1, 0},
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xFF, (uint8_t[]){0x00}, 1, 0},
    {0x60, (uint8_t[]){0x40}, 1, 0},
    {0x61, (uint8_t[]){0x04}, 1, 0},
    {0x62, (uint8_t[]){0x00}, 1, 0},
    {0x63, (uint8_t[]){0x42}, 1, 0},
    {0x64, (uint8_t[]){0xD9}, 1, 0},
    {0x65, (uint8_t[]){0x00}, 1, 0},
    {0x66, (uint8_t[]){0x00}, 1, 0},
    {0x67, (uint8_t[]){0x00}, 1, 0},
    {0x68, (uint8_t[]){0x00}, 1, 0},
    {0x69, (uint8_t[]){0x00}, 1, 0},
    {0x6A, (uint8_t[]){0x00}, 1, 0},
    {0x6B, (uint8_t[]){0x00}, 1, 0},
    {0x70, (uint8_t[]){0x40}, 1, 0},
    {0x71, (uint8_t[]){0x03}, 1, 0},
    {0x72, (uint8_t[]){0x00}, 1, 0},
    {0x73, (uint8_t[]){0x42}, 1, 0},
    {0x74, (uint8_t[]){0xD8}, 1, 0},
    {0x75, (uint8_t[]){0x00}, 1, 0},
    {0x76, (uint8_t[]){0x00}, 1, 0},
    {0x77, (uint8_t[]){0x00}, 1, 0},
    {0x78, (uint8_t[]){0x00}, 1, 0},
    {0x79, (uint8_t[]){0x00}, 1, 0},
    {0x7A, (uint8_t[]){0x00}, 1, 0},
    {0x7B, (uint8_t[]){0x00}, 1, 0},
    {0x80, (uint8_t[]){0x48}, 1, 0},
    {0x81, (uint8_t[]){0x00}, 1, 0},
    {0x82, (uint8_t[]){0x06}, 1, 0},
    {0x83, (uint8_t[]){0x02}, 1, 0},
    {0x84, (uint8_t[]){0xD6}, 1, 0},
    {0x85, (uint8_t[]){0x04}, 1, 0},
    {0x86, (uint8_t[]){0x00}, 1, 0},
    {0x87, (uint8_t[]){0x00}, 1, 0},
    {0x88, (uint8_t[]){0x48}, 1, 0},
    {0x89, (uint8_t[]){0x00}, 1, 0},
    {0x8A, (uint8_t[]){0x08}, 1, 0},
    {0x8B, (uint8_t[]){0x02}, 1, 0},
    {0x8C, (uint8_t[]){0xD8}, 1, 0},
    {0x8D, (uint8_t[]){0x04}, 1, 0},
    {0x8E, (uint8_t[]){0x00}, 1, 0},
    {0x8F, (uint8_t[]){0x00}, 1, 0},
    {0x90, (uint8_t[]){0x48}, 1, 0},
    {0x91, (uint8_t[]){0x00}, 1, 0},
    {0x92, (uint8_t[]){0x0A}, 1, 0},
    {0x93, (uint8_t[]){0x02}, 1, 0},
    {0x94, (uint8_t[]){0xDA}, 1, 0},
    {0x95, (uint8_t[]){0x04}, 1, 0},
    {0x96, (uint8_t[]){0x00}, 1, 0},
    {0x97, (uint8_t[]){0x00}, 1, 0},
    {0x98, (uint8_t[]){0x48}, 1, 0},
    {0x99, (uint8_t[]){0x00}, 1, 0},
    {0x9A, (uint8_t[]){0x0C}, 1, 0},
    {0x9B, (uint8_t[]){0x02}, 1, 0},
    {0x9C, (uint8_t[]){0xDC}, 1, 0},
    {0x9D, (uint8_t[]){0x04}, 1, 0},
    {0x9E, (uint8_t[]){0x00}, 1, 0},
    {0x9F, (uint8_t[]){0x00}, 1, 0},
    {0xA0, (uint8_t[]){0x48}, 1, 0},
    {0xA1, (uint8_t[]){0x00}, 1, 0},
    {0xA2, (uint8_t[]){0x05}, 1, 0},
    {0xA3, (uint8_t[]){0x02}, 1, 0},
    {0xA4, (uint8_t[]){0xD5}, 1, 0},
    {0xA5, (uint8_t[]){0x04}, 1, 0},
    {0xA6, (uint8_t[]){0x00}, 1, 0},
    {0xA7, (uint8_t[]){0x00}, 1, 0},
    {0xA8, (uint8_t[]){0x48}, 1, 0},
    {0xA9, (uint8_t[]){0x00}, 1, 0},
    {0xAA, (uint8_t[]){0x07}, 1, 0},
    {0xAB, (uint8_t[]){0x02}, 1, 0},
    {0xAC, (uint8_t[]){0xD7}, 1, 0},
    {0xAD, (uint8_t[]){0x04}, 1, 0},
    {0xAE, (uint8_t[]){0x00}, 1, 0},
    {0xAF, (uint8_t[]){0x00}, 1, 0},
    {0xB0, (uint8_t[]){0x48}, 1, 0},
    {0xB1, (uint8_t[]){0x00}, 1, 0},
    {0xB2, (uint8_t[]){0x09}, 1, 0},
    {0xB3, (uint8_t[]){0x02}, 1, 0},
    {0xB4, (uint8_t[]){0xD9}, 1, 0},
    {0xB5, (uint8_t[]){0x04}, 1, 0},
    {0xB6, (uint8_t[]){0x00}, 1, 0},
    {0xB7, (uint8_t[]){0x00}, 1, 0},
    {0xB8, (uint8_t[]){0x48}, 1, 0},
    {0xB9, (uint8_t[]){0x00}, 1, 0},
    {0xBA, (uint8_t[]){0x0B}, 1, 0},
    {0xBB, (uint8_t[]){0x02}, 1, 0},
    {0xBC, (uint8_t[]){0xDB}, 1, 0},
    {0xBD, (uint8_t[]){0x04}, 1, 0},
    {0xBE, (uint8_t[]){0x00}, 1, 0},
    {0xBF, (uint8_t[]){0x00}, 1, 0},
    {0xC0, (uint8_t[]){0x10}, 1, 0},
    {0xC1, (uint8_t[]){0x47}, 1, 0},
    {0xC2, (uint8_t[]){0x56}, 1, 0},
    {0xC3, (uint8_t[]){0x65}, 1, 0},
    {0xC4, (uint8_t[]){0x74}, 1, 0},
    {0xC5, (uint8_t[]){0x88}, 1, 0},
    {0xC6, (uint8_t[]){0x99}, 1, 0},
    {0xC7, (uint8_t[]){0x01}, 1, 0},
    {0xC8, (uint8_t[]){0xBB}, 1, 0},
    {0xC9, (uint8_t[]){0xAA}, 1, 0},
    {0xD0, (uint8_t[]){0x10}, 1, 0},
    {0xD1, (uint8_t[]){0x47}, 1, 0},
    {0xD2, (uint8_t[]){0x56}, 1, 0},
    {0xD3, (uint8_t[]){0x65}, 1, 0},
    {0xD4, (uint8_t[]){0x74}, 1, 0},
    {0xD5, (uint8_t[]){0x88}, 1, 0},
    {0xD6, (uint8_t[]){0x99}, 1, 0},
    {0xD7, (uint8_t[]){0x01}, 1, 0},
    {0xD8, (uint8_t[]){0xBB}, 1, 0},
    {0xD9, (uint8_t[]){0xAA}, 1, 0},
    {0xF3, (uint8_t[]){0x01}, 1, 0},
    {0xF0, (uint8_t[]){0x00}, 1, 0},
    {0x21, (uint8_t[]){0x00}, 1, 0},
    {0x11, (uint8_t[]){0x00}, 1, 120}
};


#define TFT_SPI_FREQ_HZ (50 * 1000 * 1000)

static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
  ESP_PanelLcd *lcd = (ESP_PanelLcd *)disp->user_data;

  if (frame_stage != NULL) {
    const int w = area->x2 - area->x1 + 1;
    int y;

    for (y = area->y1; y <= area->y2; y++) {
      memcpy(&frame_stage[y * SCREEN_RES_HOR + area->x1],
             &color_p[(y - area->y1) * w], (size_t)w * sizeof(lv_color_t));
    }
    if (area->y1 < stage_dirty_y1) stage_dirty_y1 = area->y1;
    if (area->y2 > stage_dirty_y2) stage_dirty_y2 = area->y2;

    if (!lv_disp_flush_is_last(disp)) {
      lv_disp_flush_ready(disp);
      return;
    }

    /* Last band of the frame: push the dirty row range back-to-back via
       the internal bounce buffer (synchronous chunks, ~15ms total), then
       release LVGL. */
    {
      const int y1 = stage_dirty_y1;
      const int y2 = stage_dirty_y2;
      int cy;
      stage_dirty_y1 = SCREEN_RES_VER;
      stage_dirty_y2 = -1;
      for (cy = y1; cy <= y2; cy += STAGE_BOUNCE_ROWS) {
        int ch = y2 - cy + 1;
        if (ch > STAGE_BOUNCE_ROWS) ch = STAGE_BOUNCE_ROWS;
        memcpy(disp_draw_buf, &frame_stage[cy * SCREEN_RES_HOR],
               (size_t)ch * SCREEN_RES_HOR * sizeof(lv_color_t));
        lcd->drawBitmap(0, cy, SCREEN_RES_HOR, ch,
                        (const uint8_t *)disp_draw_buf, 1000);
      }
      lv_disp_flush_ready(disp);
    }
    return;
  }

  if (!lcd->drawBitmap(area->x1, area->y1, area->x2 - area->x1 + 1,
                       area->y2 - area->y1 + 1, (const uint8_t *)color_p)) {
    /* No transfer was queued, so onRefreshFinishCallback will never fire to
       release LVGL — release it here to avoid a permanent flush stall. */
    lv_disp_flush_ready(disp);
  }
}

IRAM_ATTR bool onRefreshFinishCallback(void *user_data)
{
  lv_disp_drv_t *drv = (lv_disp_drv_t *)user_data;
  lv_disp_flush_ready(drv);
  return false;
}


void scr_display_on(void)
{
  if (lcd != NULL) lcd->displayOn();
}

/* Rotate the whole display in 90-degree steps via the panel's MADCTL flags.
   The user rotation composes with the per-board base mirrors (XOR); the same
   swap/mirror triple goes to the touch controller so touch and swipe
   coordinates track the rotated image. */
void display_apply_rotation(int rot)
{
  static const struct { bool swap; bool mx; bool my; } rot_flags[4] = {
    {false, false, false},  /* 0   */
    {true,  true,  false},  /* 90  */
    {false, true,  true},   /* 180 */
    {true,  false, true},   /* 270 */
  };
  if (lcd == NULL || touch == NULL) return;
  rot &= 3;
  bool mx = rot_flags[rot].mx ^ board->mirror_x;
  bool my = rot_flags[rot].my ^ board->mirror_y;
  lcd->swapXY(rot_flags[rot].swap);
  lcd->mirrorX(mx);
  lcd->mirrorY(my);
  touch->swapXY(rot_flags[rot].swap);
  touch->mirrorX(mx);
  touch->mirrorY(my);
}

static bool tp_tracking = false;
static lv_point_t tp_start = {0, 0};
static lv_point_t tp_last = {0, 0};
static uint32_t tp_start_tick = 0;

static int touch_abs(int value)
{
  return (value >= 0) ? value : -value;
}

static bool touch_point_valid(int x, int y)
{
  return x >= 0 && x < SCREEN_RES_HOR && y >= 0 && y < SCREEN_RES_VER;
}

static void touch_reset_state(void)
{
  tp_tracking = false;
  tp_start.x = 0;
  tp_start.y = 0;
  tp_last.x = 0;
  tp_last.y = 0;
  tp_start_tick = 0;
  knob_swipe_hint_clear();
}

static bool check_swipe(int cur_x, int cur_y)
{
  knob_swipe_direction_t direction;
  int dx = cur_x - tp_start.x;
  int dy = cur_y - tp_start.y;
  if (!tp_tracking || tp_start_tick == 0) return false;
  if (!touch_point_valid(cur_x, cur_y)) return false;
  if (in_undim_grace()) return false;

  if (touch_abs(dx) < KNOB_TOUCH_JITTER_PX && touch_abs(dy) < KNOB_TOUCH_JITTER_PX) {
    return false;
  }

  if (lv_tick_elaps(tp_start_tick) < KNOB_SWIPE_MIN_DURATION_MS) return false;

  direction = knob_classify_swipe_direction(lv_scr_act(), tp_start.x, tp_start.y,
                                            dx, dy, KNOB_SWIPE_THRESHOLD);
  if (direction == KNOB_SWIPE_NONE) return false;
  if (!knob_swipe_hint_fully_revealed(lv_scr_act(), tp_start.x, tp_start.y,
                                      cur_x, cur_y)) {
    return false;
  }

  knob_swipe_hint_clear();
  if (direction == KNOB_SWIPE_UP) {
    knob_notify_swipe_up();
  } else if (direction == KNOB_SWIPE_DOWN) {
    knob_notify_swipe_down();
  } else if (direction == KNOB_SWIPE_LEFT) {
    knob_notify_swipe_left();
  } else if (direction == KNOB_SWIPE_RIGHT) {
    knob_notify_swipe_right();
  }
  lv_indev_reset(lv_indev_get_act(), NULL);
  return true;
}

static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
  ESP_PanelTouch *tp = (ESP_PanelTouch *)indev_drv->user_data;
  ESP_PanelTouchPoint point;

  if (!touch_irq_pending && !tp_tracking) {
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }

  /* Clear before the (multi-ms) I2C read so a touch interrupt arriving
     mid-read is preserved for the next poll instead of being lost. */
  touch_irq_pending = false;
  int read_touch_result = tp->readPoints(&point, 1);
  if (read_touch_result > 0)
  {
    if (!touch_point_valid(point.x, point.y)) {
      touch_reset_state();
      data->state = LV_INDEV_STATE_RELEASED;
      return;
    }

    bool was_dimmed = activity_kick();
    if (was_dimmed || in_undim_grace()) {
      /* The tap that wakes (or just woke) a dimmed screen must not also
         click the widget under the finger; swallow the whole gesture for
         the grace window, matching the swipe/encoder suppression. */
      touch_reset_state();
      data->state = LV_INDEV_STATE_RELEASED;
      return;
    }
    data->point.x = point.x;
    data->point.y = point.y;
    data->state = LV_INDEV_STATE_PRESSED;
    if (!tp_tracking) {
      tp_start.x = point.x;
      tp_start.y = point.y;
      tp_last = tp_start;
      tp_start_tick = lv_tick_get();
      tp_tracking = true;
    } else {
      tp_last.x = point.x;
      tp_last.y = point.y;
      knob_swipe_hint_update(tp_start.x, tp_start.y, point.x, point.y);
    }
  }
  else
  {
    if (tp_tracking && touch_point_valid(tp_last.x, tp_last.y)) {
      check_swipe(tp_last.x, tp_last.y);
    }
    touch_reset_state();
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

/* Each detent enqueues one event onto the SPSC ring in knob.c; the main
   loop drains it via knob_process_pending(). LVGL's encoder indev is not
   used (no lv_group is attached), so there is no ctx_diff/knob_read path. */
static void _knob_right_cb(void *arg, void *data)
{
    (void)arg; (void)data;
    knob_change(KNOB_RIGHT);
}

static void _knob_left_cb(void *arg, void *data)
{
    (void)arg; (void)data;
    knob_change(KNOB_LEFT);
}

static lv_indev_t *indev_init(ESP_PanelTouch *tp)
{
  // ESP_PANEL_CHECK_FALSE_RET(tp != nullptr, nullptr, "Invalid touch device");
  // ESP_PANEL_CHECK_FALSE_RET(tp->getHandle() != nullptr, nullptr, "Touch device is not initialized");
  assert(tp);
  if(tp->getHandle() == nullptr)
  {
    printf("getHandle failed");
  }
  static lv_indev_drv_t indev_drv_tp;
  lv_indev_drv_init(&indev_drv_tp);
  indev_drv_tp.type = LV_INDEV_TYPE_POINTER;
  indev_drv_tp.read_cb = touchpad_read;
  indev_drv_tp.user_data = (void *)tp;
  indev_drv_tp.long_press_time = 500;
  indev_drv_tp.long_press_repeat_time = 250;
  return lv_indev_drv_register(&indev_drv_tp);
}

void scr_lvgl_init()
{
  ledc_timer_config_t ledc_timer = {
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .duty_resolution = LEDC_TIMER_10_BIT,
      .timer_num = LEDC_TIMER_0,
      .freq_hz = 5000,
      .clk_cfg = LEDC_USE_RC_FAST_CLK};
  ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

  ledc_channel_config_t ledc_channel = {
      .gpio_num = (TFT_BLK),
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_0,
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = LEDC_TIMER_0,
      .duty = 0,
      .hpoint = 0};

  ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));


  ESP_PanelBusI2C *touch_bus = new ESP_PanelBusI2C(TOUCH_PIN_NUM_I2C_SCL, TOUCH_PIN_NUM_I2C_SDA, ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG());
  // touch_bus->configI2C_Address(0x15);
  touch_bus->configI2cFreqHz(400000);
  // touch_bus->configI2C_PullupEnable(EXAMPLE_TOUCH_I2C_SDA_PULLUP, EXAMPLE_TOUCH_I2C_SCL_PULLUP);
  
  bool tt = touch_bus->begin();
  printf("begin return = %d\r\n",tt);

  touch = new ESP_PanelTouch_CST816S(touch_bus, SCREEN_RES_HOR, SCREEN_RES_VER, TOUCH_PIN_NUM_RST, TOUCH_PIN_NUM_INT);

  touch->init();
  touch->begin();

  if (TOUCH_PIN_NUM_INT >= 0) {
    touch->attachInterruptCallback(onTouchInterruptCallback, NULL);
  }

  ESP_PanelBusQSPI *panel_bus = new ESP_PanelBusQSPI(TFT_CS, TFT_SCK, TFT_SDA0, TFT_SDA1, TFT_SDA2, TFT_SDA3);
  panel_bus->configQspiFreqHz(TFT_SPI_FREQ_HZ);
  panel_bus->begin();

  lcd = new ESP_PanelLcd_ST77916(panel_bus, 16, TFT_RST);
  // 注意，初始化代码的设置必须在INIT之前
  lcd->configVendorCommands(lcd_init_cmd, sizeof(lcd_init_cmd) / sizeof(lcd_init_cmd[0]));
  lcd->init();
  lcd->reset();
  lcd->begin();

  lcd->invertColor(true);
  if (board->mirror_x) {
    lcd->mirrorX(true);
    touch->mirrorX(true);
  }
  if (board->mirror_y) {
    lcd->mirrorY(true);
    touch->mirrorY(true);
  }
  size_t lv_cache_rows = STAGE_BOUNCE_ROWS;

  disp_draw_buf = (lv_color_t *)heap_caps_malloc(lv_cache_rows * SCREEN_RES_HOR * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (disp_draw_buf == NULL) {
    /* Every flush writes through this buffer; a NULL here would crash on the
       first render. frame_stage has a fallback, but this one is mandatory. */
    Serial.printf("FATAL: display draw buffer alloc failed\n");
    while (1) { delay(1000); }
  }
  frame_stage = (lv_color_t *)heap_caps_malloc(
      SCREEN_RES_VER * SCREEN_RES_HOR * sizeof(lv_color_t),
      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  stage_dirty_y1 = SCREEN_RES_VER;
  stage_dirty_y2 = -1;
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, disp_draw_buf, NULL, SCREEN_RES_HOR * lv_cache_rows);

  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_RES_HOR;
  disp_drv.ver_res = SCREEN_RES_VER;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.user_data = (void *)lcd;
  lv_disp_t *disp = lv_disp_drv_register(&disp_drv);

  if (lcd->getBus()->getType() != ESP_PANEL_BUS_TYPE_RGB)
  {
    // lcd->attachRefreshFinishCallback(onRefreshFinishCallback, (void *)disp->driver);attachDrawBitmapFinishCallback
    lcd->attachDrawBitmapFinishCallback(onRefreshFinishCallback, (void *)disp->driver);
  }
  indev_touchpad = indev_init(touch);

  knob_handle_t s_knob = 0;
  knob_config_t cfg = {
        .gpio_encoder_a = ROTARY_ENC_PIN_A,
        .gpio_encoder_b = ROTARY_ENC_PIN_B};
  s_knob = iot_knob_create(&cfg);
  if (NULL == s_knob)
    {
        Serial.printf("knob create failed\n");
        return;
    }
  iot_knob_register_cb(s_knob, KNOB_LEFT, _knob_left_cb, NULL);
  iot_knob_register_cb(s_knob, KNOB_RIGHT, _knob_right_cb, NULL);
}

#endif
