#include "screen_game.h"
#include "game.h"
#include <stdlib.h>

// ブロックの左上座標
#define BLOCK_X(col) (BLOCK_ORIGIN_X + (int16_t) (col) * BLOCK_PITCH_X)
#define BLOCK_Y(row) (BLOCK_ORIGIN_Y + (int16_t) (row) * BLOCK_PITCH_Y)

// ボールの左上座標
#define BALL_LEFT(b) ((b).x - BALL_HALF)
#define BALL_TOP(b) ((b).y - BALL_HALF)

typedef struct {
    int16_t x;  // 中心X座標
    int16_t y;  // 中心Y座標
    int8_t vx;  // 1フレームあたりのX移動量
    int8_t vy;  // 1フレームあたりのY移動量
} Ball;

static Ball ball;
static Ball prev_ball;             // 前回描画したときのボール
static int16_t paddle_x;
static int16_t prev_paddle_x;      // 前回描画したときのパドル位置
static uint16_t block_rows[BLOCK_ROWS]; // 行ごとの残りブロック (ビットcが列cに対応)
static uint8_t blocks_left;        // 残りブロック数
static uint16_t score;
static uint16_t prev_score;        // 前回描画したときのスコア
static bool block_hit;             // このフレームでブロックを壊したか
static uint8_t hit_col;            // 壊したブロックの列
static uint8_t hit_row;            // 壊したブロックの行

// 2つの矩形が重なっているか
static bool rects_overlap(int16_t x1, int16_t y1, int16_t w1, int16_t h1,
                          int16_t x2, int16_t y2, int16_t w2, int16_t h2) {
    return x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2;
}

// 座標範囲 [lo, hi] に重なりうるブロックの番号範囲を求める (該当なしなら false)
static bool block_index_range(int16_t lo, int16_t hi, int16_t origin, uint8_t pitch, uint8_t count,
                              uint8_t *first, uint8_t *last) {
    if (hi < origin) {
        return false;
    }
    int16_t first_index = (lo < origin) ? 0 : (lo - origin) / pitch;
    int16_t last_index = (hi - origin) / pitch;
    if (first_index >= count) {
        return false;
    }
    if (last_index >= count) {
        last_index = count - 1;
    }
    *first = (uint8_t) first_index;
    *last = (uint8_t) last_index;
    return true;
}

// 指定矩形に重なるブロックの列・行範囲を求める (該当なしなら false)
static bool blocks_in_rect(int16_t x, int16_t y, int16_t w, int16_t h,
                           uint8_t *col_first, uint8_t *col_last, uint8_t *row_first, uint8_t *row_last) {
    return block_index_range(x, x + w - 1, BLOCK_ORIGIN_X, BLOCK_PITCH_X, BLOCK_COLS, col_first, col_last)
        && block_index_range(y, y + h - 1, BLOCK_ORIGIN_Y, BLOCK_PITCH_Y, BLOCK_ROWS, row_first, row_last);
}

static bool block_exists(uint8_t col, uint8_t row) {
    return (block_rows[row] & (1u << col)) != 0;
}

static void draw_walls(void) {
    oled_fill_rect(0, WALL_TOP_Y, LOGICAL_WIDTH, WALL_THICKNESS, COLOR_WHITE);
    oled_fill_rect(0, WALL_BOTTOM_Y, LOGICAL_WIDTH, WALL_THICKNESS, COLOR_WHITE);
    oled_fill_rect(WALL_LEFT_X, WALL_TOP_Y, WALL_THICKNESS, WALL_SIDE_HEIGHT, COLOR_WHITE);
    oled_fill_rect(WALL_RIGHT_X, WALL_TOP_Y, WALL_THICKNESS, WALL_SIDE_HEIGHT, COLOR_WHITE);
}

// 指定矩形を黒で消す。壁に掛かっていた場合は壁を描き直す
static void erase_rect(int16_t x, int16_t y, int16_t w, int16_t h) {
    oled_fill_rect(x, y, w, h, COLOR_BLACK);
    if (x <= WALL_LEFT_X || x + w > WALL_RIGHT_X || y <= WALL_TOP_Y || y + h > WALL_BOTTOM_Y) {
        draw_walls();
    }
}

