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
#define MS          4000U           // ticks de Timer1 en 1 ms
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
#define TASKS_AT    (STORE - ROW_WORDS)     // fila con el mapa de tareas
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

static uint16_t bit_ticks = BIT;    // setfreq acorta el bit de sertxd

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

// Canal ADC de cada B.n y C.n; 0xFF si la pata no tiene.
static const uint8_t adc_map[16] = {
    1, 2, 4, 5, 6, 10, 11, 0xFF,
    0xFF, 9, 8, 7, 0xFF, 0xFF, 0xFF, 3
};

static uint16_t adc_read(uint8_t pin)
{
    if (pin > 15U || adc_map[pin] == 0xFF) {
        return 0;
    }
    uint8_t mask = (uint8_t)(1U << (pin_map[pin] & 0x0F));
    volatile unsigned char *ansel = &ANSELA;
    volatile unsigned char *tris = &TRISA;
    if ((pin_map[pin] >> 4) == 1U) {
        ansel = &ANSELB;
        tris = &TRISB;
    } else if ((pin_map[pin] >> 4) == 2U) {
        ansel = &ANSELC;
        tris = &TRISC;
    }
    *tris |= mask;
    *ansel |= mask;
    ADCON1 = 0xA0;                      // justificado a la derecha, Fosc/32, VDD
    ADCON0 = (uint8_t)((adc_map[pin] << 2) | 1U);
    __delay_us(20);                     // carga del condensador de muestreo
    ADCON0bits.GO = 1;
    while (ADCON0bits.GO) {
    }
    uint16_t value = ((uint16_t)ADRESH << 8) | ADRESL;
    ADCON0 = 0;
    *ansel &= (uint8_t)~mask;           // vuelve a ser digital
    return value;
}

// pwmout: B.1 = CCP3 con Timer2, C.2 = CCP4 con Timer4, C.3 = CCP2 y C.5 =
// CCP1 con Timer6. A 16 MHz el prescaler ×4 da los tiempos del 20M2 a 4 MHz.
static void pwm_duty(uint8_t pin, uint16_t duty)
{
    uint8_t high = (uint8_t)(duty >> 2);
    uint8_t mode = (uint8_t)(0x0CU | ((duty & 3U) << 4));
    switch (pin) {
    case 1:  CCPR3L = high; CCP3CON = mode; break;
    case 10: CCPR4L = high; CCP4CON = mode; break;
    case 11: CCPR2L = high; CCP2CON = mode; break;
    case 13: CCPR1L = high; CCP1CON = mode; break;
    default: break;
    }
}

// timer es el T2CON que usa el 20M2: 0 apaga; 4, 5 y 6 son prescaler 1, 4 y 16.
// pwmdiv64 (7) pediría ×256, que este PIC no tiene: la pata queda apagada.
static void pwm_start(uint8_t pin, uint8_t period, uint16_t duty, uint8_t timer)
{
    static const uint8_t scale[3] = { 0x05, 0x06, 0x07 };   // ×4, ×16, ×64
    if (timer < 4U || timer > 6U) {
        switch (pin) {
        case 1:  CCP3CON = 0; break;
        case 10: CCP4CON = 0; break;
        case 11: CCP2CON = 0; break;
        case 13: CCP1CON = 0; break;
        default: return;
        }
        pin_write(pin, 0);
        return;
    }
    uint8_t control = scale[timer - 4U];
    switch (pin) {
    case 1:  PR2 = period; TMR2 = 0; T2CON = control; break;
    case 10: PR4 = period; TMR4 = 0; T4CON = control; break;
    case 11:
    case 13: PR6 = period; TMR6 = 0; T6CON = control; break;
    default: return;
    }
    pwm_duty(pin, duty);
    pin_write(pin, 0);                  // la pata como salida; manda el CCP
}

static void pwm_stop(void)
{
    CCP1CON = 0;
    CCP2CON = 0;
    CCP3CON = 0;
    CCP4CON = 0;
}

// reset: el PIC arranca de nuevo, con todas las patas como entradas.
static uint8_t program_tasks(void)
{
    return (uint8_t)flash_read(TASKS_AT);
}

