; Núcleo del intérprete en ensamblador para PIC16F1829 (prototipo).
; Cubre let, operaciones, if, goto, for...next y end. Formato: PROTOCOLO.md.
;
; Mapa de Flash y RAM: docs/mapa-asm.md

PROCESSOR 16F1829
#include <xc.inc>

#undef  SWDTEN
; (xc.inc los define como bits y en CONFIG son valores)
#undef  SBODEN
CONFIG FOSC = INTOSC, WDTE = SWDTEN, PWRTE = ON, MCLRE = OFF, CP = OFF, CPD = OFF
        CONFIG BOREN = SBODEN, CLKOUTEN = OFF, IESO = OFF, FCMEN = OFF
        CONFIG WRT = OFF, PLLEN = OFF, STVREN = ON, BORV = LO, LVP = OFF

SLOT0   EQU 0x1440              ; dos programas: primera palabra = bits + 24
SLOTSZ  EQU 0x4A0               ; 1184 palabras cada uno
TAB0    EQU 0x1D80              ; una table por slot, empaquetada: dos mitades
TABSZ   EQU 0x140               ; de 256 bytes en filas propias (160 palabras)
VARS    EQU 0x50                ; b0: dirección lineal 0x2050 (banco 1)
STACKS  EQU 0x2250              ; 8 tareas x 8 retornos de 2 bytes
NTASK   EQU 8
TDEPTH  EQU 0x23E8              ; profundidad de la pila de cada tarea

#define SKIPZ   btfsc STATUS, 2
#define IFZ     btfsc STATUS, 2
#define IFNZ    btfss STATUS, 2
#define IFC     btfsc STATUS, 0
#define IFNC    btfss STATUS, 0

; --- RAM común ---------------------------------------------------------------
PSECT udata_shr
bitsL:  DS 1        ; palabra en curso, alineada a la izquierda
bitsH:  DS 1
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
pcL:    DS 1        ; posición en bits
pcH:    DS 1

; --- banco 0: estado del intérprete ------------------------------------------
PSECT udata_bank0
dest:   DS 1
flags:  DS 1
ifbits: DS 1
hiL:    DS 1
hiH:    DS 1
loL:    DS 1
loH:    DS 1
lenL:   DS 1        ; bits del programa; 0 = nada que ejecutar
lenH:   DS 1
task:   DS 1
alive:  DS 1        ; un bit por tarea
susp:   DS 1
tick:   DS 1
tpc:    DS NTASK*2
twait:  DS NTASK*2
swapL:  DS 1        ; variable temporal de swap
swapH:  DS 1
secL:   DS 1        ; time
secH:   DS 1
msL:    DS 1
msH:    DS 1
bpL:    DS 1        ; bptr
bpH:    DS 1
timeoff: DS 1
discon: DS 1
speed:  DS 1
opin:   DS 1        ; serout: pata (0xFF = sertxd) y modo
omode:  DS 1
slot:   DS 1        ; programa en curso: 0 o 1

PSECT resetVec,class=CODE,delta=2
resetVec:
        goto    start

PSECT intVec,class=CODE,delta=2
#ifdef SIM
        movlp   8
#else
        movlp   16              ; la interrupción (servo) está en la página 2
#endif
        goto    (hw_isr) & 0x7FF

PSECT code,class=CODE,delta=2

start:
        movlb   0
        movlw   0x20            ; borra el estado (banco 0)
        movwf   FSR0L
        clrf    FSR0H
        movlw   0x50
        movwf   tn
st_clr: clrw
        movwi   FSR0++
        decfsz  tn, F
        goto    st_clr
        goto    platform        ; init y bucle principal de cada plataforma

run_reset:
        clrf    discon
        clrf    secL
        clrf    secH
        clrf    msL
        clrf    msH
        clrf    timeoff
        clrf    speed
        clrf    bpL
        clrf    bpH
        movlw   0x20            ; borra los 512 bytes del usuario
        movwf   FSR0H
        movlw   VARS
        movwf   FSR0L
        clrf    tn
rr_clr: clrw
        movwi   FSR0++
        movwi   FSR0++
        decfsz  tn, F
        goto    rr_clr
; Sin tocar variables ni patas: pilas, tareas y posición del slot («run»)
start_slot:
        clrf    susp
        clrf    tick
        clrf    valL            ; longitud = primera palabra - 24
        clrf    valH
        call    flash_word
        movlw   24
        subwf   valL, F
        movlw   0
        subwfb  valH, F
        IFC
        goto    rr_len
        clrf    valL
        clrf    valH
rr_len: movf    valL, W
        movwf   lenL
        movf    valH, W
        movwf   lenH
        call    program_tasks
        movwf   alive
        movf    alive, F
        IFZ
        bsf     alive, 0
        clrf    task