// 指定矩形に重なっている残りブロックを描き直す
static void redraw_blocks_in_rect(int16_t x, int16_t y, int16_t w, int16_t h) {
    uint8_t col_first, col_last, row_first, row_last;

    if (!blocks_in_rect(x, y, w, h, &col_first, &col_last, &row_first, &row_last)) {
        return;
    }
    for (uint8_t row = row_first; row <= row_last; row++) {
        for (uint8_t col = col_first; col <= col_last; col++) {
            if (block_exists(col, row)
                    && rects_overlap(x, y, w, h, BLOCK_X(col), BLOCK_Y(row), BLOCK_WIDTH, BLOCK_HEIGHT)) {
                oled_fill_rect(BLOCK_X(col), BLOCK_Y(row), BLOCK_WIDTH, BLOCK_HEIGHT, COLOR_WHITE);
            }
        }
    }
}

// ボールとブロックの衝突を判定し、当たったブロックを1つ壊して反射させる
static void check_block_hit(void) {
    int16_t ball_left = BALL_LEFT(ball);
    int16_t ball_top = BALL_TOP(ball);
    uint8_t col_first, col_last, row_first, row_last;

    if (!blocks_in_rect(ball_left, ball_top, BALL_SIZE, BALL_SIZE, &col_first, &col_last, &row_first, &row_last)) {
        return;
    }

    for (uint8_t row = row_first; row <= row_last; row++) {
        for (uint8_t col = col_first; col <= col_last; col++) {
            if (!block_exists(col, row)) {
                continue;
            }
            int16_t block_x = BLOCK_X(col);
            int16_t block_y = BLOCK_Y(row);
            if (!rects_overlap(ball_left, ball_top, BALL_SIZE, BALL_SIZE,
                               block_x, block_y, BLOCK_WIDTH, BLOCK_HEIGHT)) {
                continue;
            }

            block_rows[row] &= (uint16_t) ~(1u << col);
            blocks_left--;
            score++;
            block_hit = true;
            hit_col = col;
            hit_row = row;

            // 移動前にいた側の面へ戻す。壁際でブロックの反対側へ押し出さない。
            int16_t face_x = (ball.vx > 0) ? block_x - BALL_HALF : block_x + BLOCK_WIDTH + BALL_HALF;
            int16_t face_y = (ball.vy > 0) ? block_y - BALL_HALF : block_y + BLOCK_HEIGHT + BALL_HALF;
            int16_t depth_x = (ball.vx > 0) ? ball.x - face_x : face_x - ball.x;
            int16_t depth_y = (ball.vy > 0) ? ball.y - face_y : face_y - ball.y;
            if (depth_x < depth_y && face_x >= BALL_MIN_X && face_x <= BALL_MAX_X) {
                ball.x = face_x;
                ball.vx = -ball.vx;
            } else {
                ball.y = face_y;
                ball.vy = -ball.vy;
            }

            if (blocks_left == 0) {
                screen_game_draw();
                game_set_state(GAME_STATE_GAME_OVER);
            } else {
                game_play_sound(SOUND_BEEP);
            }
            return;
        }
    }
}

// ボールを移動し、壁・パドル・ブロックとの衝突を処理する
static void update_ball(void) {
    ball.x += ball.vx;
    ball.y += ball.vy;

    if (ball.y < BALL_MIN_Y) {
        ball.y = BALL_MIN_Y;
        ball.vy = -ball.vy;
        game_play_sound(SOUND_BEEP);
    } else if (ball.y > BALL_MAX_Y) {
        // 下に落ちたらゲームオーバー
        game_set_state(GAME_STATE_GAME_OVER);
        return;
    }

    if (ball.x < BALL_MIN_X) {
        ball.x = BALL_MIN_X;
        ball.vx = -ball.vx;
        game_play_sound(SOUND_BEEP);
    } else if (ball.x > BALL_MAX_X) {
        ball.x = BALL_MAX_X;
        ball.vx = -ball.vx;
        game_play_sound(SOUND_BEEP);
    }

    // 下降中にパドル上面を通過したフレームだけ反射する
    if (ball.vy > 0 && ball.y + BALL_HALF - ball.vy <= PADDLE_Y
            && ball.y + BALL_HALF > PADDLE_Y
            && BALL_LEFT(ball) < paddle_x + PADDLE_WIDTH && ball.x + BALL_HALF > paddle_x) {
        ball.vy = -ball.vy;
        ball.y = PADDLE_Y - BALL_HALF;
        game_play_sound(SOUND_BEEP);
    }

    check_block_hit();
}

static void move_paddle(bool lbtn, bool rbtn) {
    if (lbtn == rbtn) {
        return;
    }
    if (lbtn) {
        paddle_x -= PADDLE_SPEED;
        if (paddle_x < PADDLE_MIN_X) {
            paddle_x = PADDLE_MIN_X;
        }
    } else {
        paddle_x += PADDLE_SPEED;
        if (paddle_x > PADDLE_MAX_X) {
            paddle_x = PADDLE_MAX_X;
        }
    }
}

