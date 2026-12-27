#ifndef SCREEN_GAME_H
#define SCREEN_GAME_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "oled_driver.h"

// ---- ゲームエリアと壁 ----
#define WALL_THICKNESS 1
#define GAME_AREA_START_X WALL_THICKNESS                  // ボールが動ける範囲の左端
#define GAME_AREA_START_Y (SCORE_POS_Y + OLED_FONT_HEIGHT + WALL_THICKNESS) // ボールが動ける範囲の上端
#define GAME_AREA_END_X (LOGICAL_WIDTH - WALL_THICKNESS)  // ボールが動ける範囲の右端 (この座標を含まない)
#define GAME_AREA_END_Y (LOGICAL_HEIGHT - WALL_THICKNESS) // ボールが動ける範囲の下端 (この座標を含まない)
#define WALL_LEFT_X 0
#define WALL_RIGHT_X GAME_AREA_END_X
#define WALL_TOP_Y (GAME_AREA_START_Y - WALL_THICKNESS)
#define WALL_BOTTOM_Y GAME_AREA_END_Y
#define WALL_SIDE_HEIGHT (WALL_BOTTOM_Y - WALL_TOP_Y)     // 左右の壁の長さ

// ---- パドル ----
#define PADDLE_WIDTH 10
#define PADDLE_HEIGHT 2
#define PADDLE_BOTTOM_MARGIN 5 // 下の壁との隙間
#define PADDLE_Y (GAME_AREA_END_Y - PADDLE_HEIGHT - PADDLE_BOTTOM_MARGIN)
#define PADDLE_INITIAL_X ((LOGICAL_WIDTH - PADDLE_WIDTH) / 2)
#define PADDLE_MIN_X (GAME_AREA_START_X + WALL_THICKNESS)
#define PADDLE_MAX_X (GAME_AREA_END_X - WALL_THICKNESS - PADDLE_WIDTH)
#define PADDLE_SPEED 6 // 1フレームあたりの移動量

// ---- ボール (座標はボールの中心) ----
#define BALL_SIZE 2
#define BALL_HALF (BALL_SIZE / 2)
#define BALL_SPEED 3 // 1フレームあたりの縦横それぞれの移動量
#define BALL_INITIAL_Y (PADDLE_Y - BALL_SIZE - 1)
#define BALL_MIN_X (GAME_AREA_START_X + BALL_HALF)
#define BALL_MAX_X (GAME_AREA_END_X - BALL_HALF)
#define BALL_MIN_Y (GAME_AREA_START_Y + BALL_HALF)
#define BALL_MAX_Y (GAME_AREA_END_Y - BALL_HALF)

// ---- ブロック ----
#define BLOCK_COLS 9
#define BLOCK_ROWS 10
#define BLOCK_COUNT (BLOCK_COLS * BLOCK_ROWS)
#define BLOCK_SPACING 1
#define BLOCK_WIDTH ((LOGICAL_WIDTH - WALL_THICKNESS * 2 - (BLOCK_COLS - 1) * BLOCK_SPACING) / BLOCK_COLS)
#define BLOCK_HEIGHT 4
#define BLOCK_PITCH_X (BLOCK_WIDTH + BLOCK_SPACING)
#define BLOCK_PITCH_Y (BLOCK_HEIGHT + BLOCK_SPACING)
#define BLOCK_AREA_OFFSET_X ((GAME_AREA_END_X - GAME_AREA_START_X - BLOCK_COLS * BLOCK_PITCH_X + BLOCK_SPACING) / 2)
#define BLOCK_AREA_OFFSET_Y 20 // ゲームエリア上端からブロック配置開始までの距離
#define BLOCK_ORIGIN_X (GAME_AREA_START_X + BLOCK_AREA_OFFSET_X)
#define BLOCK_ORIGIN_Y (GAME_AREA_START_Y + BLOCK_AREA_OFFSET_Y)
#define BLOCK_ROW_FULL ((uint16_t) ((1UL << BLOCK_COLS) - 1)) // 1行すべてのブロックが残っている状態

#if BLOCK_COLS < 1 || BLOCK_COLS > 16 || BLOCK_ROWS < 1 || BLOCK_COUNT > 255 || BLOCK_WIDTH < 1
#error "ブロックの数または幅が範囲外です"
#endif
#if BALL_SIZE % 2 != 0 || BALL_SPEED < 1
#error "ボールの大きさは偶数、速さは正の値が必要です"
#endif

// ---- スコア表示 ----
#define SCORE_LABEL_POS_X 1
#define SCORE_POS_Y (WALL_THICKNESS + 1)
#define SCORE_VALUE_POS_X (SCORE_LABEL_POS_X + SCORE_LABEL_WIDTH)
#define SCORE_VALUE_WIDTH (SCORE_DIGITS * OLED_CHAR_PITCH)
#define SCORE_VALUE_HEIGHT OLED_FONT_HEIGHT

// ゲームの状態をリセットし、画面全体を描画する
void screen_game_init(void);

// 1フレーム分のボール移動・衝突判定・パドル操作を行う
void screen_game_update(bool lbtn, bool rbtn);

// 前フレームから変化した部分だけを描画してOLEDへ転送する
void screen_game_draw(void);

// 現在のスコアを取得する
uint16_t screen_game_get_score(void);

// すべてのブロックを壊したか
bool screen_game_is_clear(void);

#endif // SCREEN_GAME_H
