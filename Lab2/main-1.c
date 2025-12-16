// Turning on the red LED while button S1 is pushed
#include <msp430fr6989.h>

#define redLED BIT0 // Red LED at P1.0
#define greenLED BIT7 // green led at p9.7
#define BUT1 BIT1 // Button S1 at P1.1
#define BUT2 BIT2 //Button S2 at P1.2

void delay(volatile unsigned int count) {
    while(count--) ; // Simple delay loop for blinking speed
}

void main(void) {
    WDTCTL = WDTPW | WDTHOLD; // Stop the Watchdog timer
    PM5CTL0 &= ~LOCKLPM5; // Enable the GPIO pins

    // Configure and initialize LEDs
    P1DIR |= redLED; // Direct pin as output
    P1OUT &= ~redLED;// Turn LED Off
    P9DIR |= greenLED; //direct pin as output
    P9OUT &= ~greenLED; //Turn LED Off


    // Configure buttons
    P1DIR &= ~BUT1;          // Direct pin as input
    P1REN |= BUT1;          // Enable built-in resistor
    P1OUT |= BUT1;           // Set resistor as pull-up
    P1DIR &= ~BUT2;          // Direct pin as input
    P1REN |= BUT2;          // Enable built-in resistor
    P1OUT |= BUT2;           // Set resistor as pull-up

    int currentLED = 0;
    int lastButton1State = 1; //active low start unpressed
    int lastButton2State = 1;

    // Polling the button in an infinite loop
    while(1) {
        int button1Pressed = (P1IN & BUT1) == 0; //check if each are pressed
        int button2Pressed = (P1IN & BUT2) == 0;
        // Fill the if-statement below...
        if ( button1Pressed && lastButton1State){  // Check if button S1 is pushed and low
            currentLED = 1;
        }
        lastButton1State = button1Pressed;

        // Detect rising edge for button 2
        if (button2Pressed && lastButton2State) {
            currentLED = 2; // Start green LED blinking
        }
        lastButton2State = button2Pressed;

        // Blink the current LED
        if (currentLED == 1) {
            P1OUT ^= redLED;      // Toggle red LED
            P9OUT &= ~greenLED;   // Make sure green LED is off
        } else if (currentLED == 2) {
            P9OUT ^= greenLED;    // Toggle green LED
            P1OUT &= ~redLED;     // Make sure red LED is off
        } else {
            P1OUT &= ~redLED;
            P9OUT &= ~greenLED;
        }

        delay(50000); // Adjust this for blink speed
    }
}
