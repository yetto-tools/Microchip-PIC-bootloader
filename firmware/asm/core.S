; Núcleo del intérprete en ensamblador para PIC16F1829 (prototipo).
; Cubre let, operaciones, if, goto, for...next y end. Formato: PROTOCOLO.md.
;
; Mapa de Flash y RAM: docs/mapa-asm.md

PROCESSOR 16F1829
#include <xc.inc>

CONFIG FOSC = INTOSC, WDTE = OFF, PWRTE = ON, MCLRE = OFF, BOREN = ON, LVP = OFF

STORE   EQU 0x14C0              ; primera palabra del programa: bits + 24
VARS    EQU 0x50                ; b0: dirección lineal 0x2050 (banco 1)

; --- RAM común ---------------------------------------------------------------
PSECT udata_shr
bitsL:    DS 1        ; palabra en curso, alineada a la izquierda
bitsH:    DS 1
cnt:    DS 1        ; bits sin leer + 1
adrL:   DS 1        ; siguiente palabra del programa
adrH:   DS 1
valL:   DS 1        ; resultado de take, var_read y operand
valH:   DS 1
tn:     DS 1        ; contador
vcode:  DS 1        ; código de variable (7 bits)
xL:     DS 1        ; segundo operando
xH:     DS 1
rL:     DS 1        ; resultado
rH:     DS 1
tmp:    DS 1

; --- banco 0 -----------------------------------------------------------------
PSECT udata_bank0
dest:   DS 1
flags:  DS 1        ; if: bit0 resultado, bit1 decidido. next: bit0 sube
ifbits:   DS 1        ; los 5 bits de una comparación
hiL:    DS 1        ; next: límites y destino; mul y div: parte alta
hiH:    DS 1
loL:    DS 1
loH:    DS 1

PSECT resetVec,class=CODE,delta=2
resetVec:
        goto    start

PSECT code,class=CODE,delta=2

start:
        movlw   0x20            ; borra los 512 bytes de RAM del usuario
        movwf   FSR0H
        movlw   VARS
        movwf   FSR0L
        clrf    tn
clear:  clrw
        movwi   FSR0++
        movwi   FSR0++
        decfsz  tn, F
        goto    clear
        movlb   0
        clrf    valL
        clrf    valH
        call    seek

; --- bucle principal ---------------------------------------------------------
next_order:
        movlw   5
        call    take
        movf    valL, W
        brw
        goto    halt            ; 00 high
        goto    halt            ; 01 low
        goto    halt
        goto    halt
        goto    halt            ; 04 toggle
        goto    halt
        goto    halt
        goto    halt            ; 07 readadc
        goto    halt
        goto    halt
        goto    op_let          ; 0A
        goto    halt            ; 0B read
        goto    halt            ; 0C write
        goto    halt            ; 0D end
        goto    halt            ; 0E gosub
        goto    halt            ; 0F pause
        goto    halt            ; 10 random
        goto    halt
        goto    halt
        goto    halt            ; 13 serout
        goto    halt            ; 14 serin
        goto    op_math         ; 15
        goto    halt            ; 16 pwmout
        goto    op_next         ; 17
        goto    op_if           ; 18
        goto    op_goto         ; 19
        goto    halt            ; 1A look
        goto    halt            ; 1B return
        goto    halt
        goto    halt
        goto    halt
        goto    halt            ; 1F extendidas

halt:   goto    halt

; --- lectura de bits ---------------------------------------------------------
; Siguiente bit del programa en C.
get_bit:
        decfsz  cnt, F
        goto    gb_shift
        movlb   3               ; leer la siguiente palabra de Flash
        movf    adrL, W
        movwf   EEADRL
        movf    adrH, W
        movwf   EEADRH
        bcf     EECON1, 6       ; CFGS
        bsf     EECON1, 7       ; EEPGD: Flash
        bsf     EECON1, 0       ; RD
        nop
        nop
        movf    EEDATL, W
        movwf   bitsL
        movf    EEDATH, W
        movwf   bitsH
        movlb   0
        incf    adrL, F
        btfsc   STATUS, 2
        incf    adrH, F
        lslf    bitsL, F          ; 14 bits: el primero arriba
        rlf     bitsH, F
        lslf    bitsL, F
        rlf     bitsH, F
        movlw   14
        movwf   cnt
