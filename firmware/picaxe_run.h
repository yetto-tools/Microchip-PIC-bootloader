// Intérprete del formato observado (ver PROTOCOLO.md). Sin dependencias del
// PIC: firmware/loader20m2.c aporta program_word(), pin_write(), pin_read(),
// serial_out(), data_read(), data_write(), adc_read(), pwm_start(),
// pwm_duty(), pwm_stop(), chip_reset(), program_tasks(), set_speed(),
// serial_put() y serial_get().
#define OP_HIGH     0x00U   // 00000
#define OP_LOW      0x01U   // 00001
#define OP_TOGGLE   0x04U   // 00100
#define OP_RANDOM   0x10U   // 10000
#define RANDOM_TAPS 0x8016U // bits 1, 2, 4 y 15
#define OP_LET      0x0AU   // 01010
#define OP_READ     0x0BU   // 01011
#define OP_WRITE    0x0CU   // 01100
#define OP_END      0x0DU   // 01101
#define OP_READADC  0x07U   // 00111: readadc y readadc10
#define OP_PWMOUT   0x16U   // 10110
#define OP_GOSUB    0x0EU   // 01110
#define OP_PAUSE    0x0FU   // 01111
#define OP_IF       0x18U   // 11000
#define OP_SEROUT   0x13U   // 10011
#define OP_SERIN    0x14U   // 10100
#define SERIN_TIMEOUT 0U
#define SERIN_OK      1U
#define SERIN_ABORT   2U
#define SERIN_LIST    20U     // calificadores más variables de un serin
#define SERTXD      0x2343U // 14 bits fijos de sertxd: pata y velocidad
#define OP_MATH     0x15U   // 10101
#define OP_NEXT     0x17U   // 10111
#define OP_GOTO     0x19U   // 11001
#define OP_LOOK     0x1AU   // 11010: lookup, lookdown, on…goto y readtable
#define OP_RETURN   0x1BU   // 11011
#define OP_TABLECOPY 0x1FU  // 11111
#define GOTO_BASE   22U
#define LOOK_POKE   7U      // OP_LOOK: setfreq: el valor que iría a OSCCON
#define TABLE_BYTES 512U    // datos de table, tras las páginas de programa
#define TABLECOPY_TAIL 0x675U   // bits que siguen a su código de orden
#define TABLE_GAP   16U     // bits entre el programa y la tabla de retornos
#define STACK_DEPTH 8U
#define VAR_BYTES   28U     // b0..b27
#ifndef RAM_BYTES
#define RAM_BYTES   512U    // como el 20M2; las direcciones 0..27 son b0..b27
#endif
#define VAR_BPTR    0x77U   // códigos de variable especiales
#define VAR_AT      0x79U   // @bptr
#define VAR_AT_INC  0x7BU
#define VAR_AT_DEC  0x7DU
#define VAR_TEMP    0x71U   // temporal que usa swap
#define VAR_TIME    0x3FU   // segundos desde el arranque
#define TIME_TAIL   0x618U  // tras 11111: disabletime (+11000) y enabletime (+11001)
#define VAR_TASK    0x31U   // número de la tarea en curso
#define TASKS       8U      // start0: … start7:
#define TASK_TICK   20U     // ms: resolución de pause con varias tareas
#define BIT_OF(n)   ((uint8_t)(1U << (n)))
#define TOGGLE_SUSPEND 7U   // los 3 bits tras la pata de toggle
#define TOGGLE_RESUME  6U
#define TOGGLE_RESTART 5U
#define SWAP_LOCK   36U     // dirección que swap marca al empezar y al acabar
#define PIN_LOW     0U
#define PIN_HIGH    1U
#define PIN_TOGGLE  2U

static uint16_t program_word(uint16_t index);       // palabras de 14 bits
static void pin_write(uint8_t pin, uint8_t action); // 0..7 = B, 8..15 = C
static uint8_t pin_read(uint8_t pin);               // 0 o 1
static void serial_out(uint8_t byte);
static uint8_t data_read(uint8_t address);
static void data_write(uint8_t address, uint8_t value);
static uint16_t adc_read(uint8_t pin);              // 0..1023
static void pwm_start(uint8_t pin, uint8_t period, uint16_t duty, uint8_t timer);
static void pwm_duty(uint8_t pin, uint16_t duty);
static void pwm_stop(void);
static void chip_reset(void);                     // orden reset
static void set_speed(uint8_t n);                 // setfreq: reloj m4 × 2^n
static void serial_put(uint8_t pin, uint8_t mode, uint8_t byte);
// timeout en ms reales (0xFFFF = sin límite); devuelve SERIN_*.
static uint8_t serial_get(uint8_t pin, uint8_t mode, uint16_t timeout, uint8_t *byte);
static uint8_t program_tasks(void);               // un bit por tarea; 0 = sin tareas

