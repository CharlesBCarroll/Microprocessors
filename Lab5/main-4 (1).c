#include <msp430fr6989.h>
#define redLED BIT0
#define greenLED BIT7
#define BUT1 BIT1 // Button S1 at P1.1
#define BUT2 BIT2 //Button S2 at P1.2
void Initialize_LCD();
// The array has the shapes of the digits (0 to 9)
// Complete this array...
const unsigned char LCD_Num[10] = {0xFC, 0x60, 0xDB, 0xF3, 0x67, 0xB7, 0xBF, 0xE1, 0xFF, 0xF7};
void display_num_lcd(unsigned int n);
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
volatile unsigned int stopwatch = 0;
volatile unsigned int running = 1;
void main(void) {
    volatile unsigned int n;
    WDTCTL = WDTPW | WDTHOLD; // Stop WDT
    PM5CTL0 &= ~LOCKLPM5; // Enable GPIO pins
    P1DIR |= redLED; // Pins as output
    P9DIR |= greenLED;
    P1OUT |= redLED; // Red on
    P9OUT &= ~greenLED; // Green off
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

    // Initializes the LCD_C module
    Initialize_LCD();
    config_ACLK_to_32KHz_crystal();
    TA0CCR0 = 32768 - 1;
    TA0CCTL0 |= CCIE;
    TA0CCTL0 &= ~CCIFG;
    TA0CTL = MC_1|ID_0|TASSEL_1|TACLR;
    running = 1;
    P9OUT |= greenLED;
    P1OUT &= ~redLED;
    _enable_interrupts();
    while(1){
        display_num_lcd(stopwatch);
    }
}
#pragma vector = TIMER0_A0_VECTOR; // Link the ISR to the vector__interrupt
__interrupt void T0A0_ISR() {
    if(running){
       stopwatch++;
       if (stopwatch > 65535) {
                   stopwatch = 0;
       }
    }
}
#pragma vector = PORT1_VECTOR; // Link the ISR to the vector__interrupt
__interrupt void Port1_ISR() {
    if (P1IFG & BUT1) {  //  toggle running/paused
        running = !running;
        if (running) {
            P9OUT |= greenLED;
            P1OUT &= ~redLED;
        } else {
            P1OUT |= redLED;
            P9OUT &= ~greenLED;
        }
        P1IFG &= ~BUT1;
        }
        if (P1IFG & BUT2) {  //reset stopwatch to zero
            stopwatch = 0;
            P1IFG &= ~BUT2;
        }
}
void display_num_lcd(unsigned int n){
    unsigned int digit, i = 0;
    unsigned char *ptr[6] = {&LCDM8, &LCDM15, &LCDM19, &LCDM4, &LCDM6, &LCDM10};
    do{
        digit = n % 10;
        *ptr[i] = LCD_Num[digit];
        n = n / 10;
        i++;
    }while(n > 0);
    while(i<8){
        *ptr[i] = 0;
        i++;
    }
}
//**********************************************************
// Initializes the LCD_C module
// *** Source: Function obtained from MSP430FR6989’s Sample Code ***
void Initialize_LCD(){
    PJSEL0 = BIT4 | BIT5; // For LFXT
    // Initialize LCD segments 0 - 21; 26 - 43
    LCDCPCTL0 = 0xFFFF;
    LCDCPCTL1 = 0xFC3F;
    LCDCPCTL2 = 0x0FFF;
    // Configure LFXT 32kHz crystal
    CSCTL0_H = CSKEY >> 8; // Unlock CS registers
    CSCTL4 &= ~LFXTOFF; // Enable LFXT
    do {
    CSCTL5 &= ~LFXTOFFG; // Clear LFXT fault flag
    SFRIFG1 &= ~OFIFG;
    }while (SFRIFG1 & OFIFG); // Test oscillator fault flag
    CSCTL0_H = 0; // Lock CS registers
    // Initialize LCD_C
    // ACLK, Divider = 1, Pre-divider = 16; 4-pin MUX
    LCDCCTL0 = LCDDIV__1 | LCDPRE__16 | LCD4MUX | LCDLP;
    // VLCD generated internally,
    // V2-V4 generated internally, v5 to ground
    // Set VLCD voltage to 2.60v
    // Enable charge pump and select internal reference for it
    LCDCVCTL = VLCD_1 | VLCDREF_0 | LCDCPEN;
    LCDCCPCTL = LCDCPCLKSYNC; // Clock synchronization enabled
    LCDCMEMCTL = LCDCLRM; // Clear LCD memory
    //Turn LCD on
    LCDCCTL0 |= LCDON;
    return;
}