gb_shift:
        lslf    bitsL, F
        rlf     bitsH, F
        return

; W bits (1..16) -> valH:valL
take1:  movlw   1
        goto    take
take7:  movlw   7
        goto    take
take14: movlw   14
take:   movwf   tn
        clrf    valL
        clrf    valH
tk_bit: call    get_bit
        rlf     valL, F
        rlf     valH, F
        decfsz  tn, F
        goto    tk_bit
        return

; Salto a un destino del compilador (posición en bits + 22).
jump:   movlw   22
        subwf   valL, F
        movlw   0
        subwfb  valH, F
; Coloca la lectura en el bit valH:valL del programa: palabra = bit / 14.
seek:   movlw   low (STORE + 1)
        movwf   adrL
        movlw   high (STORE + 1)
        movwf   adrH
sk_896: movlw   low 896         ; de 64 en 64 palabras
        subwf   valL, W
        movwf   tmp
        movlw   high 896
        subwfb  valH, W
        btfss   STATUS, 0
        goto    sk_14
        movwf   valH
        movf    tmp, W
        movwf   valL
        movlw   64
        addwf   adrL, F
        btfsc   STATUS, 0
        incf    adrH, F
        goto    sk_896
sk_14:  movlw   14
        subwf   valL, F
        movlw   0
        subwfb  valH, F
        btfss   STATUS, 0
        goto    sk_rest
        incf    adrL, F
        btfsc   STATUS, 2
        incf    adrH, F
        goto    sk_14
sk_rest:
        movlw   14 + 1          ; resto + 1 (el byte bajo vale resto - 14)
        addwf   valL, W
        movwf   tn
        movlw   1
        movwf   cnt             ; el primer get_bit carga la palabra
        goto    sk_skip
sk_bit: call    get_bit
sk_skip:
        decfsz  tn, F
        goto    sk_bit
        return

; --- variables ---------------------------------------------------------------
; FSR0 -> byte bajo de la variable byte o word de vcode.
var_fsr:
        movf    vcode, W
        andlw   0x0F
        addlw   VARS - 2
        btfsc   vcode, 6
        addlw   14
        movwf   FSR0L
        movlw   0x20
        movwf   FSR0H
        return

; FSR0 -> byte y tmp = máscara de la variable bit de vcode (bit0..bit31).
bit_fsr:
        movf    vcode, W
        andlw   0x0F
        btfsc   vcode, 6
        addlw   16
        movwf   tn
        lsrf    WREG, F
        lsrf    WREG, F
        lsrf    WREG, F
        addlw   VARS
        movwf   FSR0L
        movlw   0x20
        movwf   FSR0H
        movlw   1
        movwf   tmp
        movlw   7
        andwf   tn, F
        btfsc   STATUS, 2
        return
bf_shl: lslf    tmp, F
        decfsz  tn, F
        goto    bf_shl
        return

; W = código -> valH:valL
var_read:
        movwf   vcode
        clrf    valH
        btfss   vcode, 5
        goto    vr_bit
        call    var_fsr
        moviw   FSR0++
        movwf   valL
        btfss   vcode, 4
        return
        moviw   FSR0++
        movwf   valH
        return
vr_bit: clrf    valL
        call    bit_fsr
        movf    INDF0, W
        andwf   tmp, W
        btfss   STATUS, 2
        incf    valL, F
        return

; valH:valL -> variable de vcode
var_write:
        btfss   vcode, 5
        goto    vw_bit
        call    var_fsr
        movf    valL, W
        movwi   FSR0++
        btfss   vcode, 4
        return
        movf    valH, W
        movwi   FSR0++
        return
vw_bit: call    bit_fsr
        movf    tmp, W
        iorwf   INDF0, F
        btfsc   valL, 0
        return
        xorwf   INDF0, F
        return

; 1 + constante, o 0 + variable -> valH:valL
operand:
        call    take1
        btfsc   valL, 0
        goto    od_const
        call    take7
        movf    valL, W
        goto    var_read
