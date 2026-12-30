#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <lvgl.h>

Arduino_DataBus *bus = new Arduino_ESP32QSPI(12, 38, 4, 5, 6, 7);
Arduino_GFX *gfx = new Arduino_CO5300(bus, 39, 0, 480, 480);

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[480 * 40];

void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)color_p, w, h);
  lv_disp_flush_ready(drv);
}

static const char *agumon[] = {
  "....YYYYYY......",
  "..YYYYYYYYYY....",
  ".YYGYYYYGYYY....",
  ".YYYYYYYYYYY....",
  "YYRRRRRRRRYYY...",
  ".YYYYYYYYYY.....",
  "..YYOOOOYY......",
  ".YYOOOOOOYY.W...",
  ".YYOOOOOOYY.WW..",
  "..YOOOOOOY......",
  "..YY....YY......",
  ".WWW....WWW.....",
};
static const int SPR_W = 16, SPR_H = 12, SCALE = 18;

lv_color_t palette(char c) {
  switch (c) {
    case 'Y': return lv_color_hex(0xF8C832);
    case 'O': return lv_color_hex(0xFFF0C8);
    case 'G': return lv_color_hex(0x2E9E4F);
    case 'R': return lv_color_hex(0xC0392B);
    case 'W': return lv_color_hex(0xFFFFFF);
    default:  return lv_color_hex(0x87CEEB);
  }
}

static lv_obj_t *canvas;
static lv_color_t cbuf[SPR_W * SCALE * SPR_H * SCALE];
static lv_obj_t *bar_hunger, *bar_energy, *label_act;
static int hunger = 80, energy = 80, act = 0;
static const char *acts[] = {"MAKAN", "LATIHAN", "TIDUR"};

void draw_agumon() {
  lv_canvas_fill_bg(canvas, lv_color_hex(0x87CEEB), LV_OPA_COVER);
  lv_draw_rect_dsc_t dsc;
  lv_draw_rect_dsc_init(&dsc);
  dsc.border_width = 0;
  for (int y = 0; y < SPR_H; y++)
    for (int x = 0; x < SPR_W; x++) {
      char c = agumon[y][x];
      if (c == '.') continue;
      dsc.bg_color = palette(c);
      lv_canvas_draw_rect(canvas, x * SCALE, y * SCALE, SCALE, SCALE, &dsc);
    }
}

void refresh() {
  lv_bar_set_value(bar_hunger, hunger, LV_ANIM_ON);
  lv_bar_set_value(bar_energy, energy, LV_ANIM_ON);
  lv_label_set_text_fmt(label_act, "BOOT = %s", acts[act]);
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  gfx->begin();
  gfx->fillScreen(0x0000);
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, NULL, 480 * 40);
  static lv_disp_drv_t drv;
  lv_disp_drv_init(&drv);
  drv.hor_res = 480; drv.ver_res = 480;
  drv.flush_cb = flush_cb;
  drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&drv);

  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0xF07818), 0);

  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "DIGIVICE");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_color(title, lv_color_white(), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 18);

  canvas = lv_canvas_create(scr);
  lv_canvas_set_buffer(canvas, cbuf, SPR_W * SCALE, SPR_H * SCALE, LV_IMG_CF_TRUE_COLOR);
  lv_obj_align(canvas, LV_ALIGN_CENTER, 0, -30);
  draw_agumon();

  bar_hunger = lv_bar_create(scr);
  lv_obj_set_size(bar_hunger, 300, 18);
  lv_obj_align(bar_hunger, LV_ALIGN_BOTTOM_MID, 0, -110);
  bar_energy = lv_bar_create(scr);
  lv_obj_set_size(bar_energy, 300, 18);
  lv_obj_align(bar_energy, LV_ALIGN_BOTTOM_MID, 0, -80);

  label_act = lv_label_create(scr);
  lv_obj_set_style_text_color(label_act, lv_color_white(), 0);
  lv_obj_align(label_act, LV_ALIGN_BOTTOM_MID, 0, -45);
  refresh();
}

void loop() {
  lv_timer_handler();
  static uint32_t last = 0, last_btn = 0;
  static int bob = 0;
  if (millis() - last > 500) {
    last = millis();
    bob = bob ? 0 : 10;
    lv_obj_align(canvas, LV_ALIGN_CENTER, 0, -30 + bob);
    if (random(20) == 0 && hunger > 0) hunger--;
    if (random(30) == 0 && energy > 0) energy--;
    refresh();
  }
  if (digitalRead(0) == LOW && millis() - last_btn > 400) {
    last_btn = millis();
    if (act == 0) hunger = min(100, hunger + 25);
    if (act == 1) { energy = max(0, energy - 15); hunger = max(0, hunger - 10); }
    if (act == 2) energy = min(100, energy + 30);
    act = (act + 1) % 3;
    refresh();
  }
  delay(5);
}
