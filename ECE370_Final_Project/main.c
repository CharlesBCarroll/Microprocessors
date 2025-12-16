#include "msp430fr6989.h"
#include "Grlib/grlib/grlib.h"
#include "LcdDriver/lcd_driver.h"
#include <stdio.h>


#define redLED BIT0 // Red LED at P1.0
#define greenLED BIT7 // Green LED at P9.7
#define BUT1 BIT1 // Button S1 at Port 1.1
#define BUT2 BIT2 // Button S2 at Port 1.2

volatile unsigned int isAutoMode = 1;
volatile unsigned int manualToggle = 0;
volatile unsigned int screenRefresh = 0;
volatile unsigned int luxValue = 0;
volatile unsigned int luxSamples[4] = {0,0,0,0};
volatile unsigned int sampleIndex = 0;
volatile unsigned int newAverageReady = 0;
volatile unsigned int ledDuty = 0;   // 0–100 percent
volatile unsigned int ledPWMcounter = 0;
volatile unsigned int manualRefresh = 0;

int main(void)
{
	WDTCTL = WDTPW | WDTHOLD;	// stop watchdog timer
	PM5CTL0 &= ~LOCKLPM5; // Disable GPIO power-on default high-impedance mode

    // Configure SMCLK to 8 MHz (used as SPI clock)
    CSCTL0 = CSKEY;                 // Unlock CS registers
    CSCTL3 &= ~(BIT4|BIT5|BIT6);    // DIVS=0
    CSCTL0_H = 0;                   // Relock the CS registers


	//================Initialize LCD Screen================================
    Graphics_Context g_sContext;        // Declare a graphic library context
    Crystalfontz128x128_Init();         // Initialize the display

    // Set the screen orientation
    Crystalfontz128x128_SetOrientation(0);

    // Initialize the context
    Graphics_initContext(&g_sContext, &g_sCrystalfontz128x128);

    // Set background and foreground colors
    Graphics_setBackgroundColor(&g_sContext, ClrDarkGray);
    Graphics_setForegroundColor(&g_sContext, ClrWhite);

    // Set the default font for strings
    GrContextFontSet(&g_sContext, &g_sFontFixed6x8);

    // Clear the screen
    Graphics_clearDisplay(&g_sContext);
    //==================End LCD Initialization==============================
    //----------------------------------------------------------------------
    //==================LED/Button Config===================================

    P1DIR |= redLED;    // Direct pin as output for redLED
    P9DIR |= greenLED;  // Direct pin as output for greenLED
    P1OUT &= ~redLED;   // Turn red LED Off
    P9OUT |= greenLED;  // Turn green LED On (for start Auto mode)


    // Configuring buttons with interrupt
    P1DIR &= ~BUT1;   // 0: input
    P1REN |= BUT1;    // 1: enable built-in resistors
    P1OUT |= BUT1;    // 1: built-in resistor is pulled up to Vcc
    P1IE  |= BUT1;    // 1: enable interrupts
    P1IES |= BUT1;    // 1: interrupt on falling edge
    P1IFG &= ~BUT1;   // 0: clear the interrupt flags

    P1DIR &= ~BUT2;   // 0: input
    P1REN |= BUT2;    // 1: enable built-in resistors
    P1OUT |= BUT2;    // 1: built-in resistor is pulled up to Vcc
    P1IE  |= BUT2;    // 1: enable interrupts
    P1IES |= BUT2;    // 1: interrupt on falling edge
    P1IFG &= ~BUT2;   // 0: clear the interrupt flags

    TA0CCR0 = 32768 - 1;
    TA0CTL = TASSEL_1 | MC_1 | ID_0 | TACLR;
    TA0CCTL0 = CCIE;

    TA1CCR0 = 400; //20kHz for smooth light
    TA1CTL  = TASSEL_2 | MC_1 | ID_0;
    TA1CCTL0 = CCIE;

    Initialize_I2C();
    i2c_write_word(0x44, 0x01, 0x4600);  //range = 0, continuous conversions, 100ms integration, no auto-range

    _enable_interrupts();

    //==================End LED/Button Config===============================
    //----------------------------------------------------------------------
    //==================Main Loop===========================================

	while(1){
	    _low_power_mode_0(); //need SMCLK

        if (screenRefresh) {
            Graphics_clearDisplay(&g_sContext);
            screenRefresh = 0;
        }

        unsigned int data = i2c_read_word(0x44, 0x00) & 0x0FFF;
        if (data > 4095) data = 4095;
        unsigned int lux = data * 1.28;

	    if (isAutoMode) {
	        Graphics_setForegroundColor(&g_sContext, ClrGreen);
            Graphics_drawStringCentered(&g_sContext, "Auto-Mode", AUTO_STRING_LENGTH, 64, 30, OPAQUE_TEXT);
            Graphics_setForegroundColor(&g_sContext, ClrWhite);

            char luxText[16];
            if (newAverageReady) {
                newAverageReady = 0;

                // calculate the average
                unsigned int avgLux =
                   (luxSamples[0] + luxSamples[1] +
                    luxSamples[2] + luxSamples[3]) / 4;

                // Format lux text with alignment
                char luxText[16];

                if (avgLux < 10)
                   snprintf(luxText, 16, "   %d Lux", avgLux);
                else if (avgLux < 100)
                   snprintf(luxText, 16, "  %d Lux", avgLux);
                else if (avgLux < 1000)
                   snprintf(luxText, 16, " %d Lux", avgLux);
                else
                   snprintf(luxText, 16, "%d Lux", avgLux);

                Graphics_drawStringCentered(&g_sContext, luxText, AUTO_STRING_LENGTH, 64, 50, OPAQUE_TEXT);


                unsigned int lvl = 0;
                if (avgLux < 1000){
                    lvl = 4;
                } else if (avgLux < 2000){
                    lvl = 3;
                } else if (avgLux < 3000){
                    lvl = 2;
                } else if (avgLux < 4000){
                    lvl = 1;
                } else{
                    lvl = 0;
                }

                // Level 4 = brightest, Level 0 = off
                switch (lvl) {
                    case 4: ledDuty = 100; break;
                    case 3: ledDuty = 75;  break;
                    case 2: ledDuty = 50;  break;
                    case 1: ledDuty = 25;  break;
                    case 0: ledDuty = 0;   break;
                }

                char lvlText[16];
                snprintf(lvlText, 16, "Level %d", lvl);
                Graphics_drawStringCentered(&g_sContext, lvlText, AUTO_STRING_LENGTH, 64, 70, OPAQUE_TEXT);
            }

	    } else {
	        Graphics_setForegroundColor(&g_sContext, ClrRed);
            Graphics_drawStringCentered(&g_sContext, "Manual-Mode", AUTO_STRING_LENGTH, 64, 30, OPAQUE_TEXT);
            Graphics_setForegroundColor(&g_sContext, ClrWhite);
            if (manualRefresh) {
                manualRefresh = 0;

                if (manualToggle) {
                    ledDuty = 100;
                    Graphics_drawStringCentered(&g_sContext, " LED On ", AUTO_STRING_LENGTH, 64, 50, OPAQUE_TEXT);
                } else {
                    ledDuty = 0;
                    Graphics_drawStringCentered(&g_sContext, "LED Off", AUTO_STRING_LENGTH, 64, 50, OPAQUE_TEXT);
                }
            }
	    }

	}
}

