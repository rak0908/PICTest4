#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

// 実機の入口と非公開の衝突処理を、製品用の公開関数を増やさずに検査する
#define main firmware_main
#include "main.c"
#undef main
#include "screen_game.c"

Buttons PORTCbits = {1, 1};
Interrupts INTCONbits;
PinInterrupt PIE0bits;
Sound PWM6CONbits;
Prescaler T0CON1bits;
TimerFlag PIR0bits;
static void (*tick)(void);
static bool counting, timer_irq;
static unsigned transfer_ms;
static jmp_buf slept;
static void (*collision)(void);
static unsigned writes, data_bytes, duty;
static bool rejected, stuck, stopped;
static i2c_host_error_t error;
static uint8_t display[LOGICAL_WIDTH / 8][LOGICAL_HEIGHT];
static unsigned page, column;
static bool powered;

void SYSTEM_Initialize(void) { PIE0bits.IOCIE = 1; }
void TMR0_Start(void) { counting = true; }
void TMR0_Stop(void) { counting = false; }
void TMR0_TMRInterruptEnable(void) { timer_irq = true; }
void TMR0_TMRInterruptDisable(void) { timer_irq = false; }
void TMR0_CounterSet(uint8_t value) { assert(!counting && value == 0); }
void TMR0_PeriodSet(uint8_t period) {
    assert(!counting && (period + 1UL) * (1UL << T0CON1bits.T0CKPS) == _XTAL_FREQ / 4000UL);
}
void TMR0_PeriodMatchCallbackRegister(void (*callback)(void)) { tick = callback; }

static void elapse(unsigned ms) {
    assert(tick && counting && timer_irq && INTCONbits.GIE && INTCONbits.PEIE);
    while (ms--) tick();
}

static void next_frame(void) {
    elapse(GAME_LOOP_MS);
    game_update();
}

void TMR2_PeriodSet(uint8_t value) { assert(value == SOUND_PERIOD_NORMAL || value == SOUND_PERIOD_HIGH); }
void TMR2_CounterSet(uint8_t value) { assert(value == 0); }
void PWM6_LoadDutyValue(uint16_t value) { duty = value; }
void I2C1_CallbackRegister(void (*f)(void)) { collision = f; }
void I2C1_Deinitialize(void) { stopped = true; }
bool I2C1_IsBusy(void) { return stuck && writes > 0; }
i2c_host_error_t I2C1_ErrorGet(void) { return error; }
void test_sleep(void) {
    assert(!INTCONbits.GIE && !counting && !timer_irq);
    longjmp(slept, 1);
}

bool I2C1_Write(uint16_t address, uint8_t *bytes, size_t size) {
    if (transfer_ms) {
        elapse(transfer_ms);
        transfer_ms = 0;
    }
    writes++;
    assert(address == 0x3c && size > 1);
    if (rejected) return false;
    if (bytes[0] == 0x40) {
        assert(page < sizeof(display) / sizeof(display[0]) && column + size - 1 <= LOGICAL_HEIGHT);
        memcpy(&display[page][column], bytes + 1, size - 1);
        data_bytes += size - 1;
    } else {
        assert(bytes[0] == 0);
        if ((bytes[1] & 0xf0) == 0xb0) {
            assert(size == 4);
            page = bytes[1] & 0xf;
            column = (bytes[3] & 0xf) * 16 + bytes[2];
        } else {
            powered = bytes[size - 1] == 0xaf;
        }
    }
    return true;
}

static bool lit(int x, int y) {
    return (display[x / 8][LOGICAL_HEIGHT - 1 - y] & (1u << (x % 8))) != 0;
}

// I2C 転送中もタイマーだけは動き続ける。
#define FULL_TRANSFER_MS 42
#define DIFF_TRANSFER_MS 8
#define OVERRUN_MS 170
#define SHORT_MS 20
#define LONG_MS 80
#define CLEAR_MS 300
#define FRAME_MS 75
#define IDLE_MS 30000

