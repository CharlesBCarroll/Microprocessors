#include <msp430fr6989.h>
#define FLAGS UCA1IFG // Contains the transmit & receive flags
#define RXFLAG UCRXIFG // Receive flag
#define TXFLAG UCTXIFG // Transmit flag
#define TXBUFFER UCA1TXBUF // Transmit buffer
#define RXBUFFER UCA1RXBUF // Receive buffer
#define redLED BIT0
#define greenLED BIT7
//delay
void delay(volatile unsigned int count) {
    while(count--) ; // Simple delay loop for blinking speed
}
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
// Configure UART to the popular configuration
// 9600 baud, 8-bit data, LSB first, no parity bits, 1 stop bit// no flow control// Initial clock: SMCLK @ 1 MHz with oversampling
void Initialize_UART2(void){
    P3SEL1 &= ~(BIT4|BIT5);
    P3SEL0 |= (BIT4|BIT5);


    UCA1CTLW0 |= UCSSEL_1;     // ACLK

    UCA1BRW = 6;               // UCBR = 6
    UCA1MCTLW = UCBRS7 | UCBRS6 | UCBRS5 | UCBRS3 | UCBRS2 | UCBRS1;        // UCBRS=0xEE, UCBRF=0, UCOS16=0

    UCA1CTLW0 &= ~UCSWRST;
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

int main(void){
    WDTCTL = WDTPW | WDTHOLD; // Stop WDT
    PM5CTL0 &= ~LOCKLPM5; // Enable GPIO pins

    //initialize led
    P9DIR |= greenLED;
    P9OUT &= ~greenLED;

    //initialize module
    config_ACLK_to_32KHz_crystal();
    Initialize_UART2();
    //Print to a new line on the terminal

    while(1){
        int i;
        for(i = 0; i<=65536; i++){
            uart_write_uint16(i);
            uart_write_char('\r');
            uart_write_char('\n');
        }
    }
}
