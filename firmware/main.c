#include "config.h"
#include "game.h"

#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/interrupt.h"

// いずれかのボタンが押されているか
static bool is_any_button_pressed(void) {
    return (LBTN_GetValue() == BUTTON_ACTIVE_LEVEL) || (RBTN_GetValue() == BUTTON_ACTIVE_LEVEL);
}

void device_halt(void) {
    INTERRUPT_GlobalInterruptDisable();
    INTERRUPT_PeripheralInterruptDisable();
    PIE0bits.IOCIE = 0;
    TMR0_Stop();
    TMR0_TMRInterruptDisable();
    PWM6CONbits.PWM6EN = 0;
    I2C1_Deinitialize();
    while (1) {
        SLEEP();
        NOP();
    }
}

void main(void) {
    SYSTEM_Initialize();
    TMR0_Stop();
    TMR0_TMRInterruptDisable();
    // MCC のバス衝突割り込みは登録された関数を直接呼ぶ
    I2C1_CallbackRegister(device_halt);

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
                // 再確認からスリープまでの押下を割り込み処理で消さない。
                // GIE が 0 でも有効な IOC で復帰する。
                INTERRUPT_GlobalInterruptDisable();
                if (!is_any_button_pressed()) {
                    SLEEP();
                    NOP();
                }
                INTERRUPT_GlobalInterruptEnable();
            }
        } else {
            game_update();
        }
    }
}
