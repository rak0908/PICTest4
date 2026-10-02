#include "config.h"
#include "game.h"

#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/interrupt.h"

// いずれかのボタンが押されているか
static bool is_any_button_pressed(void) {
    return (LBTN_GetValue() == BUTTON_ACTIVE_LEVEL) || (RBTN_GetValue() == BUTTON_ACTIVE_LEVEL);
}

void main(void) {
    SYSTEM_Initialize();

    // I2C通信(割り込み駆動)とボタン変化割り込み(IOC)によるスリープ復帰に必要
    INTERRUPT_GlobalInterruptEnable();
    INTERRUPT_PeripheralInterruptEnable();

    game_init();

    while (1) {
        if (game_get_state() == GAME_STATE_SLEEP) {
            if (is_any_button_pressed()) {
                // チャタリングを除くため、少し待ってから再確認する
                __delay_ms(WAKEUP_DEBOUNCE_MS);
                if (is_any_button_pressed()) {
                    game_set_state(GAME_STATE_TITLE);
                }
            } else {
                // ボタンの変化割り込みで復帰する
                SLEEP();
                NOP(); // SLEEP直後の命令はプリフェッチされるためNOPを置く
            }
        } else {
            game_update();
            __delay_ms(GAME_LOOP_MS);
        }
    }
}
