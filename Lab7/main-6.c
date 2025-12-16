#include <msp430fr6989.h>
#define FLAGS     UCA1IFG
#define TXFLAG    UCTXIFG
#define RXFLAG    UCRXIFG
#define TXBUFFER  UCA1TXBUF
#define RXBUFFER  UCA1RXBUF

#define MANUF_ID_REG   0x7E
#define DEVICE_ID_REG  0x7F
#define I2C_ADDR 0x44
#define config_reg 0x01

///////// Function Headers ///////////////////////////////////
void Initialize_I2C(void);
int i2c_write_word(unsigned char i2c_address, unsigned char i2c_reg, unsigned int
data);
int i2c_read_word(unsigned char i2c_address, unsigned char i2c_reg);
void config_ACLK_to_32KHz_crystal(void);
void Initialize_UART(void);
void uart_write_char(unsigned char ch);
unsigned char uart_read_char(void);
void uart_write_uint16(unsigned int n);
void uart_write_string(char *str);
///////// Function Headers ///////////////////////////////////
volatile unsigned char timer_flag = 0;
void main(void) {

    WDTCTL = WDTPW | WDTHOLD; // Stop the Watchdog timer
    PM5CTL0 &= ~LOCKLPM5; // Disable GPIO power-on default high impedance mode
    // Write code here
    config_ACLK_to_32KHz_crystal();
    Initialize_UART();
    Initialize_I2C();
    TA0CTL = MC_2|ID_0|TASSEL_1|TACLR|TAIE;
    TA0CTL &= ~TAIFG;
    _enable_interrupts();
    unsigned int data;
    unsigned char ch;
    unsigned int lux;
    i2c_write_word(I2C_ADDR, 0x01, 0x7604);
    while(1){
        if(timer_flag){
            timer_flag = 0;

                    data = i2c_read_word(I2C_ADDR, 0x00); //result reg
                    lux = (data & 0x0FFF) * 1.28;
                    uart_write_string("Light Intensity (Lux): ");
                    uart_write_uint16(lux);
                    uart_write_string("\r\n");

                }
        }
}
#pragma vector = TIMER0_A1_VECTOR;
__interrupt void T0A1_ISR() {
    if((TA0CTL & TAIFG) != 0){
        timer_flag = 1;
        TA0CTL &= ~TAIFG;
    }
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
    UCB1BRW = 8;
    // Exit the reset mode
    UCB1CTLW0 &= ~UCSWRST;
}
////////////////////////////////////////////////////////////////////
// Write a word (2 bytes) to I2C (address, register)
int i2c_write_word(unsigned char i2c_address, unsigned char i2c_reg, unsigned int
data) {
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
