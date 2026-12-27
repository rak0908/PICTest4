/**
 * Generated Pins header File
 * 
 * @file pins.h
 * 
 * @defgroup  pinsdriver Pins Driver
 * 
 * @brief This is generated driver header for pins. 
 *        This header file provides APIs for all pins selected in the GUI.
 *
 * @version Driver Version  3.0.0
*/

/*
? [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/

#ifndef PINS_H
#define PINS_H

#include <xc.h>

#define INPUT   1
#define OUTPUT  0

#define HIGH    1
#define LOW     0

#define ANALOG      1
#define DIGITAL     0

#define PULL_UP_ENABLED      1
#define PULL_UP_DISABLED     0

// get/set IO_RA5 aliases
#define SOUND_TRIS                 TRISAbits.TRISA5
#define SOUND_LAT                  LATAbits.LATA5
#define SOUND_PORT                 PORTAbits.RA5
#define SOUND_WPU                  WPUAbits.WPUA5
#define SOUND_OD                   ODCONAbits.ODCA5
#define SOUND_ANS                  ANSELAbits.ANSA5
#define SOUND_SetHigh()            do { LATAbits.LATA5 = 1; } while(0)
#define SOUND_SetLow()             do { LATAbits.LATA5 = 0; } while(0)
#define SOUND_Toggle()             do { LATAbits.LATA5 = ~LATAbits.LATA5; } while(0)
#define SOUND_GetValue()           PORTAbits.RA5
#define SOUND_SetDigitalInput()    do { TRISAbits.TRISA5 = 1; } while(0)
#define SOUND_SetDigitalOutput()   do { TRISAbits.TRISA5 = 0; } while(0)
#define SOUND_SetPullup()          do { WPUAbits.WPUA5 = 1; } while(0)
#define SOUND_ResetPullup()        do { WPUAbits.WPUA5 = 0; } while(0)
#define SOUND_SetPushPull()        do { ODCONAbits.ODCA5 = 0; } while(0)
#define SOUND_SetOpenDrain()       do { ODCONAbits.ODCA5 = 1; } while(0)
#define SOUND_SetAnalogMode()      do { ANSELAbits.ANSA5 = 1; } while(0)
#define SOUND_SetDigitalMode()     do { ANSELAbits.ANSA5 = 0; } while(0)
// get/set IO_RC0 aliases
#define RBTN_TRIS                 TRISCbits.TRISC0
#define RBTN_LAT                  LATCbits.LATC0
#define RBTN_PORT                 PORTCbits.RC0
#define RBTN_WPU                  WPUCbits.WPUC0
#define RBTN_OD                   ODCONCbits.ODCC0
#define RBTN_ANS                  ANSELCbits.ANSC0
#define RBTN_SetHigh()            do { LATCbits.LATC0 = 1; } while(0)
#define RBTN_SetLow()             do { LATCbits.LATC0 = 0; } while(0)
#define RBTN_Toggle()             do { LATCbits.LATC0 = ~LATCbits.LATC0; } while(0)
#define RBTN_GetValue()           PORTCbits.RC0
#define RBTN_SetDigitalInput()    do { TRISCbits.TRISC0 = 1; } while(0)
#define RBTN_SetDigitalOutput()   do { TRISCbits.TRISC0 = 0; } while(0)
#define RBTN_SetPullup()          do { WPUCbits.WPUC0 = 1; } while(0)
#define RBTN_ResetPullup()        do { WPUCbits.WPUC0 = 0; } while(0)
#define RBTN_SetPushPull()        do { ODCONCbits.ODCC0 = 0; } while(0)
#define RBTN_SetOpenDrain()       do { ODCONCbits.ODCC0 = 1; } while(0)
#define RBTN_SetAnalogMode()      do { ANSELCbits.ANSC0 = 1; } while(0)
#define RBTN_SetDigitalMode()     do { ANSELCbits.ANSC0 = 0; } while(0)
#define RC0_SetInterruptHandler  RBTN_SetInterruptHandler
// get/set IO_RC1 aliases
#define SCL_TRIS                 TRISCbits.TRISC1
#define SCL_LAT                  LATCbits.LATC1
#define SCL_PORT                 PORTCbits.RC1
#define SCL_WPU                  WPUCbits.WPUC1
#define SCL_OD                   ODCONCbits.ODCC1
#define SCL_ANS                  ANSELCbits.ANSC1
#define SCL_SetHigh()            do { LATCbits.LATC1 = 1; } while(0)
#define SCL_SetLow()             do { LATCbits.LATC1 = 0; } while(0)
#define SCL_Toggle()             do { LATCbits.LATC1 = ~LATCbits.LATC1; } while(0)
#define SCL_GetValue()           PORTCbits.RC1
#define SCL_SetDigitalInput()    do { TRISCbits.TRISC1 = 1; } while(0)
#define SCL_SetDigitalOutput()   do { TRISCbits.TRISC1 = 0; } while(0)
#define SCL_SetPullup()          do { WPUCbits.WPUC1 = 1; } while(0)
#define SCL_ResetPullup()        do { WPUCbits.WPUC1 = 0; } while(0)
#define SCL_SetPushPull()        do { ODCONCbits.ODCC1 = 0; } while(0)
#define SCL_SetOpenDrain()       do { ODCONCbits.ODCC1 = 1; } while(0)
#define SCL_SetAnalogMode()      do { ANSELCbits.ANSC1 = 1; } while(0)
#define SCL_SetDigitalMode()     do { ANSELCbits.ANSC1 = 0; } while(0)
// get/set IO_RC2 aliases
#define SDA_TRIS                 TRISCbits.TRISC2
#define SDA_LAT                  LATCbits.LATC2
#define SDA_PORT                 PORTCbits.RC2
#define SDA_WPU                  WPUCbits.WPUC2
#define SDA_OD                   ODCONCbits.ODCC2
#define SDA_ANS                  ANSELCbits.ANSC2
#define SDA_SetHigh()            do { LATCbits.LATC2 = 1; } while(0)
#define SDA_SetLow()             do { LATCbits.LATC2 = 0; } while(0)
#define SDA_Toggle()             do { LATCbits.LATC2 = ~LATCbits.LATC2; } while(0)
#define SDA_GetValue()           PORTCbits.RC2
#define SDA_SetDigitalInput()    do { TRISCbits.TRISC2 = 1; } while(0)
#define SDA_SetDigitalOutput()   do { TRISCbits.TRISC2 = 0; } while(0)
#define SDA_SetPullup()          do { WPUCbits.WPUC2 = 1; } while(0)
#define SDA_ResetPullup()        do { WPUCbits.WPUC2 = 0; } while(0)
#define SDA_SetPushPull()        do { ODCONCbits.ODCC2 = 0; } while(0)
#define SDA_SetOpenDrain()       do { ODCONCbits.ODCC2 = 1; } while(0)
#define SDA_SetAnalogMode()      do { ANSELCbits.ANSC2 = 1; } while(0)
#define SDA_SetDigitalMode()     do { ANSELCbits.ANSC2 = 0; } while(0)
// get/set IO_RC5 aliases
#define LBTN_TRIS                 TRISCbits.TRISC5
#define LBTN_LAT                  LATCbits.LATC5
#define LBTN_PORT                 PORTCbits.RC5
#define LBTN_WPU                  WPUCbits.WPUC5
#define LBTN_OD                   ODCONCbits.ODCC5
#define LBTN_ANS                  ANSELCbits.ANSC5
#define LBTN_SetHigh()            do { LATCbits.LATC5 = 1; } while(0)
#define LBTN_SetLow()             do { LATCbits.LATC5 = 0; } while(0)
#define LBTN_Toggle()             do { LATCbits.LATC5 = ~LATCbits.LATC5; } while(0)
#define LBTN_GetValue()           PORTCbits.RC5
#define LBTN_SetDigitalInput()    do { TRISCbits.TRISC5 = 1; } while(0)
#define LBTN_SetDigitalOutput()   do { TRISCbits.TRISC5 = 0; } while(0)
#define LBTN_SetPullup()          do { WPUCbits.WPUC5 = 1; } while(0)
#define LBTN_ResetPullup()        do { WPUCbits.WPUC5 = 0; } while(0)
#define LBTN_SetPushPull()        do { ODCONCbits.ODCC5 = 0; } while(0)
#define LBTN_SetOpenDrain()       do { ODCONCbits.ODCC5 = 1; } while(0)
#define LBTN_SetAnalogMode()      do { ANSELCbits.ANSC5 = 1; } while(0)
#define LBTN_SetDigitalMode()     do { ANSELCbits.ANSC5 = 0; } while(0)
#define RC5_SetInterruptHandler  LBTN_SetInterruptHandler
/**
 * @ingroup  pinsdriver
 * @brief GPIO and peripheral I/O initialization
 * @param none
 * @return none
 */
