#ifndef CONFIG_H
#define CONFIG_H

#include <xc.h>

// ---- システムクロック ----
// __delay_ms() / __delay_us() の基準周波数 (MCCのクロック設定 HFINTOSC 32MHz と一致させること)
#define _XTAL_FREQ 32000000UL

// ---- 画面 ----
// OLED(128x64)を90度回転させて縦長で使うときの論理画面サイズ
#define LOGICAL_WIDTH 64
#define LOGICAL_HEIGHT 128

// 色
#define COLOR_BLACK 0
#define COLOR_WHITE 1

// ---- ボタン ----
// ボタンは内部プルアップのアクティブLow (押すと0)
#define BUTTON_ACTIVE_LEVEL 0

// ---- タイミング ----
// メインループ1周あたりの待ち時間 (ms)
#define GAME_LOOP_MS 75
// ミリ秒をメインループのフレーム数に変換する (切り上げ)
#define MS_TO_FRAMES(ms) (((ms) + GAME_LOOP_MS - 1) / GAME_LOOP_MS)

// 無操作でスリープへ移行するまでの時間 (ms)
#define IDLE_TIMEOUT_MS 30000UL
#define IDLE_TIMEOUT_FRAMES MS_TO_FRAMES(IDLE_TIMEOUT_MS)

// 画面遷移直後にボタン入力を受け付けない時間 (ms)
#define INPUT_DELAY_MS 1000
#define INPUT_DELAY_FRAMES MS_TO_FRAMES(INPUT_DELAY_MS)

// スリープ復帰時のチャタリング除去待ち時間 (ms)
#define WAKEUP_DEBOUNCE_MS 10

// ---- サウンド ----
// TMR2の周期値 (PWM周波数 = 32MHz / 4 / 64 / (周期値 + 1))
#define SOUND_PERIOD_NORMAL 124 // 約1kHz (MCCの初期設定値と同じ)
#define SOUND_PERIOD_HIGH 62    // 約2kHz

// PWMデューティ値 (音量。どちらも周期の約8%)
#define SOUND_DUTY_NORMAL 40
#define SOUND_DUTY_HIGH 20

// 発音時間 (ms)
#define SOUND_DURATION_SHORT_MS 20
#define SOUND_DURATION_LONG_MS 80
#define SOUND_DURATION_CLEAR_MS 300

// 発音時間をフレーム数に変換する (切り捨て。ただし最低1フレームは鳴らす)
#define SOUND_FRAMES(ms) (((ms) < GAME_LOOP_MS) ? 1 : ((ms) / GAME_LOOP_MS))

#endif // CONFIG_H