od_const:
        movlw   2
        call    take
        movf    valL, W
        brw
        goto    od_1
        goto    od_4
        goto    od_8
        movlw   16
        goto    take
od_1:   goto    take1
od_4:   movlw   4
        goto    take
od_8:   movlw   8
        goto    take

; operando en xH:xL
operand_x:
        call    operand
        movf    valL, W
        movwf   xL
        movf    valH, W
        movwf   xH
        return

; --- órdenes -----------------------------------------------------------------
op_let:
        call    operand_x
        call    take7
        movf    valL, W
        movwf   vcode
        movf    xL, W
        movwf   valL
        movf    xH, W
        movwf   valH
        call    var_write
        goto    next_order

op_goto:
        call    take14
        call    jump
        goto    next_order

; let con operaciones, de izquierda a derecha y en 16 bits.
op_math:
        call    operand_x
        call    take7
        movf    valL, W
        movwf   dest
        call    var_read
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
mt_op:  movlw   4
        call    take
        movf    valL, W
        call    apply
        call    take1
        btfss   valL, 0
        goto    mt_end
        call    operand_x
        goto    mt_op
mt_end: movf    dest, W
        movwf   vcode
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        call    var_write
        goto    next_order

; r = r <op W> x
apply:  brw
        goto    ap_neg          ; 0  = -x
        goto    ap_set          ; 1  =
        goto    ap_sub          ; 2  -
        goto    ap_add          ; 3  +
        goto    ap_mul          ; 4  *
        goto    ap_mulhi        ; 5  **
        goto    ap_mod          ; 6  //
        goto    ap_div          ; 7  /
        goto    ap_andnot       ; 8
        goto    ap_and          ; 9
        goto    ap_ornot        ; A
        goto    ap_or           ; B
        goto    ap_xnor         ; C
        goto    ap_xor          ; D
        goto    ap_min          ; E
        goto    ap_max          ; F

ap_neg: clrf    rL
        clrf    rH
ap_sub: movf    xL, W
        subwf   rL, F
        movf    xH, W
        subwfb  rH, F
        return
ap_add: movf    xL, W
        addwf   rL, F
        movf    xH, W
        addwfc  rH, F
        return
ap_andnot:
        comf    xL, F
        comf    xH, F
ap_and: movf    xL, W
        andwf   rL, F
        movf    xH, W
        andwf   rH, F
        return
ap_ornot:
        comf    xL, F
        comf    xH, F
ap_or:  movf    xL, W
        iorwf   rL, F
        movf    xH, W
        iorwf   rH, F
        return
ap_xnor:
        comf    xL, F
        comf    xH, F
ap_xor: movf    xL, W
        xorwf   rL, F
        movf    xH, W
        xorwf   rH, F
        return
; r - x: C = 1 si r >= x
cmp_rx: movf    xL, W
        subwf   rL, W
        movf    xH, W
        subwfb  rH, W
        return
ap_min: call    cmp_rx
        btfsc   STATUS, 0
        return
ap_set: movf    xL, W
        movwf   rL
        movf    xH, W
        movwf   rH
        return
ap_max: movf    xL, W           ; x - r: C = 0 si x < r
        subwf   rL, W
        movf    xH, W
        subwfb  rH, W
        btfsc   STATUS, 0
        goto    ap_set
        return

; hi:r = r * x
mul:    clrf    hiL
        clrf    hiH
        movlw   16
        movwf   tn
        rrf     rH, F
        rrf     rL, F
mu_bit: btfss   STATUS, 0
        goto    mu_shift
        movf    xL, W
        addwf   hiL, F
        movf    xH, W
        addwfc  hiH, F
        goto    mu_in
mu_shift:
        bcf     STATUS, 0
mu_in:  rrf     hiH, F
        rrf     hiL, F
        rrf     rH, F
        rrf     rL, F
        decfsz  tn, F
        goto    mu_bit
        return
ap_mul: goto    mul
ap_mulhi:
        call    mul
        movf    hiL, W
        movwf   rL
        movf    hiH, W
        movwf   rH
        return

