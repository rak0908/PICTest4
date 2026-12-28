#include "game.h"
#include "oled_driver.h"
#include "screen_title.h"
#include "screen_game.h"
#include "screen_gameover.h"

#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/pwm/pwm6.h"
#include "mcc_generated_files/timer/tmr2.h"

// 効果音の定義
typedef struct {
    uint8_t period; // TMR2の周期値 (音の高さ)
    uint8_t duty;   // PWMデューティ値 (音量)
    uint16_t duration_ms; // 発音時間
} SoundDef;

static const SoundDef sound_table[] = {
    [SOUND_BEEP]      = {SOUND_PERIOD_NORMAL, SOUND_DUTY(SOUND_PERIOD_NORMAL), SOUND_DURATION_SHORT_MS},
    [SOUND_GAME_OVER] = {SOUND_PERIOD_NORMAL, SOUND_DUTY(SOUND_PERIOD_NORMAL), SOUND_DURATION_LONG_MS},
    [SOUND_CLEAR]     = {SOUND_PERIOD_HIGH,   SOUND_DUTY(SOUND_PERIOD_HIGH),   SOUND_DURATION_CLEAR_MS},
};

static GameState current_state = GAME_STATE_SLEEP;
static volatile uint8_t frame_ms_left;
static volatile uint16_t idle_ms_left;
static volatile uint16_t sound_ms_left;

// 1ms ごとに呼ばれる。描画や I2C 通信は割り込み内では行わない。
static void timer_tick(void) {
    if (frame_ms_left > 0) {
        --frame_ms_left;
    }
    if (idle_ms_left > 0 && --idle_ms_left == 0) {
        frame_ms_left = 0;
    }
    if (sound_ms_left > 0 && --sound_ms_left == 0) {
        PWM6CONbits.PWM6EN = 0;
    }
}

static void stop_timer(void) {
    TMR0_TMRInterruptDisable();
    TMR0_Stop();
    PWM6CONbits.PWM6EN = 0;
    PWM6_LoadDutyValue(0);
    sound_ms_left = 0;
}

void game_init(void) {
    stop_timer();
    T0CON1bits.T0CKPS = TICK_PRESCALE_BITS;
    TMR0_PeriodSet(TICK_PERIOD);
    TMR0_PeriodMatchCallbackRegister(timer_tick);
    oled_init();
    current_state = GAME_STATE_SLEEP;
}

void game_update(void) {
    if (frame_ms_left != 0) {
        return;
    }
    bool lbtn = (LBTN_GetValue() == BUTTON_ACTIVE_LEVEL);
    bool rbtn = (RBTN_GetValue() == BUTTON_ACTIVE_LEVEL);

    // 16ビット値の読み書きに割り込ませない。超過時は1回だけ直ちに更新し、
    // 過ぎた回数を取り戻さず、この更新開始から次の周期を数える。
    TMR0_TMRInterruptDisable();
    if (lbtn || rbtn) {
        idle_ms_left = IDLE_TIMEOUT_MS;
    } else if (idle_ms_left == 0) {
        game_set_state(GAME_STATE_SLEEP);
        return;
    }
    frame_ms_left = GAME_LOOP_MS;
    TMR0_TMRInterruptEnable();

    switch (current_state) {
        case GAME_STATE_TITLE:
            screen_title_update(lbtn, rbtn);
            break;
        case GAME_STATE_PLAYING:
            screen_game_update(lbtn, rbtn);
            // 更新中にゲームオーバーへ切り替わった場合は描画しない
            if (current_state == GAME_STATE_PLAYING) {
                screen_game_draw();
            }
            break;
        case GAME_STATE_GAME_OVER:
            screen_gameover_update(lbtn, rbtn);
            break;
        default:
            device_halt();
    }
}

GameState game_get_state(void) {
    return current_state;
}

void game_set_state(GameState new_state) {
    if (current_state == new_state) {
        return;
    }

    bool waking_up = (current_state == GAME_STATE_SLEEP);
    current_state = new_state;

    // スリープからの復帰音
    if (waking_up) {
        TMR0_CounterSet(0);
        PIR0bits.TMR0IF = 0;
        idle_ms_left = IDLE_TIMEOUT_MS;
        frame_ms_left = GAME_LOOP_MS;
        TMR0_Start();
        game_play_sound(SOUND_BEEP);
    }

    switch (new_state) {
        case GAME_STATE_SLEEP:
            stop_timer();
            oled_display_off();
            break;
        case GAME_STATE_TITLE:
            oled_clear();
            screen_title_init();
            break;
        case GAME_STATE_PLAYING:
            oled_clear();
            screen_game_init();
            break;
        case GAME_STATE_GAME_OVER:
            // ゲーム画面を背景に残したまま結果を重ねて表示する
            screen_gameover_init(screen_game_get_score(), screen_game_is_clear());
            break;
        default:
            device_halt();
    }

    // 画面を描き終えてから表示をONにする
    if (waking_up) {
        oled_display_on();
    }
}

void game_play_sound(SoundId id) {
    if ((unsigned int) id >= sizeof(sound_table) / sizeof(sound_table[0])) {
        device_halt();
    }
    const SoundDef *sound = &sound_table[id];

    TMR0_TMRInterruptDisable();
    TMR2_PeriodSet(sound->period);
    TMR2_CounterSet(0);
    PWM6_LoadDutyValue(sound->duty);
    PWM6CONbits.PWM6EN = 1;
    sound_ms_left = sound->duration_ms;
    TMR0_TMRInterruptEnable();
}
