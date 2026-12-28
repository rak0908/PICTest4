#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

// ゲームの状態
typedef enum {
    GAME_STATE_SLEEP,    // スリープ中
    GAME_STATE_TITLE,    // タイトル画面
    GAME_STATE_PLAYING,  // ゲームプレイ中
    GAME_STATE_GAME_OVER // ゲームオーバー画面 (クリア含む)
} GameState;

// 効果音の種類
typedef enum {
    SOUND_BEEP,      // 操作音・衝突音
    SOUND_GAME_OVER, // ゲームオーバー音
    SOUND_CLEAR      // クリア音
} SoundId;

// ゲーム全体を初期化する (起動時に1回だけ呼ぶ)
void game_init(void);

// 期限に達したら1フレーム分の入力・更新・描画を行う (スリープ中以外にメインループから呼ぶ)
void game_update(void);

// 現在のゲーム状態を取得する
GameState game_get_state(void);

// ゲーム状態を切り替え、切り替え先画面の初期化を行う
void game_set_state(GameState new_state);

// 効果音を鳴らす (表示転送中もタイマー割り込みで消音する)
void game_play_sound(SoundId id);

#endif // GAME_H