static uint16_t pc;          // posición en bits
static uint16_t length;      // bits del programa; 0 = nada que ejecutar

// Las tareas se turnan orden a orden, como en el 20M2. La posición de la tarea
// en curso está en pc; la de las demás, en task_pc.
static uint8_t task;
static uint8_t alive;                 // un bit por tarea que existe
static uint8_t suspended;
static uint8_t tick_ms;
static uint16_t task_pc[TASKS];
static uint16_t wait_ms[TASKS];       // lo que queda de su pause
static uint16_t stack[TASKS][STACK_DEPTH];   // direcciones de retorno
static uint8_t depth[TASKS];
static uint8_t ram[RAM_BYTES];
static uint16_t bptr;
static uint16_t temp;
static uint16_t seconds;
static uint16_t milliseconds;
static bool time_off;
static bool disconnected;              // disconnect: la plataforma no busca descargas
static uint8_t speed;                 // setfreq: 0 = m4, 1 = m8, 2 = m16, 3 = m32
// Milisegundos de cada paso de time según setfreq (manual de PICAXE).
static const uint16_t second_ms[4] = { 1000U, 2000U, 1000U, 500U };

// Palabra por la que va la lectura y bit donde empieza. Se avanza con sumas:
// dividir entre 14 en cada lectura hacía el programa 3 veces más lento.
static uint16_t word_index, word_base;

static uint16_t take(uint8_t count)
{
    uint16_t offset = pc - word_base;
    if (offset >= 14U) {
        if (offset < 28U) {                 // la palabra siguiente
            ++word_index;
            word_base += 14U;
        } else {                            // un salto: aquí sí se divide
            word_index = pc / 14U;
            word_base = word_index * 14U;
        }
        offset = pc - word_base;
    }
    uint16_t word = program_word(1U + word_index);
    uint16_t mask = (uint16_t)(0x2000U >> (uint8_t)offset);
    uint16_t value = 0;
    pc += count;
    for (;;) {
        value <<= 1;
        if (word & mask) {
            value |= 1U;
        }
        if (!--count) {
            return value;
        }
        mask >>= 1;
        if (!mask) {
            ++word_index;
            word_base += 14U;
            word = program_word(1U + word_index);
            mask = 0x2000U;
        }
    }
}
// Entrada n (desde 1) de la tabla que sigue al programa: el retorno del gosub
// número n o, en las entradas 1 a 7, dónde empieza la tarea n.
static uint16_t table_entry(uint8_t number)
{
    uint16_t keep = pc;
    pc = (uint16_t)(length + TABLE_GAP + 14U * (number - 1U));
    uint16_t target = take(14) - GOTO_BASE;
    pc = keep;
    return target < length ? target : length;
}

static uint16_t task_start(uint8_t n)
{
    return n ? table_entry(n) : 0U;
}

static void run_reset(void)
{
    disconnected = false;
    seconds = 0;
    milliseconds = 0;
    time_off = false;
    speed = 0;
    for (uint16_t i = 0; i < RAM_BYTES; ++i) {
        ram[i] = 0;
    }
    bptr = 0;
    uint16_t total = program_word(0);  // bits + 24
    length = (total > 24U && total <= 24U + (STORE_WORDS - 1U) * 14U) ? total - 24U : 0U;
    alive = program_tasks();
    if (!alive) {
        alive = 1;
    }
    suspended = 0;
    tick_ms = 0;
    for (uint8_t n = 0; n < TASKS; ++n) {
        task_pc[n] = (alive & BIT_OF(n)) ? task_start(n) : 0U;
        wait_ms[n] = 0;
        depth[n] = 0;
    }
    task = TASKS - 1U;          // el primer turno es el de la tarea 0
    pc = task_pc[task];
}

static uint8_t ram_read(uint16_t address)
{
    return ram[address % RAM_BYTES];
}

