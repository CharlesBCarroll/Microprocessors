#include <msp430fr6989.h>
#define redLED BIT0 // Red LED at P1.0#define greenLED
#define greenLED BIT7 // Green LED at P9.7
#define BUT1 BIT1
#define BUT2 BIT2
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

    P1DIR |= redLED; // Direct pin as output for redLED
    P9DIR |= greenLED; // Direct pin as output for greenLED
    P1OUT &= ~redLED; // Turn red LED Off
    P9OUT &= ~greenLED; //Turn LED Off

    config_ACLK_to_32KHz_crystal(); // Configure ACLK to the 32 KHz crystal (Function Call)

    P1DIR &= ~BUT1;          // Direct pin as input
    P1REN |= BUT1;          // Enable built-in resistor
    P1OUT |= BUT1;           // Set resistor as pull-up
    P1IES |= BUT1;
    P1IFG &= ~BUT1;
    P1IE |= BUT1;

    P1DIR &= ~BUT2;          // Direct pin as input
    P1REN |= BUT2;          // Enable built-in resistor
    P1OUT |= BUT2;           // Set resistor as pull-up
    P1IES |= BUT2;
    P1IFG &= ~BUT2;
    P1IE |= BUT2;

    _low_power_mode_4();
}
#pragma vector = PORT1_VECTOR; // Link the ISR to the vector__interrupt
__interrupt void Port1_ISR() {
   if((P1IFG & BUT1) != 0){
       P1OUT ^= redLED;
       P1IFG &= ~BUT1;
   }
   if((P1IFG & BUT2) != 0){
      P9OUT ^= greenLED;
      P1IFG &= ~BUT2;
   }
}
