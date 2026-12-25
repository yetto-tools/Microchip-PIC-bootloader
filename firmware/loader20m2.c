// Cargador e intérprete 20M2 para PIC16F1829 (ver PROTOCOLO.md). Guarda la
// descarga en Flash y la ejecuta con picaxe_run.h.
#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#pragma config FOSC = INTOSC, WDTE = OFF, PWRTE = ON, MCLRE = OFF
#pragma config BOREN = ON, CLKOUTEN = OFF, IESO = OFF, FCMEN = OFF
#pragma config PLLEN = OFF, STVREN = ON, BORV = LO, LVP = OFF

#define RX          PORTAbits.RA5   // pin 2, invertido: reposo en 0
#define TX          LATAbits.LATA0  // pin 19, invertido
#define BIT         833U            // ticks de Timer1 (4 MHz) a 4800 baudios
// Páginas de 512 bytes; cada par de bytes es una palabra de 14 bits, una de
// Flash. Las páginas 0 a 4 son el programa (2048 bytes para el usuario); la 5 y
// la 6, los 512 bytes de table, un byte por palabra. El editor solo envía hasta
// la última que usa, y las demás conservan lo que tenían.
#define PROG_PAGES  5U
#define PAGES_MAX   7U
#define PAGE_BYTES  512U
#define DATA_BYTES  256U            // datos EEPROM, van a la del PIC
#define ROW_WORDS   32U
#define STORE       0x1900U         // Flash reservada en build.ps1
#define STORE_WORDS (PROG_PAGES * PAGE_BYTES / 2U)
#define _XTAL_FREQ  16000000UL

// Escribir la EEPROM tarda unos 5 ms y no detiene la CPU; antes de volver a
// usar los registros EE hay que esperar a que termine.
static void eeprom_wait(void)
{
    while (EECON1bits.WR) {
    }
}

static uint16_t flash_read(uint16_t address)
{
    eeprom_wait();
    EEADRL = (uint8_t)address;
    EEADRH = (uint8_t)(address >> 8);
    EECON1bits.CFGS = 0;
    EECON1bits.EEPGD = 1;
    EECON1bits.RD = 1;
    NOP();
    NOP();
    return ((uint16_t)EEDATH << 8) | EEDATL;
}

static void flash_unlock(void)
{
    EECON2 = 0x55;
    EECON2 = 0xAA;
    EECON1bits.WR = 1;
    NOP();
    NOP();
}

static void flash_row(uint16_t address, const uint16_t *words)
{
    eeprom_wait();
    EECON1bits.CFGS = 0;
    EECON1bits.EEPGD = 1;
    EECON1bits.WREN = 1;
    EEADRL = (uint8_t)address;
    EEADRH = (uint8_t)(address >> 8);
    EECON1bits.FREE = 1;  // borrar la fila
    flash_unlock();
    if (words) {
        EECON1bits.LWLO = 1;
        for (uint8_t i = 0; i < ROW_WORDS; ++i) {
            EEADRL = (uint8_t)(address + i);
            EEDATH = (uint8_t)(words[i] >> 8);
            EEDATL = (uint8_t)words[i];
            if (i == ROW_WORDS - 1U) {
                EECON1bits.LWLO = 0;  // la última escribe la fila entera
            }
            flash_unlock();
        }
    }
    EECON1bits.WREN = 0;
}

static uint8_t data_read(uint8_t address)
{
    eeprom_wait();
    EECON1bits.CFGS = 0;
    EECON1bits.EEPGD = 0;
    EEADRL = address;
    EECON1bits.RD = 1;
    return EEDATL;
}

// No espera a que termine: durante la descarga hay que seguir recibiendo.
static void data_write(uint8_t address, uint8_t value)
{
    if (data_read(address) == value) {
        return;         // no gastar la celda
    }
    EEDATL = value;
    EECON1bits.WREN = 1;
    flash_unlock();
    EECON1bits.WREN = 0;
}

static uint16_t program_word(uint16_t index)
{
    return flash_read(STORE + index);
}

// Patilla de cada B.n y C.n en el PIC16F1829: puerto (0=A, 1=B, 2=C) y bit.
// C.6 (RA3) es solo entrada.
static const uint8_t pin_map[16] = {
    0x01, 0x02, 0x20, 0x21, 0x22, 0x14, 0x15, 0x16,
    0x17, 0x27, 0x26, 0x23, 0x24, 0x25, 0xFF, 0x04
};

static void pin_write(uint8_t pin, uint8_t action)
{
    if (pin > 15U || pin_map[pin] == 0xFF) {
        return;
    }
    uint8_t mask = (uint8_t)(1U << (pin_map[pin] & 0x0F));
    volatile unsigned char *lat = &LATA;
    volatile unsigned char *tris = &TRISA;
    if ((pin_map[pin] >> 4) == 1U) {
        lat = &LATB;
        tris = &TRISB;
    } else if ((pin_map[pin] >> 4) == 2U) {
        lat = &LATC;
        tris = &TRISC;
    }
    if (action == 2U) {
        *lat ^= mask;
    } else if (action == 1U) {
        *lat |= mask;
    } else {
        *lat &= (uint8_t)~mask;
    }
    *tris &= (uint8_t)~mask;
}

