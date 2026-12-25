// Cargador 20M2 para PIC16F1829, hito 2: saluda y devuelve el eco de la
// descarga (ver PROTOCOLO.md). Todavía no guarda ni ejecuta el programa.
#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#pragma config FOSC = INTOSC, WDTE = OFF, PWRTE = ON, MCLRE = OFF
#pragma config BOREN = ON, CLKOUTEN = OFF, IESO = OFF, FCMEN = OFF
#pragma config PLLEN = OFF, STVREN = ON, BORV = LO, LVP = OFF

#define RX          PORTAbits.RA5   // pin 2, invertido: reposo en 0
#define TX          LATAbits.LATA0  // pin 19, invertido
#define LED         LATCbits.LATC0  // pin 16
#define BIT         833U            // ticks de Timer1 (4 MHz) a 4800 baudios
#define DATA_BYTES  768U
#define _XTAL_FREQ  16000000UL

static uint16_t now(void)
{
    uint8_t high, low;
    do {
        high = TMR1H;
        low = TMR1L;
    } while (TMR1H != high);
    return ((uint16_t)high << 8) | low;
}

static void wait_until(uint16_t start, uint16_t offset)
{
    while ((uint16_t)(now() - start) < offset) {
    }
}

static bool wait_rx(uint8_t level, uint16_t timeout_ms)
{
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    while (RX != level) {
        if (PIR1bits.TMR2IF) {  // cada 1 ms
            PIR1bits.TMR2IF = 0;
            if (--timeout_ms == 0) {
                return false;
            }
        }
    }
    return true;
}

static bool receive(uint8_t *value, uint16_t timeout_ms)
{
    if (!wait_rx(1, timeout_ms)) {
        return false;
    }
    uint16_t start = now();
    uint16_t sample = BIT / 2U;
    wait_until(start, sample);
    if (!RX) {
        return false;
    }
    uint8_t byte = 0;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        sample += BIT;
        wait_until(start, sample);
        byte >>= 1;
        if (!RX) {
            byte |= 0x80;
        }
    }
    wait_until(start, sample + BIT);
    *value = byte;
    return !RX;
}

static void send(uint8_t byte)
{
    TX = 1;
    uint16_t start = now();
    uint16_t edge = BIT;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        wait_until(start, edge);
        TX = (byte & 1U) == 0;
        byte >>= 1;
        edge += BIT;
    }
    wait_until(start, edge);
    TX = 0;
    wait_until(start, edge + BIT);
}

static bool download(void)
{
    for (uint8_t i = 0; i < 64; ++i) {
        send(0xF0);
    }
    send(0xA5);
    send(0x8A);  // 20M2, firmware 8.A

    uint8_t byte;
    if (!wait_rx(0, 3000) || !receive(&byte, 500) || byte != 0xAA ||
        !receive(&byte, 100) || byte != 0x00) {
        return false;
    }
    for (uint16_t i = 0; i < DATA_BYTES; ++i) {
        if (!receive(&byte, 500)) {
            return false;
        }
        send(byte);
    }
    return receive(&byte, 500) && byte == 0x69;
}

static void blink(uint8_t times, uint8_t ticks_10ms)
{
    while (times--) {
        LED ^= 1;
        for (uint8_t i = 0; i < ticks_10ms; ++i) {
            __delay_ms(10);
        }
    }
}

void main(void)
{
    OSCCONbits.IRCF = 0b1111;  // 16 MHz HFINTOSC
    ANSELA = 0;
    ANSELC = 0;
    TRISAbits.TRISA5 = 1;
    TX = 0;
    TRISAbits.TRISA0 = 0;
    LED = 0;
    TRISCbits.TRISC0 = 0;
    T1CON = 0x01;  // Timer1, Fosc/4
    PR2 = 249;
    T2CON = 0x06;  // Fosc/4, 1:16: bandera cada 1 ms

    uint16_t idle_ms = 0;
    for (;;) {
        // Un byte mantiene la línea alta menos de 2 ms; más de 5 ms es la
        // señal de búsqueda del editor.
        if (RX && !wait_rx(0, 5)) {
            LED = 1;
            if (download()) {
                LED = 0;
                blink(20, 10);  // descarga completa: parpadeo rápido
            }
            LED = 0;
        }
        if (PIR1bits.TMR2IF) {
            PIR1bits.TMR2IF = 0;
            if (++idle_ms >= 500) {
                idle_ms = 0;
                LED ^= 1;
            }
        }
    }
}
