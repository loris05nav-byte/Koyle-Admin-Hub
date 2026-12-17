/*
    KOYLE LOCK - NumWorks
    Ecran de mot de passe au style "brique" du Koyle Admin Hub.
    Essais illimites. Mot de passe : chiffres uniquement (voir PASSWORD).
*/

#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Koyle Lock";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* ===== MOT DE PASSE (chiffres 0-9, 12 max) ===== */
#define PASSWORD "1234"
#define MAX_LEN 12

/* ===== Palette BRICK (identique au hub) ===== */
#define RGB(r, g, b) ((eadk_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define C_BLUE        RGB(36, 132, 226)
#define C_BLUE_LIGHT  RGB(64, 163, 245)
#define C_BLUE_HOVER  RGB(98, 186, 255)
#define C_BLUE_DARK   RGB(20, 82, 168)
#define C_BLUE_DEEP   RGB(16, 62, 138)
#define C_STUD        RGB(84, 169, 245) /* Stud a 20% de transparence sur Blue */
#define C_ORANGE      RGB(255, 138, 22)
#define C_ORANGE_DARK RGB(196, 86, 0)
#define C_GREEN       RGB(86, 204, 42)
#define C_GREEN_DARK  RGB(36, 132, 18)
#define C_RED         RGB(238, 64, 64)
#define C_RED_DARK    RGB(160, 28, 36)
#define C_YELLOW      RGB(255, 204, 34)
#define C_YELLOW_DARK RGB(196, 138, 0)
#define C_TEXT        RGB(255, 255, 255)
#define C_TEXT_STROKE RGB(12, 52, 118)

/* Degrade vertical blanc -> (198,204,216) comme le UIGradient BRICK_SHADE */
static eadk_color_t shade(eadk_color_t c, int row, int h) {
  int r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
  int t = h > 1 ? (row * 256) / (h - 1) : 0;
  r = r * (256 * 256 - t * (256 - 198)) / (256 * 256);
  g = g * (256 * 256 - t * (256 - 204)) / (256 * 256);
  b = b * (256 * 256 - t * (256 - 216)) / (256 * 256);
  return (eadk_color_t)((r << 11) | (g << 5) | b);
}

static void fill(int x, int y, int w, int h, eadk_color_t c) {
  if (w <= 0 || h <= 0) return;
  eadk_display_push_rect_uniform((eadk_rect_t){x, y, w, h}, c);
}

/* Coins arrondis : on "coupe" les coins avec la couleur du fond */
static void cut_corners(int x, int y, int w, int h, int r, eadk_color_t bg) {
  static const int cut[6] = {4, 2, 1, 1, 0, 0};
  for (int i = 0; i < r && i < 6; i++) {
    int c = cut[i] * r / 4;
    if (c <= 0) continue;
    fill(x, y + i, c, 1, bg);
    fill(x + w - c, y + i, c, 1, bg);
    fill(x, y + h - 1 - i, c, 1, bg);
    fill(x + w - c, y + h - 1 - i, c, 1, bg);
  }
}

typedef struct {
  int x, y, w, h;
  eadk_color_t color;
} block_t;

/* Bloc "brique" : bord epais fonce + remplissage degrade + coins arrondis */
static block_t brick(int x, int y, int w, int h, eadk_color_t color, eadk_color_t edge, int t, eadk_color_t bg) {
  fill(x, y, w, h, edge);
  int ih = h - 2 * t;
  for (int row = 0; row < ih; row++) {
    fill(x + t, y + t + row, w - 2 * t, 1, shade(color, row, ih));
  }
  cut_corners(x, y, w, h, 4, bg);
  return (block_t){x, y, w, h, color};
}

/* Picots ronds (8 px) facon briques de construction */
static void stud(int x, int y) {
  static const int span[8] = {4, 6, 8, 8, 8, 8, 6, 4};
  for (int i = 0; i < 8; i++) {
    fill(x + (8 - span[i]) / 2, y + i, span[i], 1, C_STUD);
  }
}

/* Texte blanc avec contour bleu fonce (BrickText), pose sur le degrade du bloc */
static eadk_color_t text_buf[(MAX_LEN * 10 + 40) * 22 + 64];
static uint8_t text_mask[(MAX_LEN * 10 + 40) * 22 + 64];

