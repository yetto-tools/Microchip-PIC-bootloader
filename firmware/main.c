#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#if defined(__16F1829)
#pragma config FOSC = INTOSC, WDTE = OFF, PWRTE = ON, MCLRE = OFF
#pragma config BOREN = ON, CLKOUTEN = OFF, IESO = OFF, FCMEN = OFF
#pragma config PLLEN = OFF, STVREN = ON, BORV = LO, LVP = OFF

#define FOSC_HZ 4000000UL
#define DIAGNOSTIC_BAUD 4800UL
#define SERIAL_RX PORTAbits.RA5
#define SERIAL_TX LATAbits.LATA0
#define LED LATCbits.LATC0

static void hardware_init(void)
{
    OSCCONbits.IRCF = 0b1101;  // 4 MHz HFINTOSC, SCS stays at reset value

    ANSELAbits.ANSA0 = 0;
    ANSELCbits.ANSC0 = 0;
    TRISAbits.TRISA5 = 1;
    SERIAL_TX = 0;
    TRISAbits.TRISA0 = 0;
    LED = 0;
    TRISCbits.TRISC0 = 0;

    OPTION_REGbits.TMR0CS = 0;
    OPTION_REGbits.PSA = 0;
    OPTION_REGbits.PS = 0;  // Timer0 uses Fosc/4 with a 1:2 prescaler for RX.
    T1CONbits.TMR1ON = 1;  // Timer1 starts at Fosc/4 with no prescaler.
}

static uint16_t timer_ticks(void)
{
    uint8_t high;
    uint8_t low;
    do {
        high = TMR1H;
        low = TMR1L;
    } while (TMR1H != high);
    return ((uint16_t)high << 8) | low;
}

#elif defined(__18F45K22)
#pragma config FOSC     = INTIO67
#pragma config PLLCFG   = OFF
#pragma config FCMEN    = OFF
#pragma config IESO     = OFF
#pragma config PWRTEN   = ON
#pragma config BOREN    = SBORDIS
#pragma config BORV     = 285
#pragma config WDTEN    = OFF
#pragma config PBADEN   = OFF
#pragma config MCLRE    = EXTMCLR
#pragma config LVP      = OFF
#pragma config XINST    = OFF

#define FOSC_HZ 8000000UL
#define DIAGNOSTIC_BAUD 9600UL
#define SERIAL_RX PORTAbits.RA4
#define SERIAL_TX LATAbits.LATA5
#define LED LATBbits.LATB0

static void hardware_init(void)
{
    // FOSC selects the internal oscillator as the primary clock at reset.
    OSCCONbits.IRCF = 0b110;  // 8 MHz HFINTOSC

    while (!OSCCONbits.HFIOFS) {}

    ANSELAbits.ANSA5 = 0;
    ANSELBbits.ANSB0 = 0;
    TRISAbits.TRISA4 = 1;
    SERIAL_TX = 0;
    TRISAbits.TRISA5 = 0;
    LED = 0;
    TRISBbits.TRISB0 = 0;

    T0CON = 0x88;  // Timer0 on, 16-bit, Fosc/4, no prescaler
}

static uint16_t timer_ticks(void)
{
    // Reading TMR0L latches the high byte in TMR0H.
    uint8_t low = TMR0L;
    return ((uint16_t)TMR0H << 8) | low;
}
#else
#error Unsupported diagnostic target
#endif

#define TIMER_HZ (FOSC_HZ / 4UL)
#define BIT_TICKS ((uint16_t)((TIMER_HZ + DIAGNOSTIC_BAUD / 2UL) / DIAGNOSTIC_BAUD))
#define LED_TOGGLE_TICKS (TIMER_HZ / 2UL)

static void wait_until(uint16_t start, uint16_t offset)
{
    while ((uint16_t)(timer_ticks() - start) < offset) {
    }
}

#if defined(__16F1829)
typedef uint8_t serial_rx_time_t;
#define serial_rx_ticks() TMR0
#define SERIAL_RX_BIT_TICKS ((BIT_TICKS + 1U) / 2U)
// Start sampling sooner to account for the time spent polling in main().
#define SERIAL_RX_START_TICKS (SERIAL_RX_BIT_TICKS / 4U)

static void serial_rx_wait(serial_rx_time_t start, serial_rx_time_t offset)
{
    // The next sample is at most 104 ticks away, less than half a Timer0 cycle.
    uint8_t deadline = start + offset;
    while ((uint8_t)(TMR0 - deadline) >= 0x80U) {
    }
}
#else
typedef uint16_t serial_rx_time_t;
#define serial_rx_ticks timer_ticks
#define serial_rx_wait wait_until
#define SERIAL_RX_BIT_TICKS BIT_TICKS
#define SERIAL_RX_START_TICKS (BIT_TICKS / 2U)
#endif

static bool serial_receive(serial_rx_time_t start, uint8_t *value)
{
    serial_rx_time_t sample = SERIAL_RX_START_TICKS;
    serial_rx_wait(start, sample);
    if (!SERIAL_RX) {
        return false;
    }

    uint8_t byte = 0;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        sample += SERIAL_RX_BIT_TICKS;
        serial_rx_wait(start, sample);
        byte >>= 1;
        if (!SERIAL_RX) {
            byte |= 0x80;
        }
    }

    serial_rx_wait(start, (serial_rx_time_t)(sample + SERIAL_RX_BIT_TICKS));
    if (SERIAL_RX) {
        return false;
    }
    *value = byte;
    return true;
}

static void serial_send(uint8_t byte)
{
    // AXE027 uses inverted levels. Idle and stop are low on the PIC pin.
    SERIAL_TX = 1;
    uint16_t start = timer_ticks();
    uint16_t edge = BIT_TICKS;

    for (uint8_t bit = 0; bit < 8; ++bit) {
        bool level = (byte & 1U) == 0;
        wait_until(start, edge);
        SERIAL_TX = level;
        byte >>= 1;
        edge += BIT_TICKS;
    }

    wait_until(start, edge);
    SERIAL_TX = 0;
    wait_until(start, edge + BIT_TICKS);
}

#if defined(__16F1829)
static void serial_send_text(const char *text)
{
    while (*text != '\0') {
        serial_send((uint8_t)*text++);
    }
}

static void serial_report_byte(uint8_t byte)
{
    const char *digits = "0123456789ABCDEF";
    serial_send_text("RX 0x");
    serial_send((uint8_t)digits[byte >> 4]);
    serial_send((uint8_t)digits[byte & 0x0F]);
    serial_send_text("\r\n");
}
#endif

void main(void)
{
    hardware_init();
#if defined(__16F1829)
    // Give the serial receiver an idle interval before the diagnostic banner.
    wait_until(timer_ticks(), (uint16_t)(TIMER_HZ / 50UL));
    serial_send_text("20M2 READY\r\n");
#endif
    uint16_t previous = timer_ticks();
    uint32_t led_ticks = 0;
    bool saw_idle = false;

    for (;;) {
        if (!SERIAL_RX) {
            saw_idle = true;
        } else if (saw_idle) {
            serial_rx_time_t start = serial_rx_ticks();
            uint8_t byte;
            saw_idle = false;
            if (serial_receive(start, &byte)) {
#if defined(__16F1829)
                serial_report_byte(byte);
#else
                serial_send(byte);
#endif
            }
        }

        uint16_t now = timer_ticks();
        led_ticks += (uint16_t)(now - previous);
        previous = now;
        if (led_ticks >= LED_TOGGLE_TICKS) {
            led_ticks -= LED_TOGGLE_TICKS;
            LED ^= 1;
        }
    }
}