#pragma vector = TIMER0_A0_VECTOR //1 second timer w/4 second reset
__interrupt void T0A0_ISR(void){
    unsigned int raw = i2c_read_word(0x44, 0x00) & 0x0FFF;
    if (raw > 4095) raw = 4095;

    luxSamples[sampleIndex] = (unsigned int)(raw * 1.28);
    sampleIndex++;

    if (sampleIndex >= 4) {
        sampleIndex = 0;
        newAverageReady = 1;   // tell main loop to update LCD
    }

    _low_power_mode_off_on_exit(); // wake main loop
}

#pragma vector = TIMER1_A0_VECTOR //PWM timer
__interrupt void T1A0_ISR(void)
{
    ledPWMcounter++;
    if (ledPWMcounter >= 100)
        ledPWMcounter = 0;

    if (ledPWMcounter < ledDuty)
        P1OUT |= redLED;
    else
        P1OUT &= ~redLED;
}

//Button S1 Interrupt
#pragma vector = PORT1_VECTOR // Link the ISR to the vector
__interrupt void Port1_ISR() {
    // Detect button 1 (BUT1 in P1IFG is 1)
    if ((P1IFG & BUT1) != 0 ){
        isAutoMode = !isAutoMode; //Toggles mode
        screenRefresh = 1; //Trigger Screen Refresh
        manualRefresh = 1;
        P9OUT ^= greenLED; //Toggle green LED
        P1IFG &= ~BUT1;
    }

    // Detect button 2 (BUT2 in P1IFG is 1) and in manual mode
    if ((P1IFG & BUT2) && !isAutoMode) {
        manualToggle = !manualToggle;
        manualRefresh = 1;
        P1IFG &= ~BUT2;
    }

    _low_power_mode_off_on_exit(); // wake main loop
}