#include "picaxe_run.h"

static void chip_reset(void)
{
    // Bajar las salidas antes de soltarlas descarga lo que cuelgue de ellas:
    // el 20M2 lee 0 en una pata con LED después de reset.
    LATA = 0;
    LATB = 0;
    LATC = 0;
    __delay_ms(10);     // a 32 MHz son 5 ms
    RESET();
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

// Ticks de Timer1 por bit: 2400, 1200, 600 y 4800 baudios a m4.
static uint16_t bit_time(uint8_t mode)
{
    static const uint16_t ticks[4] = { 1667U, 3333U, 6667U, 833U };
    return (uint16_t)(ticks[mode & 3U] >> speed);
}

static void pin_input(uint8_t pin)
{
    if (pin > 15U || pin_map[pin] == 0xFF) {
        return;                         // C.6 ya es entrada
    }
    uint8_t mask = (uint8_t)(1U << (pin_map[pin] & 0x0F));
    if ((pin_map[pin] >> 4) == 1U) {
        TRISB |= mask;
    } else if ((pin_map[pin] >> 4) == 2U) {
        TRISC |= mask;
    } else {
        TRISA |= mask;
    }
}

// Los modos 0 a 3 (T) reposan en alto y los 4 a 7 (N) en bajo. Se avanza el
// origen bit a bit: a 600 baudios la trama no cabe en los 16 bits del Timer1.
static void serial_put(uint8_t pin, uint8_t mode, uint8_t byte)
{
    uint16_t bit = bit_time(mode);
    uint8_t idle = (mode & 4U) ? PIN_LOW : PIN_HIGH;
    uint16_t frame = (uint16_t)((uint16_t)byte << 1) | 0x200U;  // inicio 0, parada 1
    pin_write(pin, idle);
    uint16_t start = now();
    wait_until(start, bit);
    for (uint8_t i = 0; i < 10U; ++i) {
        start += bit;
        pin_write(pin, (frame & 1U) ? idle : (uint8_t)(idle ^ 1U));
        frame >>= 1;
        wait_until(start, bit);
    }
}

// Mientras espera siguen corriendo los relojes, y 5 ms de línea de descarga en
// alto la interrumpen: así un serin no impide volver a programar.
static uint8_t serial_get(uint8_t pin, uint8_t mode, uint16_t timeout, uint8_t *byte)
{
    uint16_t bit = bit_time(mode);
    uint8_t idle = (mode & 4U) ? 0U : 1U;
    bool armed = false;
    uint8_t high_ms = 0;
    uint16_t elapsed = 0;
    pin_input(pin);
    uint16_t tick = now();
    for (;;) {
        if (pin_read(pin) == idle) {
            armed = true;
        } else if (armed) {
            break;                      // bit de inicio
        }
        if ((uint16_t)(now() - tick) >= MS) {
            tick += MS;
            run_ms();
            high_ms = RX && !disconnected ? high_ms + 1U : 0U;
            if (high_ms >= 5U) {
                return SERIN_ABORT;
            }
            if (timeout != 0xFFFFU && ++elapsed >= timeout) {
                return SERIN_TIMEOUT;
            }
        }
    }
    uint16_t start = now();
    uint16_t wait = (uint16_t)(bit + bit / 2U);
    uint8_t value = 0;
    for (uint8_t i = 0; i < 8U; ++i) {
        wait_until(start, wait);
        start += wait;
        wait = bit;
        value >>= 1;
        if (pin_read(pin) == idle) {
            value |= 0x80U;
        }
    }
    wait_until(start, bit);             // mitad del bit de parada
    *byte = value;
    return SERIN_OK;
}

// Parada segura: todos los pines de usuario vuelven a ser entradas.
static void pins_safe(void)
{
    pwm_stop();
    TRISA |= 0x16;  // RA1, RA2, RA4; RA0 sigue como salida serie
    TRISB = 0xFF;
    TRISC = 0xFF;
    LATA = 0;
    LATB = 0;
    LATC = 0;
}

static bool wait_rx(uint8_t level, uint16_t timeout_ms)
{
    uint16_t tick = now();
    while (RX != level) {
        if ((uint16_t)(now() - tick) >= MS) {
            tick += MS;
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
    uint16_t sample = bit_ticks / 2U;
    wait_until(start, sample);
    if (!RX) {
        return false;
    }
    uint8_t byte = 0;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        sample += bit_ticks;
        wait_until(start, sample);
        byte >>= 1;
        if (!RX) {
            byte |= 0x80;
        }
    }
    wait_until(start, sample + bit_ticks);
    *value = byte;
    return !RX;
}

static void send(uint8_t byte)
{
    TX = 1;
    uint16_t start = now();
    uint16_t edge = bit_ticks;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        wait_until(start, edge);
        TX = (byte & 1U) == 0;
        byte >>= 1;
        edge += bit_ticks;
    }
    wait_until(start, edge);
    TX = 0;
    wait_until(start, edge + bit_ticks);
}

static void serial_out(uint8_t byte)
{
    send(byte);
}

// Las dos filas de la descarga ocupan el principio de la RAM del usuario: el
// programa está parado y run_reset() la borra al terminar.
#define row       ((uint16_t *)ram)
#define first_row ((uint16_t *)ram + ROW_WORDS)   // se escribe al final: valida el programa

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
    uint8_t tasks = 0;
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
            tasks = first;      // el primer byte de la imagen: un bit por tarea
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
    for (uint8_t i = 0; i < ROW_WORDS; ++i) {
        row[i] = 0;
    }
    row[0] = tasks;
    flash_row(TASKS_AT, row);
    flash_row(STORE, first_row);
    return true;
}