static void check_sound(SoundId id, unsigned duration) {
    game_play_sound(id);
    elapse(duration - 1);
    assert(PWM6CONbits.PWM6EN);
    elapse(1);
    assert(!PWM6CONbits.PWM6EN);
}

static void test_power(void) {
    if (!setjmp(slept)) firmware_main();
    assert(collision && !stopped && PIE0bits.IOCIE && !powered && !data_bytes);
    assert(game_get_state() == GAME_STATE_SLEEP);
    // スリープで抜けたメインループの復帰処理を再現する。
    INTERRUPT_GlobalInterruptEnable();
    PIR0bits.TMR0IF = 1;
    transfer_ms = FULL_TRANSFER_MS;
    game_set_state(GAME_STATE_TITLE);
    assert(powered && data_bytes == sizeof(display) && duty == SOUND_DUTY(SOUND_PERIOD_NORMAL));
    assert(!PIR0bits.TMR0IF && !PWM6CONbits.PWM6EN);
    PORTCbits.RC0 = 0;
    elapse(FRAME_MS - FULL_TRANSFER_MS - 1);
    game_update();
    elapse(1);
    game_update();
    for (unsigned i = 1; i < INPUT_DELAY_FRAMES - 1; ++i) next_frame();
    assert(game_get_state() == GAME_STATE_TITLE);
    transfer_ms = OVERRUN_MS;
    next_frame();
    assert(game_get_state() == GAME_STATE_PLAYING && !PWM6CONbits.PWM6EN);
    PORTCbits.RC0 = 1;
    int start_y = ball.y;
    transfer_ms = DIFF_TRANSFER_MS;
    game_update();
    assert(ball.y != start_y && transfer_ms == 0);
    int moved_y = ball.y;
    game_update();
    elapse(FRAME_MS - DIFF_TRANSFER_MS - 1);
    game_update();
    assert(ball.y == moved_y);
    elapse(1);
    game_update();
    assert(ball.y != moved_y);

    check_sound(SOUND_BEEP, SHORT_MS);
    check_sound(SOUND_GAME_OVER, LONG_MS);
    check_sound(SOUND_CLEAR, CLEAR_MS);
    game_play_sound(SOUND_BEEP);
    elapse(SHORT_MS - 1);
    check_sound(SOUND_CLEAR, CLEAR_MS);

    // 通常の更新で無操作期限の直前まで進め、押下から再計時する。
    PORTCbits.RC5 = 0;
    game_update();
    PORTCbits.RC5 = 1;
    for (unsigned i = 1; i < IDLE_MS / FRAME_MS; ++i) {
        ball.y = BALL_INITIAL_Y;
        ball.vy = -BALL_SPEED;
        next_frame();
    }
    assert(game_get_state() == GAME_STATE_PLAYING);
    elapse(FRAME_MS);
    // 期限で押下した後は、描画が遅れても30秒で消灯する。
    PORTCbits.RC5 = 0;
    game_update();
    PORTCbits.RC5 = 1;
    elapse(IDLE_MS - 1);
    game_update();
    assert(game_get_state() == GAME_STATE_PLAYING);
    elapse(1);
    game_update();
    assert(game_get_state() == GAME_STATE_SLEEP && !powered && !PWM6CONbits.PWM6EN);
    assert(!counting && !timer_irq);
}

