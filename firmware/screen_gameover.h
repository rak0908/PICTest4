#ifndef SCREEN_GAMEOVER_H
#define SCREEN_GAMEOVER_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "oled_driver.h"

// 結果表示 ("GAME OVER" / "GAME CLEAR" と スコア)
#define GAMEOVER_POS_X 4
#define GAMEOVER_POS_Y 50
#define GAMEOVER_TEXT_OVER "GAME OVER"
#define GAMEOVER_TEXT_CLEAR "GAME CLEAR"
#define GAMEOVER_SCORE_LABEL "SCORE:"
#define GAMEOVER_SCORE_LABEL_LENGTH 6
#define GAMEOVER_SCORE_POS_Y (GAMEOVER_POS_Y + OLED_LINE_PITCH)
#define GAMEOVER_SCORE_VALUE_POS_X (GAMEOVER_POS_X + GAMEOVER_SCORE_LABEL_LENGTH * OLED_CHAR_PITCH)
#define GAMEOVER_SCORE_DIGITS 4
#define GAMEOVER_INFO_WIDTH 60 // 10文字分

// 操作案内
#define GAMEOVER_MSG_POS_X 4
#define GAMEOVER_MSG_POS_Y 90
#define GAMEOVER_MSG_RETRY "RETRY (L)"
#define GAMEOVER_MSG_TITLE "TITLE (R)"
#define GAMEOVER_MSG_WIDTH 54 // 9文字分

// 文字の背景を黒く塗る範囲 (2行分の高さに上下左右の余白を加える)
#define GAMEOVER_TEXT_HEIGHT (OLED_LINE_PITCH * 2)
#define GAMEOVER_BG_MARGIN 2

// ゲームオーバー画面を初期化して描画する (ゲーム画面の上に重ねて表示する)
void screen_gameover_init(uint16_t score, bool is_clear);

// ゲームオーバー画面の1フレーム分の処理 (無操作タイムアウトとボタン入力)
void screen_gameover_update(bool lbtn, bool rbtn);

#endif // SCREEN_GAMEOVER_H
