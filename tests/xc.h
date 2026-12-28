#ifndef TEST_XC_H
#define TEST_XC_H
#include <stddef.h>

typedef struct { unsigned RC0, RC5; } Buttons;
typedef struct { unsigned GIE, PEIE; } Interrupts;
typedef struct { unsigned IOCIE; } PinInterrupt;
typedef struct { unsigned PWM6EN; } Sound;
typedef struct { unsigned T0CKPS; } Prescaler;
typedef struct { unsigned TMR0IF; } TimerFlag;
extern Prescaler T0CON1bits;
extern TimerFlag PIR0bits;
extern Buttons PORTCbits;
extern Interrupts INTCONbits;
extern PinInterrupt PIE0bits;
extern Sound PWM6CONbits;
void test_sleep(void);
#define SLEEP() test_sleep()
#define NOP() ((void)0)
#define __delay_ms(ms) ((void)(ms))
#define __delay_us(us) ((void)(us))
#endif
