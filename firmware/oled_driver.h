#ifndef OLED_DRIVER_H
#define OLED_DRIVER_H

#include <stdint.h>
#include "config.h"

// 文字の寸法 (5x7ドットフォント)
#define OLED_FONT_WIDTH 5
#define OLED_FONT_HEIGHT 7
#define OLED_CHAR_PITCH (OLED_FONT_WIDTH + 1) // 文字送り幅 (文字間の1ドットを含む)
#define OLED_LINE_PITCH (OLED_FONT_HEIGHT + 1)                     // 行送り幅

#define OLED_TEXT_WIDTH(text) ((int16_t) (sizeof(text) - 1) * OLED_CHAR_PITCH)
#define SCORE_LABEL_WIDTH OLED_TEXT_WIDTH(SCORE_LABEL)

// 描画関数はすべて論理座標 (縦長 64x128) で指定し、画面バッファにだけ書き込む。
// 画面への反映は oled_update_screen() / oled_update_rect() で行う。

// 消灯したままOLEDを初期化する
void oled_init(void);

// 表示をONにする
void oled_display_on(void);

// 表示をOFFにする (省電力用)
void oled_display_off(void);

// 画面バッファ全体を黒で塗りつぶす
void oled_clear(void);

// 矩形を塗りつぶす (画面外にはみ出した部分は切り捨てる)
void oled_fill_rect(int16_t lx, int16_t ly, int16_t width, int16_t height, uint8_t color);

// 文字列を白文字・黒背景で描画する (右端を超えたら打ち切る)
void oled_draw_string(int16_t lx, int16_t ly, const char *str);

// 符号なし整数を指定桁数の0埋め10進数で描画する (桁数は最大5)
void oled_draw_uint(int16_t lx, int16_t ly, uint16_t value, uint8_t digits);

// ビットマップを描画する (1行ごとに横方向・LSBファースト、ビット0を白として描画)
void oled_draw_bitmap(int16_t lx, int16_t ly, const uint8_t *bitmap, int16_t width, int16_t height);

// 画面バッファ全体をOLEDへ転送する
void oled_update_screen(void);

// 画面バッファの指定矩形を含む範囲だけをOLEDへ転送する
void oled_update_rect(int16_t lx, int16_t ly, int16_t width, int16_t height);

#endif // OLED_DRIVER_H