static void test_collisions(void) {
    game_set_state(GAME_STATE_TITLE);
    game_set_state(GAME_STATE_PLAYING);
    assert(BLOCK_X(BLOCK_COLS - 1) + BLOCK_WIDTH <= GAME_AREA_END_X);
    assert(BLOCK_X(0) >= GAME_AREA_START_X);
    for (int side = -1; side <= 1; side += 2) {
        int edge = side < 0 ? BALL_MIN_X : BALL_MAX_X;
        ball = (Ball){edge - side * BALL_SPEED, BALL_INITIAL_Y, side * BALL_SPEED, -BALL_SPEED};
        update_ball();
        assert(ball.x == edge && ball.vx == side * BALL_SPEED);
        update_ball();
        assert(ball.x == edge && ball.vx == -side * BALL_SPEED);
    }
    paddle_x = PADDLE_MIN_X;
    move_paddle(true, true);
    assert(paddle_x == PADDLE_MIN_X);
    ball = (Ball){paddle_x + BALL_HALF, PADDLE_Y - BALL_HALF, BALL_SPEED, BALL_SPEED};
    update_ball();
    assert(ball.vy < 0 && ball.y == PADDLE_Y - BALL_HALF);
    ball = (Ball){paddle_x + BALL_HALF, PADDLE_Y + BALL_SPEED, BALL_SPEED, -BALL_SPEED};
    update_ball();
    assert(ball.vy < 0);
    ball.y = BALL_MAX_Y;
    ball.vy = BALL_SPEED;
    update_ball();
    assert(game_get_state() == GAME_STATE_GAME_OVER && !screen_game_is_clear());
    PORTCbits.RC5 = 0;
    for (unsigned i = 0; i < INPUT_DELAY_FRAMES; ++i) next_frame();
    PORTCbits.RC5 = 1;
    assert(game_get_state() == GAME_STATE_PLAYING);
}

// 全初期位置と左右の初速を試す。パドルで追い続けても終わらない軌道と壁抜けを検出する
#define MAX_STEPS 50000
static void test_clear(void) {
    for (int x = BALL_MIN_X; x <= BALL_MAX_X; ++x) {
        for (int direction = -1; direction <= 1; direction += 2) {
            game_set_state(GAME_STATE_PLAYING);
            ball.x = x;
            ball.vx = direction * BALL_SPEED;
            for (int i = 0; i < MAX_STEPS && game_get_state() == GAME_STATE_PLAYING; ++i) {
                int delta = ball.x + ball.vx - (paddle_x + PADDLE_WIDTH / 2);
                screen_game_update(delta < -PADDLE_SPEED / 2, delta > PADDLE_SPEED / 2);
                assert(ball.x >= BALL_MIN_X && ball.x <= BALL_MAX_X);
                assert(ball.y >= BALL_MIN_Y && ball.y <= BALL_MAX_Y);
                if (game_get_state() == GAME_STATE_PLAYING) screen_game_draw();
            }
            assert(game_get_state() == GAME_STATE_GAME_OVER && screen_game_is_clear());
            assert(score == BLOCK_COUNT && prev_score == score);
            assert(!lit(BLOCK_X(hit_col), BLOCK_Y(hit_row)));
        }
    }
    assert(duty == SOUND_DUTY(SOUND_PERIOD_HIGH));
    PORTCbits.RC0 = 0;
    for (unsigned i = 0; i < INPUT_DELAY_FRAMES; ++i) next_frame();
    PORTCbits.RC0 = 1;
    assert(game_get_state() == GAME_STATE_TITLE);
}

static void test_faults(void) {
    enum { REJECT, NACK, TIMEOUT, COLLISION, BAD_CHAR, BAD_DIGITS, OVERFLOW };
    for (volatile int reason = REJECT; reason <= OVERFLOW; ++reason) {
        stopped = false;
        writes = 0;
        rejected = reason == REJECT;
        stuck = reason == TIMEOUT;
        error = reason == NACK ? I2C_ERROR_DATA_NACK : I2C_ERROR_NONE;
        if (!setjmp(slept)) {
            switch (reason) {
                case COLLISION: collision(); break;
                case BAD_CHAR: oled_draw_string(0, 0, "\n"); break;
                case BAD_DIGITS: oled_draw_uint(0, 0, 1, 6); break;
                case OVERFLOW: oled_draw_uint(0, 0, 10, 1); break;
                default: oled_update_screen(); break;
            }
            assert(false);
        }
        assert(stopped && !PWM6CONbits.PWM6EN && !PIE0bits.IOCIE);
        assert(writes == (reason <= TIMEOUT ? 1u : 0u));
    }
}

int main(void) {
    test_power();
    test_collisions();
    test_clear();
    test_faults();
    puts("firmware OK");
}
