// Code to print to the LCD pixel display on the Educational BoosterPack

#include "msp430fr6989.h"
#include "Grlib/grlib/grlib.h"          // Graphics library (grlib)
#include "LcdDriver/lcd_driver.h"       // LCD driver
#include <stdio.h>
void main(void)
{
    char buffer[20];
    unsigned char counter = 245;

    WDTCTL = WDTPW | WDTHOLD;     // Stop the Watchdog timer
    PM5CTL0 &= ~LOCKLPM5;   // Disable GPIO power-on default high-impedance mode

    // Configure SMCLK to 8 MHz (used as SPI clock)
    CSCTL0 = CSKEY;                 // Unlock CS registers
    CSCTL3 &= ~(BIT4 | BIT5 | BIT6);    // DIVS=0
    CSCTL0_H = 0;                   // Relock the CS registers

    ////////////////////////////////////////////////////////////////////////////////////////////
    Graphics_Context g_sContext;        // Declare a graphic library context
    Crystalfontz128x128_Init();         // Initialize the display

    // Set the screen orientation
    Crystalfontz128x128_SetOrientation(0);

    // Initialize the context
    Graphics_initContext(&g_sContext, &g_sCrystalfontz128x128);


    Graphics_setBackgroundColor(&g_sContext, GRAPHICS_COLOR_NAVY);


    Graphics_setForegroundColor(&g_sContext, GRAPHICS_COLOR_YELLOW);


    GrContextFontSet(&g_sContext, &g_sFontFixed6x8);


    Graphics_clearDisplay(&g_sContext);


    Graphics_drawCircle(&g_sContext, 30, 30, 15);


    Graphics_fillCircle(&g_sContext, 95, 30, 12);


    Graphics_Rectangle rect = {20, 90, 60, 115};
    Graphics_fillRectangle(&g_sContext, &rect);



    GrContextFontSet(&g_sContext, &g_sFontCm16);
    Graphics_drawStringCentered(&g_sContext,
                                "Lab 9", AUTO_STRING_LENGTH,
                                64, 10, OPAQUE_TEXT);

    GrContextFontSet(&g_sContext, &g_sFontFixed6x8);

    while (1)
    {
        Graphics_Rectangle clearRect = {40, 60, 88, 80};
            Graphics_setForegroundColor(&g_sContext, GRAPHICS_COLOR_NAVY);
            Graphics_fillRectangle(&g_sContext, &clearRect);

            // Draw the counter in white
            Graphics_setForegroundColor(&g_sContext, GRAPHICS_COLOR_YELLOW);
            sprintf(buffer, "%d", counter);
            Graphics_drawStringCentered(&g_sContext, buffer,
                                        AUTO_STRING_LENGTH, 64, 70, OPAQUE_TEXT);

            counter++;

            __delay_cycles(800000);   // ~10ms delay
    }

}