static void ram_write(uint16_t address, uint8_t value)
{
    ram[address % RAM_BYTES] = value;
}

// La plataforma la llama cada milisegundo.
static void run_ms(void)
{
    // Con varias tareas el 20M2 cuenta las pausas a saltos de unos 20 ms: así
    // dos pause iguales terminan en el mismo turno.
    uint8_t passed = 1;
    if (alive != 1U) {
        if (++tick_ms < TASK_TICK) {
            passed = 0;
        } else {
            tick_ms = 0;
            passed = TASK_TICK;
        }
    }
    // Las pausas duran la mitad cada vez que setfreq dobla el reloj.
    passed = (uint8_t)(passed << speed);
    for (uint8_t n = 0; n < TASKS; ++n) {
        wait_ms[n] = wait_ms[n] > passed ? (uint16_t)(wait_ms[n] - passed) : 0U;
    }
    if (++milliseconds >= second_ms[speed]) {
        milliseconds = 0;
        if (!time_off) {
            ++seconds;
        }
    }
}

// Código de variable (7 bits): banco (b0..b13 / b14..b27), bit de palabra e índice + 2.
static uint16_t var_read(uint8_t code)
{
    if (code == VAR_TEMP) {
        return temp;
    }
    if (code == VAR_TIME) {
        return seconds;
    }
    if (code == VAR_TASK) {
        return task;
    }
    if (code == VAR_BPTR) {
        return bptr % RAM_BYTES;    // de 511 pasa a 0
    }
    if (code == VAR_AT || code == VAR_AT_INC || code == VAR_AT_DEC) {
        uint8_t value = ram_read(bptr);
        if (code != VAR_AT) {
            bptr += code == VAR_AT_INC ? 1U : 0xFFFFU;
        }
        return value;
    }
    if (!(code & 0x30U)) {   // pinB.n, pinC.n
        return pin_read(code & 0x0FU);
    }
    if ((code & 0x30U) == 0x10U) {   // bit0..bit31: los bits de b0..b3
        uint8_t n = (uint8_t)((code & 0x0FU) + (code >> 6) * 16U);
        return (ram[n >> 3] >> (n & 7U)) & 1U;
    }
    uint8_t at = (uint8_t)((code & 0x0FU) - 2U + (code >> 6) * 14U);
    if (code & 0x10U) {
        return at < VAR_BYTES - 1U ? (uint16_t)(ram[at] | ((uint16_t)ram[at + 1U] << 8)) : 0U;
    }
    return at < VAR_BYTES ? ram[at] : 0U;
}

static void var_write(uint8_t code, uint16_t value)
{
    if (code == VAR_TEMP) {
        temp = value;
        return;
    }
    if (code == VAR_TIME) {
        seconds = value;
        return;
    }
    if ((code & 0x30U) == 0x10U) {
        uint8_t n = (uint8_t)((code & 0x0FU) + (code >> 6) * 16U);
        uint8_t mask = (uint8_t)(1U << (n & 7U));
        ram[n >> 3] = (value & 1U) ? (uint8_t)(ram[n >> 3] | mask) : (uint8_t)(ram[n >> 3] & ~mask);
        return;
    }
    if (code == VAR_BPTR) {
        bptr = value;
        return;
    }
    if (code == VAR_AT || code == VAR_AT_INC || code == VAR_AT_DEC) {
        ram_write(bptr, (uint8_t)value);
        if (code != VAR_AT) {
            bptr += code == VAR_AT_INC ? 1U : 0xFFFFU;
        }
        return;
    }
    uint8_t at = (uint8_t)((code & 0x0FU) - 2U + (code >> 6) * 14U);
    if (!(code & 0x20U) || at >= VAR_BYTES) {
        return;
    }
    ram[at] = (uint8_t)value;
    if ((code & 0x10U) && at < VAR_BYTES - 1U) {
        ram[at + 1U] = (uint8_t)(value >> 8);
    }
}

// Operando: 1 + constante, o 0 + variable.
static uint16_t take_operand(void)
{
    if (!take(1)) {
        return var_read((uint8_t)take(7));
    }
    switch (take(2)) {
    case 0: return take(1);
    case 1: return take(4);
    case 2: return take(8);
    default: return take(16);
    }
}

static void jump(uint16_t target)
{
    target -= GOTO_BASE;
    pc = target < length ? target : length;
}