rr_task:
        call    load_task_start ; valH:valL = comienzo de «task», o 0
        call    tpc_fsr
        movf    valL, W
        movwi   FSR1++
        movf    valH, W
        movwi   FSR1++
        call    wait_fsr
        clrw
        movwi   FSR1++
        movwi   FSR1++
        call    depth_fsr
        clrf    INDF1
        incf    task, F
        btfss   task, 3
        goto    rr_task
        movlw   NTASK - 1       ; el primer turno es el de la tarea 0
        movwf   task
        call    tpc_fsr
        moviw   FSR1++
        movwf   valL
        moviw   FSR1++
        movwf   valH
        goto    seek

load_task_start:
        movf    task, W
        call    bit_w
        andwf   alive, W
        IFZ
        goto    ts_zero
        movf    task, W
; W = tarea -> valH:valL = su comienzo
task_start:
        andlw   0x07
        IFNZ
        goto    table_entry
ts_zero:
        clrf    valL
        clrf    valH
        return

; FSR1 -> campo de la tarea «task»
tpc_fsr:
        lslf    task, W
        addlw   low tpc
        goto    f1_bank0
wait_fsr:
        lslf    task, W
        addlw   low twait
        goto    f1_bank0
depth_fsr:
        movf    task, W
        addlw   low TDEPTH
        movwf   FSR1L
        movlw   high TDEPTH
        movwf   FSR1H
        return
f1_bank0:
        movwf   FSR1L
        clrf    FSR1H
        return

; W = 0..7 -> W = 1 << W
bit_w:  andlw   0x07
        brw
        retlw   1
        retlw   2
        retlw   4
        retlw   8
        retlw   16
        retlw   32
        retlw   64
        retlw   128

; Cada milisegundo. Con varias tareas las pausas corren a saltos de 20 ms y
; setfreq las acorta a la mitad cada vez que dobla el reloj.
run_ms:
        movlw   1
        movwf   tmp
        movlw   1
        xorwf   alive, W
        IFZ
        goto    ms_speed
        incf    tick, F
        movlw   20
        subwf   tick, W
        IFNC
        return                  ; aún no toca: las pausas no avanzan...
        clrf    tick
        movlw   20
        movwf   tmp
ms_speed:
        movf    speed, W
        IFZ
        goto    ms_waits
        movwf   tn
ms_shl: lslf    tmp, F
        decfsz  tn, F
        goto    ms_shl
ms_waits:
        movlw   low twait
        movwf   FSR1L
        clrf    FSR1H
        movlw   NTASK
        movwf   tn
ms_w:   movf    tmp, W
        subwf   INDF1, F
        incf    FSR1L, F
        movlw   0
        subwfb  INDF1, F
        IFC
        goto    ms_wn
        clrf    INDF1
        decf    FSR1L, F
        clrf    INDF1
        incf    FSR1L, F
ms_wn:  incf    FSR1L, F
        decfsz  tn, F
        goto    ms_w
; segundos: 1000, 2000, 1000 o 500 ms según setfreq
        incf    msL, F
        IFZ
        incf    msH, F
        movf    speed, W        ; >=: al cambiar setfreq el contador puede
        call    second_lo       ; quedar ya por encima del límite nuevo
        subwf   msL, W
        movf    speed, W
        call    second_hi
        subwfb  msH, W
        IFNC
        return
        clrf    msL
        clrf    msH
        movf    timeoff, F
        IFNZ
        return
        incf    secL, F
        IFZ
        incf    secH, F
        return
second_lo:
        brw
        retlw   low 1000
        retlw   low 2000
        retlw   low 1000
        retlw   low 500
second_hi:
        brw
        retlw   high 1000
        retlw   high 2000
        retlw   high 1000
        retlw   high 500

; Ejecuta una orden de la siguiente tarea lista. C = 0 si no hay ninguna.
run_step:
        movf    lenL, W
        iorwf   lenH, W
        IFZ
        goto    not_run
        movf    task, W
        movwf   dest            ; candidata
        movlw   NTASK
        movwf   flags
rs_try: incf    dest, F
        movlw   0x07
        andwf   dest, F
        movf    dest, W
        call    bit_w
        movwf   tmp
        andwf   alive, W
        IFZ
        goto    rs_no
        movf    tmp, W
        andwf   susp, W
        IFNZ
        goto    rs_no
        lslf    dest, W
        addlw   low twait
        call    f1_bank0
        moviw   FSR1++
        iorwf   INDF1, W
        IFZ
        goto    rs_go
rs_no:  decfsz  flags, F
        goto    rs_try
not_run:
        bcf     STATUS, 0
        return