void PIN_MANAGER_Initialize (void);

/**
 * @ingroup  pinsdriver
 * @brief Interrupt on Change Handling routine
 * @param none
 * @return none
 */
void PIN_MANAGER_IOC(void);

/**
 * @ingroup  pinsdriver
 * @brief Interrupt on Change Handler for the RBTN pin functionality
 * @param none
 * @return none
 */
void RBTN_ISR(void);

/**
 * @ingroup  pinsdriver
 * @brief Interrupt Handler Setter for RBTN pin interrupt-on-change functionality.
 *        Allows selecting an interrupt handler for RBTN at application runtime.
 * @pre Pins intializer called
 * @param InterruptHandler function pointer.
 * @return none
 */
void RBTN_SetInterruptHandler(void (* InterruptHandler)(void));

/**
 * @ingroup  pinsdriver
 * @brief Dynamic Interrupt Handler for RBTN pin.
 *        This is a dynamic interrupt handler to be used together with the RBTN_SetInterruptHandler() method.
 *        This handler is called every time the RBTN ISR is executed and allows any function to be registered at runtime.
 * @pre Pins intializer called
 * @param none
 * @return none
 */
extern void (*RBTN_InterruptHandler)(void);

/**
 * @ingroup  pinsdriver
 * @brief Default Interrupt Handler for RBTN pin. 
 *        This is a predefined interrupt handler to be used together with the RBTN_SetInterruptHandler() method.
 *        This handler is called every time the RBTN ISR is executed. 
 * @pre Pins intializer called
 * @param none
 * @return none
 */
