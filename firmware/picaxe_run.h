// Intérprete del formato observado (ver PROTOCOLO.md). Sin dependencias del
// PIC: firmware/loader20m2.c aporta program_word() y pin_write().
#define OP_HIGH     0x01U   // 000001
#define OP_LOW      0x03U   // 000011
#define OP_TOGGLE   0x09U   // 001001
#define OP_END      0x1BU   // 011011
#define OP_PAUSE    0x1FU   // 011111
#define OP_GOTO5    0x19U   // 11001 (5 bits)
#define GOTO_BASE   22U
#define PIN_LOW     0U
#define PIN_HIGH    1U
#define PIN_TOGGLE  2U

static uint16_t program_word(uint16_t index);       // palabras de 14 bits
static void pin_write(uint8_t pin, uint8_t action); // 0..7 = B, 8..15 = C

static uint16_t pc;          // posición en bits
static uint16_t length;      // bits del programa; 0 = nada que ejecutar

static void run_reset(void)
{
    uint16_t total = program_word(0);  // bits + 24
    length = (total > 24U && total <= 24U + (STORE_WORDS - 1U) * 14U) ? total - 24U : 0U;
    pc = 0;
}

static uint16_t take(uint8_t count)
{
    uint16_t value = 0;
    while (count--) {
        uint16_t word = program_word(1U + pc / 14U);
        value = (uint16_t)(value << 1) | ((word >> (13U - pc % 14U)) & 1U);
        ++pc;
    }
    return value;
}

static uint16_t take_number(void)
{
    switch (take(2)) {
    case 0: return take(1);
    case 1: return take(4);
    case 2: return take(8);
    default: return take(16);
    }
}

// Ejecuta una orden y devuelve los milisegundos que hay que esperar.
// Una orden desconocida detiene el programa.
static uint16_t run_step(void)
{
    if (pc >= length) {
        return 0;
    }
    uint8_t op = (uint8_t)take(5);
    if (op == OP_GOTO5) {
        uint16_t target = take(14) - GOTO_BASE;
        pc = target < length ? target : length;
        return 0;
    }
    op = (uint8_t)(op << 1) | (uint8_t)take(1);
    switch (op) {
    case OP_HIGH:
        pin_write((uint8_t)take_number(), PIN_HIGH);
        break;
    case OP_LOW:
        pin_write((uint8_t)take_number(), PIN_LOW);
        break;
    case OP_TOGGLE:
        pin_write((uint8_t)take_number(), PIN_TOGGLE);
        (void)take(3);
        break;
    case OP_PAUSE:
        return take_number();
    default:
        length = 0;
        break;
    }
    return 0;
}