void screen_game_init(void) {
    paddle_x = PADDLE_INITIAL_X;

    ball.x = BALL_MIN_X + rand() % (BALL_MAX_X - BALL_MIN_X + 1);
    ball.y = BALL_INITIAL_Y;
    ball.vx = (rand() % 2 == 0) ? -BALL_SPEED : BALL_SPEED;
    ball.vy = -BALL_SPEED;

    for (uint8_t row = 0; row < BLOCK_ROWS; row++) {
        block_rows[row] = BLOCK_ROW_FULL;
    }
    blocks_left = BLOCK_COUNT;
    score = 0;
    block_hit = false;

    draw_walls();
    oled_draw_string(SCORE_LABEL_POS_X, SCORE_POS_Y, SCORE_LABEL);
    oled_draw_uint(SCORE_VALUE_POS_X, SCORE_POS_Y, score, SCORE_DIGITS);
    for (uint8_t row = 0; row < BLOCK_ROWS; row++) {
        for (uint8_t col = 0; col < BLOCK_COLS; col++) {
            oled_fill_rect(BLOCK_X(col), BLOCK_Y(row), BLOCK_WIDTH, BLOCK_HEIGHT, COLOR_WHITE);
        }
    }
    oled_fill_rect(paddle_x, PADDLE_Y, PADDLE_WIDTH, PADDLE_HEIGHT, COLOR_WHITE);
    oled_fill_rect(BALL_LEFT(ball), BALL_TOP(ball), BALL_SIZE, BALL_SIZE, COLOR_WHITE);
    oled_update_screen();

    prev_ball = ball;
    prev_paddle_x = paddle_x;
    prev_score = score;
}

void screen_game_update(bool lbtn, bool rbtn) {
    move_paddle(lbtn, rbtn);
    update_ball();
}

void screen_game_draw(void) {
    if (score != prev_score) {
        oled_draw_uint(SCORE_VALUE_POS_X, SCORE_POS_Y, score, SCORE_DIGITS);
        oled_update_rect(SCORE_VALUE_POS_X, SCORE_POS_Y, SCORE_VALUE_WIDTH, SCORE_VALUE_HEIGHT);
        prev_score = score;
    }

    if (block_hit) {
        erase_rect(BLOCK_X(hit_col), BLOCK_Y(hit_row), BLOCK_WIDTH, BLOCK_HEIGHT);
        oled_update_rect(BLOCK_X(hit_col), BLOCK_Y(hit_row), BLOCK_WIDTH, BLOCK_HEIGHT);
        block_hit = false;
    }

    if (paddle_x != prev_paddle_x) {
        oled_fill_rect(prev_paddle_x, PADDLE_Y, PADDLE_WIDTH, PADDLE_HEIGHT, COLOR_BLACK);
        oled_fill_rect(paddle_x, PADDLE_Y, PADDLE_WIDTH, PADDLE_HEIGHT, COLOR_WHITE);

        int16_t left = (prev_paddle_x < paddle_x) ? prev_paddle_x : paddle_x;
        int16_t right = (prev_paddle_x > paddle_x) ? prev_paddle_x : paddle_x;
        oled_update_rect(left, PADDLE_Y, right - left + PADDLE_WIDTH, PADDLE_HEIGHT);
        prev_paddle_x = paddle_x;
    }

    if (ball.x != prev_ball.x || ball.y != prev_ball.y) {
        int16_t prev_left = BALL_LEFT(prev_ball);
        int16_t prev_top = BALL_TOP(prev_ball);
        int16_t left = BALL_LEFT(ball);
        int16_t top = BALL_TOP(ball);

        // 前の位置を消し、重なっていたブロックを描き直してから新しい位置に描く
        erase_rect(prev_left, prev_top, BALL_SIZE, BALL_SIZE);
        redraw_blocks_in_rect(prev_left, prev_top, BALL_SIZE, BALL_SIZE);
        oled_fill_rect(left, top, BALL_SIZE, BALL_SIZE, COLOR_WHITE);

        // 前後の位置をまとめて転送する
        int16_t min_x = (prev_left < left) ? prev_left : left;
        int16_t max_x = (prev_left > left) ? prev_left : left;
        int16_t min_y = (prev_top < top) ? prev_top : top;
        int16_t max_y = (prev_top > top) ? prev_top : top;
        oled_update_rect(min_x, min_y, max_x - min_x + BALL_SIZE, max_y - min_y + BALL_SIZE);
        prev_ball = ball;
    }
}

uint16_t screen_game_get_score(void) {
    return score;
}

bool screen_game_is_clear(void) {
    return blocks_left == 0;
}