void RBTN_DefaultInterruptHandler(void);

/**
 * @ingroup  pinsdriver
 * @brief Interrupt on Change Handler for the LBTN pin functionality
 * @param none
 * @return none
 */
void LBTN_ISR(void);

/**
 * @ingroup  pinsdriver
 * @brief Interrupt Handler Setter for LBTN pin interrupt-on-change functionality.
 *        Allows selecting an interrupt handler for LBTN at application runtime.
 * @pre Pins intializer called
 * @param InterruptHandler function pointer.
 * @return none
 */
void LBTN_SetInterruptHandler(void (* InterruptHandler)(void));

/**
 * @ingroup  pinsdriver
 * @brief Dynamic Interrupt Handler for LBTN pin.
 *        This is a dynamic interrupt handler to be used together with the LBTN_SetInterruptHandler() method.
 *        This handler is called every time the LBTN ISR is executed and allows any function to be registered at runtime.
 * @pre Pins intializer called
 * @param none
 * @return none
 */
extern void (*LBTN_InterruptHandler)(void);

/**
 * @ingroup  pinsdriver
 * @brief Default Interrupt Handler for LBTN pin. 
 *        This is a predefined interrupt handler to be used together with the LBTN_SetInterruptHandler() method.
 *        This handler is called every time the LBTN ISR is executed. 
 * @pre Pins intializer called
 * @param none
 * @return none
 */
void LBTN_DefaultInterruptHandler(void);


#endif // PINS_H
/**
 End of File
*/