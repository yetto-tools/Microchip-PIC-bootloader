#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#pragma config PLLDIV = 1, CPUDIV = OSC1_PLL2, USBDIV = 1
#pragma config FOSC = INTOSCIO_EC, FCMEN = OFF, IESO = OFF
#pragma config PWRT = ON, BOR = ON, VREGEN = OFF, WDT = OFF
#pragma config PBADEN = OFF, MCLRE = ON, LVP = OFF, XINST = OFF

// RB4 and RB5 hold the observed levels. Each record is a tag and a 16-bit timer.
#define CHANNEL_MASK 	0x30U
#define SAMPLE_TAG 	0x80U
#define END_TAG 	0x40U
#define LOSS_TAG 	0x20U

static uint8_t 		queue[256];
static uint8_t 		head;
static uint8_t 		tail;

static void init_hardware(void)
{
    OSCCONbits.IRCF = 0b111;  // 8 MHz internal oscillator, SCS stays at reset value.
    ADCON1 = 0x0F;
    TRISBbits.TRISB4 = 1;
    TRISBbits.TRISB5 = 1;

    // 500000 baud, asynchronous 8N1, BRG16=1, BRGH=1, SPBRG=3.
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;
    BAUDCONbits.BRG16 = 1;
    SPBRGH = 0;
    SPBRG = 3;
    TXSTA = 0x24;
    RCSTA = 0x90;

    T1CON = 0x81;  // 16-bit Timer1, Fosc/4, one tick per 0.5 us nominally.
    PR2 = 124;
    T2CON = 0x4E;  // Timer2 interrupt flag every 10 ms, even when inputs are idle.
}

static void send_byte(uint8_t byte)
{
    while (!PIR1bits.TXIF) {
    }
    TXREG = byte;
}

static void send_record(uint8_t tag, uint16_t timer)
{
    send_byte(tag);
    send_byte((uint8_t)timer);
    send_byte((uint8_t)(timer >> 8));
}

static uint16_t read_timer(void)
{
    uint8_t low = TMR1L;  // Hold the high byte while reading the low byte.
    return ((uint16_t)TMR1H << 8) | low;
}

static bool queue_sample(uint8_t levels)
{
    if ((uint8_t)(tail - head - 1U) < 3U) {
        return false;
    }
    uint8_t low = TMR1L;
    uint8_t high = TMR1H;
    queue[head++] = SAMPLE_TAG | (levels >> 4);
    queue[head++] = low;
    queue[head++] = high;
    return true;
}

static void capture(void)
{
    for (const char *id = "P2550E1\n"; *id != '\0'; ++id) {
        send_byte((uint8_t)*id);
    }

    head = 0;
    tail = 0;
    uint8_t previous = PORTB & CHANNEL_MASK;
    uint16_t start = read_timer();
    send_record(SAMPLE_TAG | (previous >> 4), start);
    bool lost = false;

    for (;;) {
        uint8_t levels = PORTB & CHANNEL_MASK;
        if (levels != previous || PIR1bits.TMR2IF) {
            PIR1bits.TMR2IF = 0;
            previous = levels;
            if (!queue_sample(levels)) {
                lost = true;
            }
        }
        if (head != tail && PIR1bits.TXIF) {
            TXREG = queue[tail++];
        }
        if (PIR1bits.RCIF) {
            uint8_t command = RCREG;
            if (RCSTAbits.OERR) {
                RCSTAbits.CREN = 0;
                RCSTAbits.CREN = 1;
            }
            if (command == 'E') {
                break;
            }
        }
    }

    uint16_t end = read_timer();
    while (head != tail) {
        send_byte(queue[tail++]);
    }
    send_record(END_TAG | (lost ? LOSS_TAG : 0U) | (previous >> 4), end);
}

void main(void)
{
    init_hardware();
    for (;;) {
        if (RCSTAbits.OERR) {
            RCSTAbits.CREN = 0;
            RCSTAbits.CREN = 1;
        }
        if (PIR1bits.RCIF && RCREG == 'S') {
            capture();
        }
    }
}