static int text_width(const char *s, bool large) {
  return (int)strlen(s) * (large ? 10 : 7);
}

static void brick_text(const block_t *b, const char *s, int x, int y, bool large) {
  int w = text_width(s, large) + 2;
  int h = (large ? 18 : 14) + 2;
  if (w * h > (int)(sizeof(text_buf) / sizeof(text_buf[0]))) return;
  const eadk_color_t key = b->color;
  fill(x - 1, y - 1, w, h, key);
  eadk_display_draw_string(s, (eadk_point_t){x, y}, large, C_TEXT, key);
  eadk_rect_t r = {x - 1, y - 1, w, h};
  eadk_display_pull_rect(r, text_buf);
  for (int k = 0; k < w * h; k++) text_mask[k] = text_buf[k] != key;
  int inner = b->h - 8;
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      if (text_mask[j * w + i]) continue;
      bool near = false;
      for (int dj = -1; dj <= 1 && !near; dj++) {
        for (int di = -1; di <= 1; di++) {
          int ni = i + di, nj = j + dj;
          if (ni >= 0 && nj >= 0 && ni < w && nj < h && text_mask[nj * w + ni]) { near = true; break; }
        }
      }
      if (near) {
        text_buf[j * w + i] = C_TEXT_STROKE;
      } else {
        int row = (y - 1 + j) - (b->y + 4);
        if (row < 0) row = 0;
        if (row >= inner) row = inner - 1;
        text_buf[j * w + i] = shade(b->color, row, inner);
      }
    }
  }
  eadk_display_push_rect(r, text_buf);
}

static void brick_text_center(const block_t *b, const char *s, bool large) {
  int tw = text_width(s, large);
  int th = large ? 18 : 14;
  brick_text(b, s, b->x + (b->w - tw) / 2, b->y + (b->h - th) / 2, large);
}

/* Icone eclair (le "⚡" du hub) dessinee en pixels */
static void bolt(int x, int y) {
  static const int8_t rows[16][2] = {
    {7, 5}, {6, 5}, {5, 5}, {4, 5}, {3, 5}, {2, 5}, {1, 10}, {1, 10},
    {5, 5}, {4, 5}, {4, 4}, {3, 4}, {3, 3}, {2, 3}, {2, 2}, {1, 2}
  };
  for (int i = 0; i < 16; i++) {
    fill(x + rows[i][0] + 1, y + i + 1, rows[i][1], 1, C_YELLOW_DARK);
  }
  for (int i = 0; i < 16; i++) {
    fill(x + rows[i][0], y + i, rows[i][1], 1, C_TEXT);
  }
}

/* ===== Mise en page (320x240) ===== */
enum { STATUS_IDLE, STATUS_WRONG, STATUS_OK };

static char input[MAX_LEN + 1];
static int input_len = 0;
static unsigned long attempts = 0;

#define PANEL_X 6
#define PANEL_Y 6
#define PANEL_W 308
#define PANEL_H 228

static void draw_panel(void) {
  fill(0, 0, EADK_SCREEN_WIDTH, EADK_SCREEN_HEIGHT, C_BLUE_DEEP);
  brick(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, C_BLUE, C_BLUE_DARK, 4, C_BLUE_DEEP);
  for (int sy = PANEL_Y + 9; sy + 8 < PANEL_Y + PANEL_H - 4; sy += 26) {
    for (int sx = PANEL_X + 9; sx + 8 < PANEL_X + PANEL_W - 4; sx += 26) {
      stud(sx, sy);
    }
  }
}

static void draw_header(void) {
  block_t head = brick(14, 14, 292, 36, C_ORANGE, C_ORANGE_DARK, 3, C_BLUE);
  brick(19, 18, 28, 28, C_YELLOW, C_YELLOW_DARK, 2, C_ORANGE);
  bolt(27, 24);
  brick_text(&head, "KOYLE LOCK", 56, 23, true);
}

static void draw_hint(void) {
  block_t b = brick(14, 58, 292, 26, C_BLUE_LIGHT, C_BLUE_DARK, 3, C_BLUE);
  brick_text_center(&b, "ENTER THE PASSWORD", false);
}