// Con tareas el 20M2 sube su reloj; este pasa de 16 a 32 MHz (8 MHz y PLL ×4).
// El Timer1 sigue a 4 MHz, así que MS y BIT no cambian. __delay_ms() y el PWM
// sí van al doble.
static void set_clock(bool fast)
{
    if (fast) {
        OSCCON = 0xF0;      // SPLLEN, IRCF = 8 MHz
        while (!OSCSTATbits.PLLR) {
        }
        T1CON = 0x11;       // Timer1, Fosc/4 entre 2
    } else {
        OSCCON = 0x78;      // 16 MHz
        T1CON = 0x01;       // Timer1, Fosc/4
    }
}

// setfreq. El PIC ya va a 16 MHz en m4 y no pasa de 32 MHz: m8, m16 y m32
// usan 32 MHz y solo cambian los tiempos. El PWM de m16 y m32 queda como en m8.
static void set_speed(uint8_t n)
{
    set_clock(n != 0U);
    bit_ticks = (uint16_t)(BIT >> n);
}

void main(void)
{
    ANSELA = 0;
    ANSELB = 0;
    ANSELC = 0;
    // Como el 20M2, todas las entradas son TTL; este PIC arranca en Schmitt.
    INLVLA = 0;
    INLVLB = 0;
    INLVLC = 0;
    TRISAbits.TRISA5 = 1;
    TX = 0;
    TRISAbits.TRISA0 = 0;
    CCPTMRS = 0x4A;  // CCP1 y CCP2 con Timer6, CCP3 con Timer2, CCP4 con Timer4

    run_reset();
    set_clock(program_tasks() != 0U);
    uint8_t high_ms = 0;
    // Al alimentar se mira la línea antes de ejecutar, para poder regrabar un
    // programa que empiece con disconnect.
    uint8_t boot_ms = 30;
    uint16_t tick = now();
    for (;;) {
        if ((uint16_t)(now() - tick) >= MS) {
            tick += MS;
            run_ms();
            // Un byte mantiene la línea alta menos de 2 ms; 5 ms seguidos es
            // la señal de búsqueda del editor.
            high_ms = RX && !disconnected ? high_ms + 1U : 0U;
            if (boot_ms) {
                --boot_ms;
            }
            if (high_ms >= 5U) {
                pins_safe();
                set_speed(0);          // la descarga va siempre a m4
                (void)download();
                run_reset();
                set_clock(program_tasks() != 0U);
                high_ms = 0;
                tick = now();
            }
        }
        if (!boot_ms) {
            (void)run_step();
        }
    }
}
