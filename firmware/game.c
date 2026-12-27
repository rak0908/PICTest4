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
    uint8_t frames; // 鳴らすフレーム数
} SoundDef;

static const SoundDef sound_table[] = {
    [SOUND_BEEP]      = {SOUND_PERIOD_NORMAL, SOUND_DUTY(SOUND_PERIOD_NORMAL), SOUND_FRAMES(SOUND_DURATION_SHORT_MS)},
    [SOUND_GAME_OVER] = {SOUND_PERIOD_NORMAL, SOUND_DUTY(SOUND_PERIOD_NORMAL), SOUND_FRAMES(SOUND_DURATION_LONG_MS)},
    [SOUND_CLEAR]     = {SOUND_PERIOD_HIGH,   SOUND_DUTY(SOUND_PERIOD_HIGH),   SOUND_FRAMES(SOUND_DURATION_CLEAR_MS)},
};

static GameState current_state = GAME_STATE_SLEEP;
static uint16_t idle_frames;
static uint8_t sound_frames_left = 0; // 効果音の残りフレーム数

// 効果音を止める
static void game_stop_sound(void) {
    PWM6_LoadDutyValue(0);
    PWM6CONbits.PWM6EN = 0;
    sound_frames_left = 0;
}

void game_init(void) {
    oled_init();
    game_stop_sound();
    idle_frames = 0;
    current_state = GAME_STATE_SLEEP;
}

void game_update(void) {
    bool lbtn = (LBTN_GetValue() == BUTTON_ACTIVE_LEVEL);
    bool rbtn = (RBTN_GetValue() == BUTTON_ACTIVE_LEVEL);

    if (lbtn || rbtn) {
        idle_frames = 0;
    } else if (++idle_frames >= IDLE_TIMEOUT_FRAMES) {
        game_set_state(GAME_STATE_SLEEP);
        return;
    }

    // 画面の更新より先に残り時間を減らし、このフレームで鳴らし始めた音を即停止しないようにする
    if (sound_frames_left > 0) {
        sound_frames_left--;
        if (sound_frames_left == 0) {
            game_stop_sound();
        }
    }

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
        game_play_sound(SOUND_BEEP);
    }

    switch (new_state) {
        case GAME_STATE_SLEEP:
            game_stop_sound();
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
        idle_frames = 0;
        oled_display_on();
    }
}

void game_play_sound(SoundId id) {
    if ((unsigned int) id >= sizeof(sound_table) / sizeof(sound_table[0])) {
        device_halt();
    }
    const SoundDef *sound = &sound_table[id];

    TMR2_PeriodSet(sound->period);
    TMR2_CounterSet(0);
    PWM6_LoadDutyValue(sound->duty);
    PWM6CONbits.PWM6EN = 1;
    sound_frames_left = sound->frames;
}