static void draw_input(void) {
  int x = 14, y = 92, w = 292, h = 44;
  brick(x, y, w, h, C_BLUE_DEEP, C_BLUE_DARK, 3, C_BLUE);
  int dot = 12, gap = 8;
  int total = input_len > 0 ? input_len * dot + (input_len - 1) * gap : 0;
  int dx = x + (w - total) / 2 - 3;
  int dy = y + (h - dot) / 2;
  for (int i = 0; i < input_len; i++) {
    static const int span[12] = {4, 8, 10, 10, 12, 12, 12, 12, 10, 10, 8, 4};
    int cx = dx + i * (dot + gap);
    for (int r = 0; r < dot; r++) {
      fill(cx + (dot - span[r]) / 2, dy + r, span[r], 1, C_TEXT);
    }
  }
  /* curseur orange */
  int caret_x = input_len > 0 ? dx + total + 6 : x + w / 2 - 2;
  fill(caret_x, y + 10, 4, h - 20, C_ORANGE);
}

static void draw_status(int status) {
  block_t b;
  char line[40];
  if (status == STATUS_WRONG) {
    b = brick(14, 144, 292, 30, C_RED, C_RED_DARK, 3, C_BLUE);
    snprintf(line, sizeof(line), "WRONG PASSWORD  (TRY %lu)", attempts + 1);
  } else if (status == STATUS_OK) {
    b = brick(14, 144, 292, 30, C_GREEN, C_GREEN_DARK, 3, C_BLUE);
    snprintf(line, sizeof(line), "ACCESS GRANTED");
  } else {
    b = brick(14, 144, 292, 30, C_BLUE_LIGHT, C_BLUE_DARK, 3, C_BLUE);
    snprintf(line, sizeof(line), "UNLIMITED TRIES");
  }
  brick_text_center(&b, line, false);
}

static void draw_buttons(bool del_pressed, bool ok_pressed) {
  block_t del = brick(14, 182, 140, 40, del_pressed ? C_BLUE_HOVER : C_BLUE_LIGHT, C_BLUE_DARK, 3, C_BLUE);
  brick_text_center(&del, "DEL", true);
  block_t ok = brick(166, 182, 140, 40, ok_pressed ? C_YELLOW : C_GREEN, C_GREEN_DARK, 3, C_BLUE);
  brick_text_center(&ok, "UNLOCK", true);
}

static void draw_all(int status) {
  draw_panel();
  draw_header();
  draw_hint();
  draw_input();
  draw_status(status);
  draw_buttons(false, false);
}

static int digit_of(eadk_event_t e) {
  switch (e) {
    case eadk_event_zero: return 0;
    case eadk_event_one: return 1;
    case eadk_event_two: return 2;
    case eadk_event_three: return 3;
    case eadk_event_four: return 4;
    case eadk_event_five: return 5;
    case eadk_event_six: return 6;
    case eadk_event_seven: return 7;
    case eadk_event_eight: return 8;
    case eadk_event_nine: return 9;
    default: return -1;
  }
}

static void press_feedback(bool del) {
  draw_buttons(del, !del);
  eadk_timing_msleep(90);
  draw_buttons(false, false);
}

int main(int argc, char *argv[]) {
  (void)argc;
  (void)argv;
  int status = STATUS_IDLE;
  draw_all(status);

  while (true) {
    int32_t timeout = 100000;
    eadk_event_t e = eadk_event_get(&timeout);
    int d = digit_of(e);

    if (d >= 0) {
      if (input_len < MAX_LEN) {
        input[input_len++] = (char)('0' + d);
        input[input_len] = '\0';
        draw_input();
      }
    } else if (e == eadk_event_backspace) {
      if (input_len > 0) {
        input[--input_len] = '\0';
        draw_input();
      }
      press_feedback(true);
    } else if (e == eadk_event_clear) {
      input_len = 0;
      input[0] = '\0';
      draw_input();
      press_feedback(true);
    } else if (e == eadk_event_ok || e == eadk_event_exe) {
      press_feedback(false);
      if (strcmp(input, PASSWORD) == 0) {
        draw_status(STATUS_OK);
        eadk_timing_msleep(700);
        return 0; /* deverrouille : retour au menu */
      }
      attempts++; /* essais illimites : aucun blocage */
      status = STATUS_WRONG;
      input_len = 0;
      input[0] = '\0';
      draw_input();
      draw_status(status);
    }
    /* Back et les autres touches sont ignorees : on reste sur l'ecran */
  }
}
