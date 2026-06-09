#include <msp430.h>

volatile unsigned int last_pulse_interval = 0;
volatile unsigned int beats_per_min = 0;
volatile unsigned int pulse_counter = 0;

void uart_init(void);
void uart_tx(char c);
void uart_print(char *str);
void uart_print_num(unsigned int num);

void main(void)
{
    WDTCTL = WDTPW | WDTHOLD;

    //1MHz
    BCSCTL1 = CALBC1_1MHZ;
    DCOCTL = CALDCO_1MHZ;

    // UART
    uart_init();

    //P1.3(nabýz sensörü)
    P1DIR &= ~BIT3;
    P1REN |= BIT3;
    P1OUT |= BIT3;


    P1IE |= BIT3;
    P1IES |= BIT3;
    P1IFG &= ~BIT3;

    // TimerA SMCLK
    TA0CTL = TASSEL_2 | MC_2 | TACLR;

    __enable_interrupt();

    while (1)
    {
        __bis_SR_register(LPM0_bits + GIE);

        if (pulse_counter >= 2)
        {
            unsigned int duration = last_pulse_interval;
            if (duration > 0) {
                beats_per_min = 60000 / duration;

                //BPM gönder
                uart_print("BPM: ");
                uart_print_num(beats_per_min);
                uart_print("\r\n");
            }

            pulse_counter = 1;
        }
    }
}

#pragma vector=PORT1_VECTOR
__interrupt void Port_1_ISR(void)
{
    static unsigned int prev_capture = 0;
    if (P1IFG & BIT3)
    {
        unsigned int now = TA0R;

        if (pulse_counter == 0) {
            prev_capture = now;
            pulse_counter++;
        } else {
            last_pulse_interval = now - prev_capture;
            prev_capture = now;
            pulse_counter++;
        }

        P1IFG &= ~BIT3;
        __bic_SR_register_on_exit(LPM0_bits);
    }
}

//(USCI_A0, 9600 baud)
void uart_init(void)
{
    P1SEL |= BIT1 + BIT2;    // P1.1 RXD   P1.2  TXD
    P1SEL2 |= BIT1 + BIT2;

    UCA0CTL1 |= UCSSEL_2;    // SMCLK (1MHz)
    UCA0BR0 = 104;           // 1MHz / 9600 = ~104
    UCA0BR1 = 0;
    UCA0MCTL = UCBRS0;
    UCA0CTL1 &= ~UCSWRST;
}

// Tek karakter gönder
void uart_tx(char c)
{
    while (!(IFG2 & UCA0TXIFG));
    UCA0TXBUF = c;
}

// String gönder
void uart_print(char *str)
{
    while (*str) {
        uart_tx(*str++);
    }
}

// Sayý gönder
void uart_print_num(unsigned int num)
{
    char buf[6];
    int i = 0;

    if (num == 0) {
        uart_tx('0');
        return;
    }

    while (num > 0) {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    }

    while (i--) {
        uart_tx(buf[i]);
    }
}
