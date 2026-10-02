#include "screen_gameover.h"
#include "game.h"
#include "oled_driver.h"

static uint16_t frame_count; // ゲームオーバー画面に入ってからのフレーム数

// 文字の背景を黒く塗る
static void clear_text_background(int16_t x, int16_t y, int16_t width) {
    oled_fill_rect(x - GAMEOVER_BG_MARGIN, y - GAMEOVER_BG_MARGIN,
                   width + GAMEOVER_BG_MARGIN * 2, GAMEOVER_TEXT_HEIGHT + GAMEOVER_BG_MARGIN * 2,
                   COLOR_BLACK);
}

void screen_gameover_init(uint16_t score, bool is_clear) {
    frame_count = 0;
    game_play_sound(is_clear ? SOUND_CLEAR : SOUND_GAME_OVER);

    clear_text_background(GAMEOVER_POS_X, GAMEOVER_POS_Y, GAMEOVER_INFO_WIDTH);
    clear_text_background(GAMEOVER_MSG_POS_X, GAMEOVER_MSG_POS_Y, GAMEOVER_MSG_WIDTH);

    oled_draw_string(GAMEOVER_POS_X, GAMEOVER_POS_Y, is_clear ? GAMEOVER_TEXT_CLEAR : GAMEOVER_TEXT_OVER);
    oled_draw_string(GAMEOVER_POS_X, GAMEOVER_SCORE_POS_Y, GAMEOVER_SCORE_LABEL);
    oled_draw_uint(GAMEOVER_SCORE_VALUE_POS_X, GAMEOVER_SCORE_POS_Y, score, GAMEOVER_SCORE_DIGITS);

    oled_draw_string(GAMEOVER_MSG_POS_X, GAMEOVER_MSG_POS_Y, GAMEOVER_MSG_RETRY);
    oled_draw_string(GAMEOVER_MSG_POS_X, GAMEOVER_MSG_POS_Y + OLED_LINE_PITCH, GAMEOVER_MSG_TITLE);

    oled_update_screen();
}

void screen_gameover_update(bool lbtn, bool rbtn) {
    frame_count++;

    if (frame_count >= IDLE_TIMEOUT_FRAMES) {
        game_set_state(GAME_STATE_SLEEP);
        return;
    }
    if (frame_count < INPUT_DELAY_FRAMES) {
        return;
    }

    // 同時押しの場合はタイトルへ戻る
    if (rbtn) {
        game_play_sound(SOUND_BEEP);
        game_set_state(GAME_STATE_TITLE);
    } else if (lbtn) {
        game_play_sound(SOUND_BEEP);
        game_set_state(GAME_STATE_PLAYING);
    }
}
