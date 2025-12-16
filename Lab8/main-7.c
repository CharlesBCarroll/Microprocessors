#include <msp430.h> 
#define FLAGS     UCA1IFG
#define TXFLAG    UCTXIFG
#define RXFLAG    UCRXIFG
#define TXBUFFER  UCA1TXBUF
#define RXBUFFER  UCA1RXBUF
#define redLED BIT0
void Initialize_ADC();
void Initialize_UART(void);
void uart_write_char(unsigned char ch);
unsigned char uart_read_char(void);
void uart_write_uint16(unsigned int n);
void uart_write_string(char *str);
volatile unsigned char timer_flag = 0;
volatile unsigned int i =0;
void main(void) {
    WDTCTL = WDTPW | WDTHOLD; // Stop the Watchdog timer
    PM5CTL0 &= ~LOCKLPM5; // Disable GPIO power-on default high impedance mode
    // Write you code here
    P1DIR |= redLED;
    P1OUT &= ~redLED;
    Initialize_ADC();
    Initialize_UART();
    unsigned int x_result, y_result;
    //Remember to initialize UART and ADC
    //Pseudo Code
    /* Set AD12SC //Trigger bit to start conversion, this field is in the ADC12CTL0
    register
    while(ADC12BUSY is 1){} //Check the ADC12BUSY flag in the ADC12CTL1
    register, wait while it is 1
    a = ADC12MEMx; //Grab result from ADC12MEMx register
    */
    while (1) {

        ADC12CTL0 |= ADC12SC;

        // Wait while ADC is busy
        while (ADC12CTL1 & ADC12BUSY);

        x_result = ADC12MEM0;
        y_result = ADC12MEM1;

        uart_write_string("X=");
        uart_write_uint16(x_result);
        uart_write_string("  Y=");
        uart_write_uint16(y_result);
        uart_write_string("\r\n");

        P1OUT ^= BIT0;
        for(i = 0; i <50000; i++){};
        }
   }
void Initialize_ADC() {
    //horizontal
    P9SEL1 |= BIT2;
    P9SEL0 |= BIT2;
    P9DIR  &= ~BIT2;
    //vertical
    P8SEL1 |= BIT7;
    P8SEL0 |= BIT7;
    P8DIR  &= ~BIT7;
    // Turn on the ADC module
    ADC12CTL0 |= ADC12ON;
    // Turn off ENC (Enable Conversion) bit while modifying the configuration
    ADC12CTL0 &= ~ADC12ENC;
    //*************** ADC12CTL0 ***************
    // Set ADC12SHT0 (select the number of cycles that you determined)
    // Example: Number of cycles 96, Code:
    ADC12CTL0 |= ADC12SHT0_1; //8 cycles
    ADC12CTL0 |= ADC12MSC;

    //*************** ADC12CTL1 ***************
    // Set ADC12SHS (select ADC12SC bit as the trigger)
    ADC12CTL1 |= ADC12SHS_0;
    // Set ADC12SHP bit
    ADC12CTL1 |= ADC12SHP;
    // Set ADC12SSEL (select MODOSC)
    ADC12CTL1 |= ADC12SSEL_0;
    // Set ADC12DIV (select the divider you determined)
    ADC12CTL1 |= ADC12DIV_0;
    ADC12CTL1 |= ADC12CONSEQ_1;
    //*************** ADC12CTL2 ***************
    // Set ADC12RES (select 12-bit resolution)
    ADC12CTL3 |= ADC12RES_2;
    //*************** ADC12CTL3 ***************
    ADC12CTL3 |= ADC12CSTARTADD_0;
    // Leave all fields at  default values
    //*************** ADC12MCTL0 ***************
    // Set ADC12VRSEL (select VR+=AVCC, VR-=AVSS)
    ADC12MCTL0 |= ADC12VRSEL_0; // Set ADC12INCH (select channel A10)
    ADC12MCTL0 |= ADC12INCH_10;
    //*************** ADC12MCTL1 ***************
    ADC12MCTL1 |= ADC12VRSEL_0;
    ADC12MCTL1 |= ADC12INCH_4;
    ADC12MCTL1 |= ADC12EOS;
    // Turn on ENC (Enable Conversion) bit at the end of the configuration
    ADC12CTL0 |= ADC12ENC;
    return;
}
void Initialize_UART(void){
    // Divert pins to UART functionality
    P3SEL1 &= ~(BIT4|BIT5);
    P3SEL0 |= (BIT4|BIT5);
    // Use SMCLK clock; leave other settings default

    UCA1CTLW0 |= UCSSEL_2;
    // Configure the clock dividers and modulators
    // UCBR=6, UCBRF=8,UCBRS=0x20, UCOS16=1 (oversampling)
    UCA1BRW = 6;
    UCA1MCTLW = UCBRS5|UCBRF3|UCOS16;
    // Exit the reset state (so transmission/reception can begin)
    UCA1CTLW0 &= ~UCSWRST;
}
void uart_write_char(unsigned char ch){
    // Wait for any ongoing transmission to complete
    while ( (FLAGS & TXFLAG)==0 ) {}
    // Write the byte to the transmit buffer
    TXBUFFER = ch;
}
// The function returns the byte; if none received, returns NULL
unsigned char uart_read_char(void){
    unsigned char temp;
    // Return NULL if no byte received
    if( (FLAGS & RXFLAG) == 0)
    return '\0';
    // Otherwise, copy the received byte (clears the flag) and return it
    temp = RXBUFFER;
    return temp;
}

void uart_write_uint16(unsigned int n){
    int digit;
    if(n >= 10000){
        digit = (n/10000) % 10;
        uart_write_char('0'+ digit);
    }
    if(n >= 1000){
        digit = (n/1000) % 10;
        uart_write_char('0'+ digit);
    }
    if(n >= 100){
        digit = (n/100) % 10;
        uart_write_char('0'+ digit);
    }
    if(n >= 10){
        digit = (n/10) % 10;
        uart_write_char('0'+ digit);
    }
    digit = n %10;
    uart_write_char('0'+ digit);
}

void uart_write_string(char *str){
    while(*str != '\0'){
        uart_write_char(*str);
        str++;
    }
}