// let con operaciones, de izquierda a derecha y en 16 bits.
static void run_math(void)
{
    uint16_t value = take_operand();
    uint8_t dest = (uint8_t)take(7);
    // Leer el destino no debe mover bptr: @bptrinc y @bptrdec se leen como @bptr.
    uint16_t result = var_read((dest & VAR_AT) == VAR_AT ? VAR_AT : dest);
    for (;;) {
        uint8_t op = (uint8_t)take(4);
        switch (op) {
        case 0x0: result = (uint16_t)(0U - value); break;       // = -valor
        case 0x1: result = value; break;                        // =
        case 0x2: result -= value; break;                       // -
        case 0x3: result += value; break;                       // +
        case 0x4: result *= value; break;                       // *
        case 0x5: result = (uint16_t)(((uint32_t)result * value) >> 16); break;   // **
        case 0x6: if (value) { result %= value; } break;        // //
        case 0x7: if (value) { result /= value; } break;        // /
        case 0x8: result &= (uint16_t)~value; break;            // andnot
        case 0x9: result &= value; break;                       // and
        case 0xA: result |= (uint16_t)~value; break;            // ornot
        case 0xB: result |= value; break;                       // or
        case 0xC: result = (uint16_t)~(result ^ value); break;  // xnor
        case 0xD: result ^= value; break;                       // xor
        case 0xE: if (result < value) { result = value; } break;    // min
        case 0xF: if (result > value) { result = value; } break;    // max
        default: length = 0; return;
        }
        if (!take(1)) {
            break;
        }
        value = take_operand();
    }
    var_write(dest, result);
}

static void run_next(void)
{
    uint16_t step = take_operand();
    uint8_t var = (uint8_t)take(7);
    uint8_t up = (uint8_t)take(1);
    uint16_t high = take_operand();    // el mayor de inicio y fin,
    uint16_t low = take_operand();     // sea cual sea el sentido
    uint16_t target = take(14);

    uint16_t old = var_read(var);
    uint16_t value = up ? old + step : old - step;
    bool wrapped = up ? (value < old || (!(var & 0x10U) && value > 255U)) : value > old;
    var_write(var, value);
    if (!wrapped && value >= low && value <= high) {
        jump(target);
    }
}

// Comparaciones encadenadas con and/or, agrupadas por la derecha como en el 20M2:
// a and b or c = a and (b or c). Si se cumple, salta.
static void run_if(void)
{
    bool result = false;
    bool decided = false;
    uint8_t join;
    do {
        uint16_t value = take_operand();
        uint16_t left = var_read((uint8_t)take(7));
        uint8_t code = (uint8_t)take(5);   // 2 bits de unión + 3 de comparación
        bool test;
        switch (code & 7U) {
        case 1: test = left < value; break;
        case 2: test = left > value; break;
        case 3: test = left != value; break;
        case 4: test = left == value; break;
        case 5: test = left <= value; break;
        case 6: test = left >= value; break;
        default: length = 0; return;
        }
        join = code >> 3;
        if (!decided) {             // un falso ante and, o un cierto ante or
            result = test;
            decided = join == (test ? 3U : 2U);
        }
    } while (join >= 2U);
    uint16_t target = take(14);
    if (result) {
        jump(target);
    }
}

// Por dónde salen los bytes: 0xFF = sertxd; si no, la pata y el modo de serout.
static uint8_t out_pin, out_mode;

static void emit(uint8_t byte)
{
    if (out_pin == 0xFFU) {
        serial_out(byte);
    } else {
        serial_put(out_pin, out_mode, byte);
    }
}

