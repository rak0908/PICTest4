#ifndef CONFIG_H
#define CONFIG_H

#include <xc.h>

#include "mcc_generated_files/system/clock.h"

// 回復不能な異常では再試行せず、リセットまで停止する
void device_halt(void);

// ---- 画面 (SSD1306を90度回転) ----
#define PHYSICAL_WIDTH 128
#define PHYSICAL_HEIGHT 64
#define LOGICAL_WIDTH PHYSICAL_HEIGHT
#define LOGICAL_HEIGHT PHYSICAL_WIDTH

#define SCORE_LABEL "SCORE:"
#define SCORE_DIGITS 4

// 色
#define COLOR_BLACK 0
#define COLOR_WHITE 1

// ---- ボタン ----
// ボタンは内部プルアップのアクティブLow (押すと0)
#define BUTTON_ACTIVE_LEVEL 0

// ---- タイミング ----
// MCC の TMR0 は Fosc/4、8ビット、ポストスケーラ 1:1。
// 動作中はプリスケーラを 1:32 にして 250 カウントごとに割り込む。
#define TICK_PRESCALE_BITS 5
#define TICK_PERIOD (_XTAL_FREQ / 4UL / (1UL << TICK_PRESCALE_BITS) / 1000UL - 1UL)

// 描画と転送を含む更新周期 (ms)
#define GAME_LOOP_MS 75
// ミリ秒をメインループのフレーム数に変換する (切り上げ)
#define MS_TO_FRAMES(ms) (((ms) + GAME_LOOP_MS - 1) / GAME_LOOP_MS)

// 無操作でスリープへ移行するまでの時間 (ms)
#define IDLE_TIMEOUT_MS 30000UL

// 画面遷移直後にボタン入力を受け付けない時間 (ms)
#define INPUT_DELAY_MS 1000
#define INPUT_DELAY_FRAMES MS_TO_FRAMES(INPUT_DELAY_MS)

// スリープ復帰時のチャタリング除去待ち時間 (ms)
#define WAKEUP_DEBOUNCE_MS 10

// ---- サウンド ----
// TMR2 は Fosc/4、プリスケーラ 1:64。周期を最も近いカウント数に丸める
#define SOUND_TIMER_HZ (_XTAL_FREQ / 4UL / 64UL)
#define SOUND_PERIOD(hz) ((SOUND_TIMER_HZ + (hz) / 2) / (hz) - 1)
#define SOUND_PERIOD_NORMAL SOUND_PERIOD(1000UL)
#define SOUND_PERIOD_HIGH SOUND_PERIOD(2000UL)
// PWM のデューティ分解能は周期カウントの4倍。音量は8%
#define SOUND_DUTY(period) ((((period) + 1) * 4 * 8 + 50) / 100)

// 発音時間 (ms)
#define SOUND_DURATION_SHORT_MS 20
#define SOUND_DURATION_LONG_MS 80
#define SOUND_DURATION_CLEAR_MS 300

#endif // CONFIG_H