; r = r / x, hi = resto. Con x = 0 no cambia nada.
div:    movf    xL, W
        iorwf   xH, W
        btfsc   STATUS, 2
        return
        clrf    hiL
        clrf    hiH
        movlw   16
        movwf   tn
dv_bit: lslf    rL, F
        rlf     rH, F
        rlf     hiL, F
        rlf     hiH, F
        btfsc   STATUS, 0       ; el resto no cabe en 16: seguro que resta
        goto    dv_big
        movf    xL, W
        subwf   hiL, W
        movf    xH, W
        subwfb  hiH, W
        btfss   STATUS, 0
        goto    dv_next
dv_big: movf    xL, W
        subwf   hiL, F
        movf    xH, W
        subwfb  hiH, F
        bsf     rL, 0
dv_next:
        decfsz  tn, F
        goto    dv_bit
        bsf     STATUS, 0       ; hubo división
        return
ap_div: goto    div
ap_mod: movf    xL, W
        iorwf   xH, W
        btfsc   STATUS, 2
        return
        call    div
        movf    hiL, W
        movwf   rL
        movf    hiH, W
        movwf   rH
        return

; Comparaciones con and/or agrupadas por la derecha. Los 3 bits de comparación
; son justo «menor», «mayor», «igual».
op_if:  clrf    flags
if_term:
        call    operand_x
        call    take7
        movf    valL, W
        call    var_read
        movlw   5
        movwf   tn
        ; take no puede usarse aquí: valL:valH guardan la variable
        clrf    ifbits
if_cond:
        call    get_bit
        rlf     ifbits, F
        decfsz  tn, F
        goto    if_cond
        movf    xL, W
        subwf   valL, F
        movf    xH, W
        subwfb  valH, F
        movlw   1               ; menor
        btfss   STATUS, 0
        goto    if_rel
        movf    valL, W
        iorwf   valH, W
        movlw   4               ; igual
        btfss   STATUS, 2
        movlw   2               ; mayor
if_rel: andwf   ifbits, W         ; Z = 0 si se cumple
        btfsc   flags, 1
        goto    if_join
        bcf     flags, 0
        btfsc   STATUS, 2
        goto    if_false
        bsf     flags, 0
        btfsc   ifbits, 3         ; cierto ante or (11): decidido
        bsf     flags, 1
        goto    if_join
if_false:
        btfss   ifbits, 3         ; falso ante and (10): decidido
        bsf     flags, 1
if_join:
        btfsc   ifbits, 4         ; 1x: hay más términos
        goto    if_term
        call    take14
        btfsc   flags, 0
        call    jump
        goto    next_order

op_next:
        call    operand_x       ; paso
        call    take7
        movf    valL, W
        movwf   dest
        call    take1
        movf    valL, W
        movwf   flags
        call    operand         ; el mayor de inicio y fin
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        call    operand         ; el menor
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        movf    dest, W
        call    var_read
        movf    xL, W
        btfss   flags, 0
        goto    nx_down
        addwf   valL, F
        movf    xH, W
        addwfc  valH, F
        movlw   0
        btfsc   STATUS, 0
        movlw   1               ; desbordó 16 bits
        movwf   tmp
        btfsc   vcode, 4
        goto    nx_write
        movf    valH, W         ; byte: pasar de 255 también es desbordar
        btfss   STATUS, 2
        bsf     tmp, 0
        goto    nx_write
nx_down:
        subwf   valL, F
        movf    xH, W
        subwfb  valH, F
        clrf    tmp
        btfss   STATUS, 0
        bsf     tmp, 0
nx_write:
        movf    tmp, W          ; var_write usa tmp en las variables bit
        movwf   flags
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
        call    var_write
        call    take14
        btfsc   flags, 0
        goto    next_order
        movf    loL, W          ; r >= menor
        subwf   rL, W
        movf    loH, W
        subwfb  rH, W
        btfss   STATUS, 0
        goto    next_order
        movf    rL, W           ; mayor >= r
        subwf   hiL, W
        movf    rH, W
        subwfb  hiH, W
        btfsc   STATUS, 0
        call    jump
        goto    next_order

#include "programa.inc"

        END     resetVec