static void send_number(uint16_t value)
{
    char digits[5];
    uint8_t n = 0;
    do {
        digits[n++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value);
    while (n) {
        emit((uint8_t)digits[--n]);
    }
}

static void send_value(void)
{
    uint16_t value = take_operand();
    if (take(1)) {                      // «#»: en ASCII
        send_number(value);
    } else {
        emit((uint8_t)value);
    }
}

// serout: pata, modo (T2400, T1200, T600, T4800 y +4 los N) y la lista, cada
// valor con su «#»; entre valores va un 1 y un 0 cierra. sertxd es lo mismo por
// B.0, y sus 14 bits fijos acaban justo antes del 1 que abre el primer valor.
static void run_serout(void)
{
    if (take(14) == SERTXD) {
        out_pin = 0xFFU;
        while (pc < length && take(1)) {
            send_value();
        }
        return;
    }
    pc -= 14U;
    out_pin = (uint8_t)take_operand();
    out_mode = (uint8_t)take_operand() & 7U;
    do {
        send_value();
    } while (pc < length && take(1));
}

// Un byte de serin. Si no llega a tiempo salta a «target»; false = dejar la orden.
static bool serin_byte(uint8_t pin, uint8_t mode, uint16_t timeout, uint16_t target, uint8_t *byte)
{
    uint8_t got = serial_get(pin, mode, timeout, byte);
    if (got == SERIN_OK) {
        return true;
    }
    if (got == SERIN_TIMEOUT) {
        jump(target);
    } else {
        length = 0;                     // el editor quiere descargar
    }
    return false;
}

// serin: pata, modo, timeout (0xFFFF = sin límite), salto si vence, los
// calificadores y las variables.
static void run_serin(void)
{
    uint8_t pin = (uint8_t)take_operand();
    uint8_t mode = (uint8_t)take_operand() & 7U;
    uint16_t timeout = 0xFFFFU;
    if (take(1)) {
        timeout = take_operand();
    }
    if (timeout != 0xFFFFU) {
        timeout >>= speed;              // como pause, se acorta con setfreq
    }
    uint16_t target = take(14);
    uint8_t byte;
    bool more = true;                   // sin calificadores hay alguna variable
    static uint8_t wanted[SERIN_LIST];  // calificadores y, detrás, las variables
    uint8_t count = 0;
    if (take(1)) {
        count = 1;
        wanted[0] = (uint8_t)take_operand();
        (void)take(14);                 // posición que el 20M2 usa para sí
        while (pc < length && take(1)) {
            uint8_t value = (uint8_t)take_operand();
            if (count < SERIN_LIST) {
                wanted[count++] = value;
            }
        }
        more = take(1) != 0U;
    }
    // Los destinos se leen antes de recibir: sacarlos de la Flash entre byte y
    // byte hace perder el bit de inicio del siguiente.
    uint8_t total = 0;
    while (more && pc < length) {
        uint8_t entry = (uint8_t)take(8);   // bit 7 = «#», resto = variable
        if (count + total < SERIN_LIST) {
            wanted[count + total++] = entry;
        }
        more = take(1) != 0U;
    }
    for (uint8_t n = 0; n < count;) {
        if (!serin_byte(pin, mode, timeout, target, &byte)) {
            return;
        }
        n = byte == wanted[n] ? (uint8_t)(n + 1U) : (byte == wanted[0] ? 1U : 0U);
    }
    for (uint8_t i = 0; i < total; ++i) {
        uint8_t entry = wanted[count + i];
        uint8_t var = entry & 0x7FU;
        if (!serin_byte(pin, mode, timeout, target, &byte)) {
            return;
        }
        if (entry & 0x80U) {          // «#»: cifras ASCII; descarta lo que no sea cifra
            uint16_t value = 0;
            while (byte < '0' || byte > '9') {
                if (!serin_byte(pin, mode, timeout, target, &byte)) {
                    return;
                }
            }
            do {
                // x*10 sin multiplicar: el PIC16 no tiene multiplicador
                value = (uint16_t)((value << 3) + (value << 1) + (byte - '0'));
                if (!serin_byte(pin, mode, timeout, target, &byte)) {
                    return;
                }
            } while (byte >= '0' && byte <= '9');
            var_write(var, value);
        } else {
            var_write(var, byte);
        }
    }
}

// table empieza en la última palabra de la página 4 del programa.
static uint8_t table_read(uint16_t address)
{
    return (uint8_t)program_word((uint16_t)(STORE_WORDS - 1U + address % TABLE_BYTES));
}

// El compilador convierte pwmduty en escrituras a registros del 20M2. La
// secuencia es fija salvo la pata (estos 11 bits) y el ciclo, que va dos veces;
// se reconoce y se saltan los bits de en medio y del final.
static void run_pwmduty(uint16_t pin_bits)
{
    uint8_t pin;
    switch (pin_bits) {
    case 0x6D3U: pin = 1; break;        // B.1
    case 0x6DAU: pin = 10; break;       // C.2
    case 0x6BAU: pin = 11; break;       // C.3
    case 0x6B3U: pin = 13; break;       // C.5
    default:
        length = 0;                     // otra orden 11111: sin implementar
        return;
    }
    pc += 37U;
    uint16_t duty = take_operand();
    pc += 70U;
    (void)take_operand();
    pc += 74U;
    pwm_duty(pin, duty);
}

static void run_extended(void)
{
    uint16_t tail = take(11);
    if (tail == TIME_TAIL) {
        uint8_t which = (uint8_t)take(5);
        if ((which & 0x1EU) == 0x18U) {
            time_off = which == 0x18U;
        } else {
            length = 0;
        }
        return;
    }
    if (tail != TABLECOPY_TAIL) {
        run_pwmduty(tail);
        return;
    }
    uint16_t at = take_operand();
    uint16_t count = take_operand();
    for (; count && at < TABLE_BYTES; --count, ++at) {
        ram_write(at, table_read(at));
    }
}

// El compilador convierte setfreq en escribir OSCCON con estos valores.
static void run_setfreq(uint8_t value)
{
    uint8_t n;
    switch (value) {
    case 0x6AU: n = 0; break;   // m4 y mdefault
    case 0x72U: n = 1; break;   // m8
    case 0x7AU: n = 2; break;   // m16
    case 0xF2U: n = 3; break;   // m32
    default:
        length = 0;             // otra frecuencia: sin implementar
        return;
    }
    if (alive == 1U) {          // con tareas el reloj lo gobierna el firmware
        speed = n;
        set_speed(n);
    }
}

// lookup: el valor número «key». lookdown: el número del último valor igual a
// «key» (así responde el 20M2). Si no hay, el destino no cambia.
static void run_look(void)
{
    uint8_t kind = (uint8_t)take(4);    // 0000 on…goto, 0001 lookup, 0010 lookdown
    uint16_t key = take_operand();
    if (kind == LOOK_POKE) {
        run_setfreq((uint8_t)key);
        return;
    }
    if (kind == 0xEU) {                 // readtable: key es la dirección
        (void)take(1);                  // siempre 1: una variable por orden
        var_write((uint8_t)take(7), table_read(key));
        return;
    }
    if (kind == 0U) {                   // también branch
        uint16_t index = 0, target = 0;
        bool found = false;
        do {
            uint16_t here = take(14);
            if (index++ == key) {
                target = here;
                found = true;
            }
        } while (pc < length && take(1));
        if (found) {
            jump(target);
        }
        return;
    }
    uint8_t dest = (uint8_t)take(7);
    uint16_t result = 0;
    bool found = false;
    uint16_t index = 0;
    do {
        uint16_t value = take_operand();
        if (kind == 1U ? index == key : value == key) {
            found = true;
            result = kind == 1U ? value : index;
        }
        ++index;
    } while (pc < length && take(1));
    if (found) {
        var_write(dest, result);
    }
}

// El mismo registro de desplazamiento que el 20M2; con 0 arranca como con 1.
// En una variable de byte la parte alta cuenta como 0.
static void run_random(void)
{
    uint8_t var = (uint8_t)take(7);
    uint16_t value = var_read(var);
    if (!value) {
        value = 1;
    }
    uint16_t taps = value & RANDOM_TAPS;
    uint8_t parity = (uint8_t)(taps ^ (taps >> 8));
    parity ^= (uint8_t)(parity >> 4);
    parity ^= (uint8_t)(parity >> 2);
    parity ^= (uint8_t)(parity >> 1);
    var_write(var, (uint16_t)(value << 1) | (parity & 1U));
}

// toggle, o suspend, resume y restart: el mismo código con otra terminación.
static void run_toggle(void)
{
    uint8_t value = (uint8_t)take_operand();
    uint8_t kind = (uint8_t)take(3);
    if (!kind) {
        pin_write(value, PIN_TOGGLE);
        return;
    }
    if (value >= TASKS || !(alive & BIT_OF(value))) {
        return;
    }
    if (kind == TOGGLE_SUSPEND) {
        suspended |= BIT_OF(value);
        return;
    }
    suspended &= (uint8_t)~BIT_OF(value);
    if (kind == TOGGLE_RESTART) {
        wait_ms[value] = 0;
        depth[value] = 0;
        task_pc[value] = task_start(value);
        if (value == task) {
            pc = task_pc[value];
        }
    }
}

// Ejecuta una orden de la siguiente tarea que no esté en pausa ni suspendida;
// false si ahora no hay ninguna. Una orden desconocida detiene el programa.
static bool run_step(void)
{
    if (!length) {
        return false;
    }
    uint8_t next = task, tries = TASKS;
    do {
        next = (uint8_t)((next + 1U) % TASKS);
        if ((alive & BIT_OF(next)) && !(suspended & BIT_OF(next)) && !wait_ms[next]) {
            break;
        }
    } while (--tries);
    if (!tries) {
        return false;
    }
    task_pc[task] = pc;
    task = next;
    pc = task_pc[next];
    if (pc >= length) {
        return false;
    }
    uint8_t op = (uint8_t)take(5);
    switch (op) {
    case OP_HIGH:
        pin_write((uint8_t)take_operand(), PIN_HIGH);
        break;
    case OP_LOW:
        pin_write((uint8_t)take_operand(), PIN_LOW);
        break;
    case OP_TOGGLE:
        run_toggle();
        break;
    case OP_PAUSE:
        wait_ms[task] = take_operand();
        break;
    case OP_LET: {
        uint16_t value = take_operand();
        var_write((uint8_t)take(7), value);
        break;
    }
    case OP_MATH:
        run_math();
        break;
    // read/write usan la EEPROM; con la marca «RAM» son peek/poke.
    // «word» llega como dos órdenes.
    case OP_READ: {
        uint16_t address = take_operand();
        uint8_t var = (uint8_t)take(7);
        if (take(1)) {
            (void)take(1);
            var_write(var, ram_read(address));
        } else {
            var_write(var, data_read((uint8_t)address));
        }
        break;
    }
    case OP_WRITE: {
        uint16_t address = take_operand();
        uint8_t value = (uint8_t)take_operand();
        if (take(1)) {
            if (!take(1)) {
                ram_write(address, value);
            } else if (address != SWAP_LOCK) {
                length = 0;     // otra escritura especial: sin implementar
            }
        } else {
            data_write((uint8_t)address, value);
        }
        break;
    }
    case OP_RANDOM:
        run_random();
        break;
    case OP_TABLECOPY:
        run_extended();
        break;
    case OP_READADC: {
        uint8_t pin = (uint8_t)take_operand();
        bool wide = take(1) != 0U;
        uint16_t value = adc_read(pin);
        var_write((uint8_t)take(7), wide ? value : value >> 2);
        break;
    }
    case OP_PWMOUT: {
        uint8_t pin = (uint8_t)take_operand();
        uint8_t period = (uint8_t)take_operand();
        uint16_t duty = take_operand();
        (void)take(1);                  // 0: sigue el valor del temporizador
        pwm_start(pin, period, duty, (uint8_t)take_operand());
        break;
    }
    case OP_LOOK:
        run_look();
        break;
    case OP_SEROUT:
        run_serout();
        break;
    case OP_SERIN:
        run_serin();
        break;
    case OP_IF:
        run_if();
        break;
    case OP_NEXT:
        run_next();
        break;
    case OP_GOTO:
        jump(take(14));
        break;
    case OP_GOSUB: {
        uint8_t number = (uint8_t)take(8);
        uint16_t target = take(14);
        if (depth[task] == STACK_DEPTH) {
            length = 0;
            break;
        }
        // El retorno no es la orden siguiente: on…gosub llama desde una tabla.
        // Con tareas, las entradas 1 a 7 de la tabla son sus comienzos y los
        // retornos empiezan en la 8.
        if (program_tasks()) {
            number = (uint8_t)(number + TASKS - 1U);
        }
        stack[task][depth[task]++] = table_entry(number);
        jump(target);
        break;
    }
    case OP_RETURN:
        if (depth[task]) {
            pc = stack[task][--depth[task]];
        } else {
            length = 0;  // return sin gosub
        }
        break;
    case OP_END:            // 01101 + 111; reset 110, disconnect 000, reconnect 001
        if (pc + 3U <= length) {
            uint16_t kind = take(3);
            if (kind == 6U) {
                chip_reset();
                break;
            }
            if (kind < 2U) {
                disconnected = kind == 0U;
                break;
            }
        }
        pwm_stop();
        length = 0;
        break;
    default:
        pwm_stop();
        length = 0;
        break;
    }
    return true;
}
