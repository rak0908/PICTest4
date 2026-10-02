#ifndef SCREEN_TITLE_H
#define SCREEN_TITLE_H

#include <stdbool.h>
#include "config.h"

// タイトルロゴ (60x11ドット、左右中央に配置)
#define LOGO_WIDTH 60
#define LOGO_HEIGHT 11
#define LOGO_POS_X ((LOGICAL_WIDTH - LOGO_WIDTH) / 2)
#define LOGO_POS_Y 30

// 案内メッセージ
#define TITLE_MSG_POS_X 2
#define TITLE_MSG_POS_Y 80
#define TITLE_MSG_LINE1 "PRESS ANY"
#define TITLE_MSG_LINE2 "BUTTON"

// タイトル画面を初期化して描画する
void screen_title_init(void);

// タイトル画面の1フレーム分の処理 (無操作タイムアウトとボタン入力)
void screen_title_update(bool lbtn, bool rbtn);

#endif // SCREEN_TITLE_H