// Configure eUSCI in I2C master mode
void Initialize_I2C(void) {
    // Enter reset state before the configuration starts...
    UCB1CTLW0 |= UCSWRST;
    // Divert pins to I2C functionality
    P4SEL1 |= (BIT1|BIT0);
    P4SEL0 &= ~(BIT1|BIT0);
    // Keep all the default values except the fields below...
    // (UCMode 3:I2C) (Master Mode) (UCSSEL 1:ACLK, 2,3:SMCLK)
    UCB1CTLW0 |= UCMODE_3 | UCMST | UCSSEL_3;
    // Clock divider = 8 (SMCLK @ 1 MHz / 8 = 125 KHz)
    UCB1BRW = 64;
    // Exit the reset mode
    UCB1CTLW0 &= ~UCSWRST;
}

////////////////////////////////////////////////////////////////////
// Write a word (2 bytes) to I2C (address, register)
int i2c_write_word(unsigned char i2c_address, unsigned char i2c_reg, unsigned int data) {
    unsigned char byte1, byte2;
    byte1 = (data >> 8) & 0xFF; // MSByte
    byte2 = data & 0xFF; // LSByte
    UCB1I2CSA = i2c_address; // Set I2C address
    UCB1CTLW0 |= UCTR; // Master writes (R/W bit = Write)
    UCB1CTLW0 |= UCTXSTT; // Initiate the Start Signal
    while ((UCB1IFG & UCTXIFG0) ==0) {}
    UCB1TXBUF = i2c_reg; // Byte = register address
    while((UCB1CTLW0 & UCTXSTT)!=0) {}
    //********** Write Byte #1 ***************************
    UCB1TXBUF = byte1;
    while ( (UCB1IFG & UCTXIFG0) == 0) {}
    //********** Write Byte #2 ***************************
    UCB1TXBUF = byte2;
    while ( (UCB1IFG & UCTXIFG0) == 0) {}
    UCB1CTLW0 |= UCTXSTP;
    while ( (UCB1CTLW0 & UCTXSTP) != 0) {}
    return 0;
}


int i2c_read_word(unsigned char i2c_address, unsigned char i2c_reg) {
    unsigned char byte1, byte2;
    unsigned int data2;
    // Initialize the bytes to make sure data is received every time
    byte1 = 111;
    byte2 = 111;
    //********** Write Frame #1 ***************************
    UCB1I2CSA = i2c_address; // Set I2C address

    UCB1IFG &= ~UCTXIFG0;
    UCB1CTLW0 |= UCTR; // Master writes (R/W bit = Write)
    UCB1CTLW0 |= UCTXSTT; // Initiate the Start Signal
    while ((UCB1IFG & UCTXIFG0) ==0) {}
    UCB1TXBUF = i2c_reg; // Byte = register address
    while((UCB1CTLW0 & UCTXSTT)!=0) {}
    if(( UCB1IFG & UCNACKIFG )!=0) return -1;
    UCB1CTLW0 &= ~UCTR; // Master reads (R/W bit = Read)
    UCB1CTLW0 |= UCTXSTT; // Initiate a repeated Start Signal
    //****************************************************
    //********** Read Frame #1 ***************************
    while ( (UCB1IFG & UCRXIFG0) == 0) {}
    byte1 = UCB1RXBUF;
    //****************************************************
    //********** Read Frame #2 ***************************
    while((UCB1CTLW0 & UCTXSTT)!=0) {}
    UCB1CTLW0 |= UCTXSTP; // Setup the Stop Signal
    while ( (UCB1IFG & UCRXIFG0) == 0) {}
    byte2 = UCB1RXBUF;
    while ( (UCB1CTLW0 & UCTXSTP) != 0) {}
    //****************************************************
    // Merge the two received bytes
    data2 = ( (byte1 << 8) | (byte2 & 0xFF) );
    return data2;
}