rs_go:  movf    dest, W
        xorwf   task, W
        IFZ
        goto    rs_run          ; la misma tarea: la lectura sigue donde está
        call    tpc_fsr
        movf    pcL, W
        movwi   FSR1++
        movf    pcH, W
        movwi   FSR1++
        movf    dest, W
        movwf   task
        call    tpc_fsr
        moviw   FSR1++
        movwf   valL
        moviw   FSR1++
        movwf   valH
        call    seek
rs_run: call    pc_lt_len
        IFC
        goto    not_run
        movlw   5
        call    take
        movf    valL, W
        brw
        goto    op_high         ; 00
        goto    op_low          ; 01
        goto    op_bad
        goto    op_tune         ; 03
        goto    op_toggle       ; 04
        goto    op_bad
        goto    op_bad
        goto    op_readadc      ; 07
        goto    op_pulsout      ; 08
        goto    op_pulsin       ; 09
        goto    op_let          ; 0A
        goto    op_read         ; 0B
        goto    op_write        ; 0C
        goto    op_end          ; 0D
        goto    op_gosub        ; 0E
        goto    op_pause        ; 0F
        goto    op_random       ; 10
        goto    op_bad
        goto    op_sound        ; 12
        goto    op_serout       ; 13
        goto    op_serin        ; 14
        goto    op_math         ; 15
        goto    op_pwmout       ; 16
        goto    op_next         ; 17
        goto    op_if           ; 18
        goto    op_goto         ; 19
        goto    op_look         ; 1A
        goto    op_return       ; 1B
        goto    op_setint       ; 1C
        goto    op_nap          ; 1D: sleep y nap
        goto    op_bad
        goto    op_extended     ; 1F

; Orden desconocida o imposible: el programa se detiene.
op_bad: call    pwm_stop
op_halt:
        clrf    lenL
        clrf    lenH
done:   bsf     STATUS, 0
        return

; C = 0 si pc < longitud
pc_lt_len:
        movf    lenL, W
        subwf   pcL, W
        movf    lenH, W
        subwfb  pcH, W
        return

; --- lectura de bits ---------------------------------------------------------
; Siguiente bit del programa en C.
get_bit:
        incf    pcL, F
        IFZ
        incf    pcH, F
        decfsz  cnt, F
        goto    gb_shift
        movlb   3               ; leer la siguiente palabra de Flash
        btfsc   EECON1, 1       ; la EEPROM puede estar escribiendo
        goto    $-1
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
        goto    take
take8:  movlw   8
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
jump:   call    sub22
        movf    lenL, W         ; destino >= longitud: al final
        subwf   valL, W
        movf    lenH, W
        subwfb  valH, W
        IFNC
        goto    seek
        movf    lenL, W
        movwf   valL
        movf    lenH, W
        movwf   valH
; Coloca la lectura en el bit valH:valL del programa: palabra = bit / 14.
seek:   movf    valL, W
        movwf   pcL
        movf    valH, W
        movwf   pcH
        movlw   low (SLOT0 + 1)
        movwf   adrL
        movlw   high (SLOT0 + 1)
        movwf   adrH
        btfss   slot, 0
        goto    seek_at
        movlw   low SLOTSZ
        addwf   adrL, F
        movlw   high SLOTSZ
        addwfc  adrH, F
; bit valH:valL a partir de la palabra adrH:adrL
seek_at:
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
        movlw   14              ; resto (el byte bajo vale resto - 14)
        addwf   valL, W
        movwf   tn
        subwf   pcL, F          ; get_bit volverá a sumarlo
        movlw   0
        subwfb  pcH, F
        incf    tn, F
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
        goto    vr_low
        btfss   vcode, 4
        goto    vr_byte
        movlw   0x71            ; las especiales son códigos de word
        xorwf   vcode, W
        IFZ
        goto    vr_swap
        movlw   0x3F
        xorwf   vcode, W
        IFZ
        goto    vr_time
        movlw   0x31
        xorwf   vcode, W
        IFZ
        goto    vr_task
        movlw   0x77
        xorwf   vcode, W
        IFZ
        goto    vr_bptr
        call    is_at
        IFZ
        goto    vr_at
        call    var_fsr
        moviw   FSR0++
        movwf   valL
        moviw   FSR0++
        movwf   valH
        return
vr_byte:
        movf    vcode, W        ; índice 0 y 1: pinsB, pinsC, dirsB y dirsC
        andlw   0x0E
        IFZ
        goto    vr_port
        call    var_fsr
        movf    INDF0, W
        movwf   valL
        return
vr_port:
        call    port_read
        movwf   valL
        return
