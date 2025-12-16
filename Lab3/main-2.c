#include <msp430fr6989.h>
#define redLED BIT0 // Red LED at P1.0
#define BUT1 BIT1 // Button S1 at P1.1
#define BUT2 BIT2 //Button S2 at P1.2

// Function to configure ACLK to 32 KHz crystal
void config_ACLK_to_32KHz_crystal() {
    // By default, ACLK runs on LFMODCLK at 5MHz/128 = 39 KHz
    // Reroute pins to LFXIN/LFXOUT functionality
    PJSEL1 &= ~BIT4;
    PJSEL0 |= BIT4;
    // Wait until the oscillator fault flags remain cleared
    CSCTL0 = CSKEY; // Unlock CS registers
    do {
    CSCTL5 &= ~LFXTOFFG; // Local fault flag
    SFRIFG1 &= ~OFIFG; // Global fault flag
    } while((CSCTL5 & LFXTOFFG) != 0);
    CSCTL0_H = 0; // Lock CS registers
    return;
}
void main(void) {
    WDTCTL = WDTPW | WDTHOLD; // Stop the Watchdog timer
    PM5CTL0 &= ~LOCKLPM5; // Enable the GPIO pins
    P1DIR |= redLED;         // Direct pin as output (for red LED)
    P1OUT &= ~redLED;        // Turn red LED Off

    P1DIR &= ~BUT1;          // Direct pin as input
    P1REN |= BUT1;          // Enable built-in resistor
    P1OUT |= BUT1;           // Set resistor as pull-up

    P1DIR &= ~BUT2;          // Direct pin as input
    P1REN |= BUT2;          // Enable built-in resistor
    P1OUT |= BUT2;           // Set resistor as pull-up

    // Configure ACLK to the 32 KHz crystal (function call)
    config_ACLK_to_32KHz_crystal();
    // Configure Timer_A
    TA0CCR0 = 3276.8 - 1;
    // Use ACLK, divide by 1, continuous mode, clear TAR
    TA0CTL = MC_1|ID_0|TASSEL_1|TACLR;
    // Ensure flag is cleared at the start
    TA0CTL &= ~TAIFG;
    // Infinite loop
    while(1) {
        if((P1IN & BUT1) == 0){
            TA0CTL = (TA0CTL & ~MC_3) | MC_2;
        }
        if((P1IN & BUT2) == 0){
            TA0CTL = (TA0CTL & ~MC_3) | MC_1;
        }
    // Empty while loop; waits here until TAIFG is raised
        while((TA0CTL & TAIFG) == 0){}
        P1OUT ^= redLED; // Toggle the red LED
        TA0CTL &= ~TAIFG; // Clear the flag
    }
}
