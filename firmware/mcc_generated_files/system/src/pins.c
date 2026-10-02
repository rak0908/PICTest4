/**
 * Generated Driver File
 * 
 * @file pins.c
 * 
 * @ingroup  pinsdriver
 * 
 * @brief This is generated driver implementation for pins. 
 *        This file provides implementations for pin APIs for all pins selected in the GUI.
 *
 * @version Driver Version 3.0.0
*/

/*
? [2025] Microchip Technology Inc. and its subsidiaries.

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

#include "../pins.h"

void (*RBTN_InterruptHandler)(void);
void (*LBTN_InterruptHandler)(void);

void PIN_MANAGER_Initialize(void)
{
   /**
    LATx registers
    */
    LATA = 0x0;
    LATC = 0x0;

    /**
    TRISx registers
    */
    TRISA = 0x1F;
    TRISC = 0x3F;

    /**
    ANSELx registers
    */
    ANSELA = 0x17;
    ANSELC = 0x18;

    /**
    WPUx registers
    */
    WPUA = 0x0;
    WPUC = 0x21;
  
    /**
    ODx registers
    */
   
    ODCONA = 0x0;
    ODCONC = 0x0;
    /**
    SLRCONx registers
    */
    SLRCONA = 0x37;
    SLRCONC = 0x39;
    /**
    INLVLx registers
    */
    INLVLA = 0x3F;
    INLVLC = 0x3F;

    /**
    PPS registers
    */
    RA5PPS = 3;  //RA5->PWM6:PWM6;
    SSP1CLKPPS = 0x11;  //RC1->MSSP1:SCL1;
    RC1PPS = 24;  //RC1->MSSP1:SCL1;
    SSP1DATPPS = 0x12;  //RC2->MSSP1:SDA1;
    RC2PPS = 25;  //RC2->MSSP1:SDA1;

    /**
    APFCON registers
    */

   /**
    IOCx registers 
    */
    IOCAP = 0x0;
    IOCAN = 0x0;
    IOCAF = 0x0;
    IOCCP = 0x0;
    IOCCN = 0x21;
    IOCCF = 0x0;

    RBTN_SetInterruptHandler(RBTN_DefaultInterruptHandler);
    LBTN_SetInterruptHandler(LBTN_DefaultInterruptHandler);

    // Enable PIE0bits.IOCIE interrupt 
    PIE0bits.IOCIE = 1; 
}
  
void PIN_MANAGER_IOC(void)
{
    // interrupt on change for pin RBTN}
    if(IOCCFbits.IOCCF0 == 1)
    {
        RBTN_ISR();  
    }
    // interrupt on change for pin LBTN}
    if(IOCCFbits.IOCCF5 == 1)
    {
        LBTN_ISR();  
    }
}
   
/**
   RBTN Interrupt Service Routine
*/
void RBTN_ISR(void) {

    // Add custom IOCCF0 code

    // Call the interrupt handler for the callback registered at runtime
    if(RBTN_InterruptHandler)
    {
        RBTN_InterruptHandler();
    }
    IOCCFbits.IOCCF0 = 0;
}

/**
  Allows selecting an interrupt handler for IOCCF0 at application runtime
*/
void RBTN_SetInterruptHandler(void (* InterruptHandler)(void)){
    RBTN_InterruptHandler = InterruptHandler;
}

/**
  Default interrupt handler for IOCCF0
*/
void RBTN_DefaultInterruptHandler(void){
    // add your RBTN interrupt custom code
    // or set custom function using RBTN_SetInterruptHandler()
}
   
/**
   LBTN Interrupt Service Routine
*/
void LBTN_ISR(void) {

    // Add custom IOCCF5 code

    // Call the interrupt handler for the callback registered at runtime
    if(LBTN_InterruptHandler)
    {
        LBTN_InterruptHandler();
    }
    IOCCFbits.IOCCF5 = 0;
}

/**
  Allows selecting an interrupt handler for IOCCF5 at application runtime
*/
void LBTN_SetInterruptHandler(void (* InterruptHandler)(void)){
    LBTN_InterruptHandler = InterruptHandler;
}

/**
  Default interrupt handler for IOCCF5
*/
void LBTN_DefaultInterruptHandler(void){
    // add your LBTN interrupt custom code
    // or set custom function using LBTN_SetInterruptHandler()
}
/**
 End of File
*/