vr_low: clrf    valL
        btfss   vcode, 4
        goto    vr_pin
        call    bit_fsr
        movf    INDF0, W
        andwf   tmp, W
        IFNZ
        incf    valL, F
        return
vr_pin: movf    vcode, W
        andlw   0x0F
        call    pin_read
        movwf   valL
        return
vr_swap:
        movf    swapH, W
        movwf   valH
        movf    swapL, W
        movwf   valL
        return
vr_time:
        movf    secH, W
        movwf   valH
        movf    secL, W
        movwf   valL
        return
vr_task:
        movf    task, W
        movwf   valL
        return
vr_bptr:                        ; de 511 pasa a 0
        movf    bpH, W
        andlw   0x01
        movwf   valH
        movf    bpL, W
        movwf   valL
        return
vr_at:  call    bptr_fsr
        movf    INDF0, W
        movwf   valL
; @bptrinc y @bptrdec mueven bptr después de usarlo
bptr_step:
        btfss   vcode, 1        ; 0x79 = 0111 1001: ni inc ni dec
        goto    bs_dec
        incf    bpL, F          ; 0x7B
        IFZ
        incf    bpH, F
        return
bs_dec: btfss   vcode, 2        ; 0x7D
        return
        movlw   1
        subwf   bpL, F
        movlw   0
        subwfb  bpH, F
        return

; Z = 1 si vcode es @bptr, @bptrinc o @bptrdec
is_at:  movlw   0x79
        xorwf   vcode, W
        IFZ
        return
        movlw   0x7B
        xorwf   vcode, W
        IFZ
        return
        movlw   0x7D
        xorwf   vcode, W
        return

bptr_fsr:
        movf    bpL, W
        movwf   FSR0L
        movf    bpH, W
        goto    ram_fsr2
; FSR0 -> peek/poke en la dirección xH:xL (módulo 512)
ram_fsr:
        movf    xL, W
        movwf   FSR0L
        movf    xH, W
ram_fsr2:
        andlw   0x01
        addlw   0x20
        movwf   FSR0H
        movlw   VARS
        addwf   FSR0L, F
        IFC
        incf    FSR0H, F
        return

; valH:valL -> variable de vcode
var_write:
        btfss   vcode, 5
        goto    vw_low
        btfss   vcode, 4
        goto    vw_byte
        movlw   0x7F            ; adcsetup
        xorwf   vcode, W
        IFZ
        goto    adcsetup
        movlw   0x71
        xorwf   vcode, W
        IFZ
        goto    vw_swap
        movlw   0x3F
        xorwf   vcode, W
        IFZ
        goto    vw_time
        movlw   0x77
        xorwf   vcode, W
        IFZ
        goto    vw_bptr
        call    is_at
        IFZ
        goto    vw_at
        call    var_fsr
        movf    valL, W
        movwi   FSR0++
        movf    valH, W
        movwi   FSR0++
        return
vw_byte:
        movf    vcode, W
        andlw   0x0E
        IFZ
        goto    port_write
        call    var_fsr
        movf    valL, W
        movwf   INDF0
        return
vw_low: btfss   vcode, 4
        return                  ; una pata no se escribe así
        call    bit_fsr
        movf    tmp, W
        iorwf   INDF0, F
        btfsc   valL, 0
        return
        xorwf   INDF0, F
        return
vw_swap:
        movf    valL, W
        movwf   swapL
        movf    valH, W
        movwf   swapH
        return
vw_time:
        movf    valL, W
        movwf   secL
        movf    valH, W
        movwf   secH
        return
vw_bptr:
        movf    valL, W
        movwf   bpL
        movf    valH, W
        movwf   bpH
        return
vw_at:  call    bptr_fsr
        movf    valL, W
        movwf   INDF0
        goto    bptr_step

; W = variable -> escribe en ella valH:valL
store_w:
        movwf   vcode
        goto    var_write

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
        goto    done

op_goto:
        call    take14
        call    jump
        goto    done

; let con operaciones, de izquierda a derecha y en 16 bits.
op_math:
        call    operand_x
        call    take7
        movf    valL, W
        movwf   dest
        movwf   vcode           ; leer el destino no debe mover bptr
        call    is_at
        movf    dest, W
        IFZ
        movlw   0x79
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
        goto    done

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
        goto    done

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
        goto    done
        movf    loL, W          ; r >= menor
        subwf   rL, W
        movf    loH, W
        subwfb  rH, W
        btfss   STATUS, 0
        goto    done
        movf    rL, W           ; mayor >= r
        subwf   hiL, W
        movf    rH, W
        subwfb  hiH, W
        btfsc   STATUS, 0
        call    jump
        goto    done

#include "ordenes.inc"
#ifdef SIM
#include "sim.inc"
#else
#include "hw.inc"
#endif

        END     resetVec