static uint8_t pin_read(uint8_t pin)
{
    uint8_t where = pin == 14U ? 0x03 : pin_map[pin & 15U];  // C.6 = RA3
    uint8_t port = (where >> 4) == 1U ? PORTB : (where >> 4) == 2U ? PORTC : PORTA;
    return (port >> (where & 0x0F)) & 1U;
}

#include "picaxe_run.h"

// Parada segura: todos los pines de usuario vuelven a ser entradas.
static void pins_safe(void)
{
    TRISA |= 0x16;  // RA1, RA2, RA4; RA0 sigue como salida serie
    TRISB = 0xFF;
    TRISC = 0xFF;
    LATA = 0;
    LATB = 0;
    LATC = 0;
}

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

static void serial_out(uint8_t byte)
{
    send(byte);
}

static uint16_t row[ROW_WORDS];
static uint16_t first_row[ROW_WORDS];   // se escribe al final: valida el programa

static bool echo_byte(uint8_t *value)
{
    if (!receive(value, 500)) {
        return false;
    }
    send(*value);
    return true;
}

// Los N bloques extra llegan del último al primero; la página 0 llega al final.
// La palabra k de una página p son sus bytes 2k+1 y 2k+2; la última toma el
// byte bajo del primer byte de la página siguiente, que ya llegó.
static bool download(void)
{
    for (uint8_t i = 0; i < 64; ++i) {
        send(0xF0);
    }
    send(0xA5);
    send(0x8A);  // 20M2, firmware 8.A

    uint8_t byte, extra;
    if (!wait_rx(0, 3000) || !receive(&byte, 500) || byte != 0xAA ||
        !receive(&extra, 100) || extra >= PAGES_MAX) {
        return false;
    }
    // La última palabra de las páginas 4 y 5 guarda el primer byte de la
    // siguiente mitad de table: si esta no llega, hay que conservarlo.
    uint8_t next_low = extra >= PROG_PAGES - 1U
        ? (uint8_t)flash_read(STORE + (uint16_t)extra * 256U + 255U) : 0U;
    for (uint8_t page = extra;; --page) {
        uint8_t first, high = 0;
        if (!receive(&first, 500)) {
            return false;
        }
        // Las escrituras en Flash detienen la CPU unos ms: van siempre antes
        // del eco, para que el editor espere. El borrado no puede ir tras
        // AA N, porque el primer byte llega pegado a N y se perdería.
        if (page == extra) {
            flash_row(STORE, 0);  // invalida el programa anterior
        }
        send(first);
        for (uint16_t at = 1; at < PAGE_BYTES; ++at) {
            if (!receive(&byte, 500)) {
                return false;
            }
            if (at & 1U) {
                high = byte & 0x3F;
            }
            if (!(at & 1U) || at == PAGE_BYTES - 1U) {  // palabra completa
                uint8_t k;
                uint16_t word;
                if (at & 1U) {
                    k = 255;
                    word = ((uint16_t)high << 8) | next_low;
                } else {
                    k = (uint8_t)(at / 2U - 1U);
                    word = ((uint16_t)high << 8) | byte;
                }
                uint8_t slot = k % ROW_WORDS;
                row[slot] = word;
                if (page == 0 && k < ROW_WORDS) {
                    first_row[slot] = word;
                } else if (slot == ROW_WORDS - 1U) {
                    flash_row(STORE + (uint16_t)page * 256U + (k - slot), row);
                }
            }
            send(byte);
        }
        next_low = first;
        if (page == 0) {
            break;
        }
    }
    for (uint16_t i = 0; i < DATA_BYTES; ++i) {
        if (!echo_byte(&byte)) {
            return false;
        }
        data_write((uint8_t)i, byte);
    }
    if (!receive(&byte, 500) || byte != 0x69) {
        return false;
    }
    flash_row(STORE, first_row);
    return true;
}

void main(void)
{
    OSCCONbits.IRCF = 0b1111;  // 16 MHz HFINTOSC
    ANSELA = 0;
    ANSELB = 0;
    ANSELC = 0;
    TRISAbits.TRISA5 = 1;
    TX = 0;
    TRISAbits.TRISA0 = 0;
    T1CON = 0x01;  // Timer1, Fosc/4
    PR2 = 249;
    T2CON = 0x06;  // Fosc/4, 1:16: bandera cada 1 ms

    run_reset();
    uint16_t pause_ms = 0;
    uint8_t high_ms = 0;
    for (;;) {
        if (PIR1bits.TMR2IF) {  // cada 1 ms
            PIR1bits.TMR2IF = 0;
            if (pause_ms) {
                --pause_ms;
            }
            // Un byte mantiene la línea alta menos de 2 ms; 5 ms seguidos es
            // la señal de búsqueda del editor.
            high_ms = RX ? high_ms + 1U : 0U;
            if (high_ms >= 5U) {
                pins_safe();
                (void)download();
                run_reset();
                pause_ms = 0;
                high_ms = 0;
            }
        }
        if (!pause_ms) {
            pause_ms = run_step();
        }
    }
}
