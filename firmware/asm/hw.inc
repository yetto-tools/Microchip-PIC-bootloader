; Hardware del PIC16F1829: patas, ADC, PWM, serie por programa, relojes, bucle
; principal y descarga desde PICAXE Editor (ver PROTOCOLO.md).
;
; El intérprete está en la página 0 y esto en la 1: desde la 0 se entra por los
; saltos cortos de abajo, y desde aquí se vuelve con FAR0.

TASKS_AT EQU 0x1420             ; fila: mapa de tareas del slot 0 y del 1
MS      EQU 4000                ; ticks de Timer1 en 1 ms
ROW     EQU 0x2050              ; la descarga usa el principio de la RAM del
FIRST   EQU 0x2090              ; usuario: el programa está parado

PSECT udata_bank0
msT:    DS 2        ; cuándo cumple el próximo milisegundo
t0:     DS 2        ; próximo flanco
bt:     DS 2        ; ticks por bit
sByte:  DS 1
sCnt:   DS 1
sMask:  DS 1
sIdle:  DS 1
elL:    DS 1        ; milisegundos esperados en serin
elH:    DS 1
highMs: DS 1        ; milisegundos seguidos con la línea de descarga en alto
boot:   DS 1
dirC6:  DS 1        ; C.6 es solo entrada, pero dirsC recuerda su bit 6

#define RXBIT   PORTA, 5        // pin 2, invertido: reposo en 0

#include "tramp.inc"

program_tasks:                  ; W = un bit por tarea; 0 = sin tareas
        movlw   low TASKS_AT
        addwf   slot, W
        movwf   valL
        movlw   high TASKS_AT
        movwf   valH
        call    flash_abs
        movf    valL, W
        return

; Sin programas hasta la primera descarga
PSECT tasksrow,class=CODE,delta=2
        DW      0, 0
PSECT store,class=CODE,delta=2
        DW      0
PSECT store1,class=CODE,delta=2
        DW      0

; --- página 1 ----------------------------------------------------------------
PSECT code1,class=CODE,delta=2

; W = B.n (0..7) o C.n (8..15) -> puerto (nibble alto) y bit
pin_info:
        brw
        retlw   0x01
        retlw   0x02
        retlw   0x20
        retlw   0x21
        retlw   0x22
        retlw   0x14
        retlw   0x15
        retlw   0x16
        retlw   0x17
        retlw   0x27
        retlw   0x26
        retlw   0x23
        retlw   0x24
        retlw   0x25
        retlw   0xFF            ; C.6 es solo entrada
        retlw   0x04

mask_of:
        brw
        retlw   1
        retlw   2
        retlw   4
        retlw   8
        retlw   16
        retlw   32
        retlw   64
        retlw   128

; W = pata -> FSR1L = puerto 0..2, sMask = máscara. C = 0 si no existe.
pin_find:
        movwf   tmp
        sublw   15
        IFNC
        return
        movf    tmp, W
        call    pin_info
        movwf   tmp
        xorlw   0xFF
        IFNZ
        goto    pf_ok
        bcf     STATUS, 0
        return
pf_ok:  movf    tmp, W
        andlw   0x0F
        call    mask_of
        movwf   sMask
        swapf   tmp, W
        andlw   0x03
        movwf   FSR1L
        bsf     STATUS, 0
        return

; FSR1L = puerto -> PORT, TRIS o LAT de ese puerto
to_port:
        movlw   0x0C
        addwf   FSR1L, F
        clrf    FSR1H
        return
to_tris:
        movlw   0x8C
        addwf   FSR1L, F
        clrf    FSR1H
        return
to_lat: movlw   0x0C
        addwf   FSR1L, F
        movlw   1
        movwf   FSR1H
        return

; W: 0 bajo, 1 alto, 2 invertir. Pata en valL. La deja como salida.
hw_pin_write:
        movwf   sByte
        movf    valL, W
        call    sv_stop         ; high, low y toggle paran el servo
        movf    valL, W
        call    pin_find
        IFNC
        return
        movf    FSR1L, W
        movwf   sCnt
        call    to_lat
        movf    sMask, W
        btfsc   sByte, 1
        goto    pw_toggle
        btfsc   sByte, 0
        goto    pw_set
        comf    sMask, W
        andwf   INDF1, F
        goto    pw_dir
pw_set: iorwf   INDF1, F
        goto    pw_dir
pw_toggle:
        xorwf   INDF1, F
pw_dir: movf    sCnt, W
        movwf   FSR1L
        call    to_tris
        comf    sMask, W
        andwf   INDF1, F
        return

; W = pata -> FSR1 = su PORT, sMask = máscara; C.6 es RA3
pin_in: movwf   tmp
        xorlw   14
        IFNZ
        goto    pi_other
        movlw   8
pi_porta:
        movwf   sMask
        clrf    FSR1L
        goto    to_port
pi_other:
        movlw   0x20            ; 0xFF: la entrada de descarga, RA5 (serrxd)
        btfsc   tmp, 7
        goto    pi_porta
        movf    tmp, W
        andlw   0x0F
        call    pin_find
        goto    to_port

; W = pata -> W = 0 o 1
hw_pin_read:
        call    pin_in
        movf    INDF1, W
        andwf   sMask, W
        IFNZ
        retlw   1
        retlw   0

; input (1), output (2) y reverse (3) de la pata en valL: solo cambia TRIS
hw_pin_dir:
        movwf   sByte
        movf    valL, W
        call    pin_find
        IFNC
        return
        call    to_tris
        movf    sMask, W
        btfss   sByte, 1
        goto    pd_in           ; 01
        btfsc   sByte, 0
        goto    pd_rev          ; 11
        comf    sMask, W
        andwf   INDF1, F
        return
pd_in:  iorwf   INDF1, F
        return
pd_rev: xorwf   INDF1, F
        return

; pinsB, pinsC, dirsB y dirsC: las patas de un puerto PICAXE están repartidas
; por varios puertos del PIC, así que van una a una. vcode: bit0 = C, bit6 = dirs.
; En dirs un 1 es salida.
hw_port_read:
        clrf    sByte
        movlw   8
        movwf   sCnt
pr_bit: decf    sCnt, W         ; pata = 7..0, +8 en el puerto C
        btfsc   vcode, 0
        addlw   8
        lslf    sByte, F
        btfsc   vcode, 6
        goto    pr_dir
        call    pin_in
        movf    INDF1, W
        andwf   sMask, W
        IFNZ
        bsf     sByte, 0
        goto    pr_next
pr_dir: call    pin_find
        IFC
        goto    pr_tris
        btfsc   dirC6, 0
        bsf     sByte, 0
        goto    pr_next
pr_tris:
        call    to_tris
        movf    INDF1, W
        andwf   sMask, W
        IFZ
        bsf     sByte, 0
pr_next:
        decfsz  sCnt, F
        goto    pr_bit
        movf    sByte, W
        return

hw_port_write:
        movf    valL, W
        movwf   sByte
        movlw   8
        movwf   sCnt
pw_bit: decf    sCnt, W
        btfsc   vcode, 0
        addlw   8
        call    pin_find
        IFC
        goto    pw_pin
        btfss   vcode, 6        ; C.6 es solo entrada
        goto    pw_next
        clrf    dirC6
        btfsc   sByte, 7
        incf    dirC6, F
        goto    pw_next
pw_pin: btfsc   vcode, 6
        goto    pw_tris
        call    to_lat
        btfss   sByte, 7
        goto    pw_clear
        goto    pw_one
pw_tris:
        call    to_tris
        btfsc   sByte, 7        ; dirs: 1 = salida = TRIS a 0
        goto    pw_clear
pw_one: movf    sMask, W
        iorwf   INDF1, F
        goto    pw_next
pw_clear:
        comf    sMask, W
        andwf   INDF1, F
pw_next:
        lslf    sByte, F
        decfsz  sCnt, F
        goto    pw_bit
        return

#include "pulsos.inc"
#include "servo.inc"
#include "setint.inc"
#include "hserial.inc"
#include "sueno.inc"
#include "analog.inc"
#include "tune.inc"

; --- EEPROM y Flash ----------------------------------------------------------
ee_wait:
        movlb   3
        btfsc   EECON1, 1       ; WR
        goto    $-1
        return

unlock: bcf     INTCON, 7       ; la secuencia no admite interrupciones
        movlw   0x55
        movwf   EECON2
        movlw   0xAA
        movwf   EECON2
        bsf     EECON1, 1
        nop
        nop
        btfsc   INTCON, 5
        bsf     INTCON, 7
        return

; W = dirección -> W
hw_data_read:
        movwf   tmp
        call    ee_wait
        bcf     EECON1, 6       ; CFGS
        bcf     EECON1, 7       ; EEPGD: datos
        movf    tmp, W
        movwf   EEADRL
        bsf     EECON1, 0
        movf    EEDATL, W
        movlb   0
        return

; W = dirección, valL = valor. No espera a que termine: durante la descarga
; hay que seguir recibiendo.
hw_data_write:
        call    hw_data_read
        xorwf   valL, W
        IFZ
        return                  ; no gastar la celda
        movlb   3
        movf    valL, W
        movwf   EEDATL
        bsf     EECON1, 2       ; WREN
        call    unlock
        bcf     EECON1, 2
        movlb   0
        return

; Borra la fila de valH:valL y, si C = 1, escribe las 32 palabras de FSR0.
flash_row:
        rlf     tn, F           ; guarda C en tn.0
        call    ee_wait
        bcf     EECON1, 6
        bsf     EECON1, 7
        bsf     EECON1, 2
        movf    valL, W
        movwf   EEADRL
        movf    valH, W
        movwf   EEADRH
        bsf     EECON1, 4       ; FREE
        call    unlock
        btfss   tn, 0
        goto    fr_end
        bsf     EECON1, 5       ; LWLO
        movlw   32
        movwf   tn
fr_word:
        moviw   FSR0++
        movwf   EEDATL
        moviw   FSR0++
        movwf   EEDATH
        movlw   1
        xorwf   tn, W
        IFZ
        bcf     EECON1, 5       ; la última escribe la fila entera
        call    unlock
        incf    EEADRL, F
        decfsz  tn, F
        goto    fr_word
fr_end: bcf     EECON1, 2
        movlb   0
        return

; --- ADC ---------------------------------------------------------------------
adc_channel:
        brw
        retlw   1
        retlw   2
        retlw   4
        retlw   5
        retlw   6
        retlw   10
        retlw   11
        retlw   0xFF
        retlw   0xFF
        retlw   9
        retlw   8
        retlw   7
        retlw   0xFF
        retlw   0xFF
        retlw   0xFF
        retlw   3

; FSR1L = puerto -> ANSEL
to_ansel:
        movlw   0x8C
        addwf   FSR1L, F
        movlw   1
        movwf   FSR1H
        return

; pata en valL -> valH:valL (0..1023)
hw_adc_read:
        movf    valL, W
        movwf   sByte
        clrf    valL
        clrf    valH
        movlw   0xF0
        andwf   sByte, W
        IFZ
        goto    ar_pin
        movlp   16
        call    (an_intern) & 0x7FF
        movlp   8
        return
ar_pin: movf    sByte, W
        call    adc_channel
        movwf   sIdle
        xorlw   0xFF
        IFZ
        return
        movf    sByte, W
        call    pin_find
        movf    FSR1L, W
        movwf   sCnt
        call    to_tris
        movf    sMask, W
        iorwf   INDF1, F
        movf    sCnt, W
        movwf   FSR1L
        call    to_ansel
        movf    sMask, W
        iorwf   INDF1, F
        lslf    sIdle, F
        lslf    sIdle, W
        iorlw   1
        movlb   1
        movwf   ADCON0          ; canal y encendido
        movlw   0xA0            ; justificado a la derecha, Fosc/32, VDD
        movwf   ADCON1
        movlw   27              ; 20 us para el condensador de muestreo
        movwf   tn
        decfsz  tn, F
        goto    $-1
        bsf     ADCON0, 1       ; GO
        btfsc   ADCON0, 1
        goto    $-1
        movf    ADRESL, W
        movwf   valL
        movf    ADRESH, W
        movwf   valH
        clrf    ADCON0
        movlb   0
        return                  ; la pata queda analógica, como en el 20M2

; --- PWM ---------------------------------------------------------------------
; B.1 = CCP3 con Timer2, C.2 = CCP4 con Timer4, C.3 = CCP2 y C.5 = CCP1 con
; Timer6. A 16 MHz el prescaler x4 da los tiempos del 20M2 a 4 MHz.
; W = pata -> FSR1 = CCPRxL. C = 0 si la pata no tiene PWM.
ccp_find:
        movwf   tmp
        xorlw   1
        IFNZ
        goto    cf_10
        movlw   0x11            ; CCPR3L = 0x311
        movwf   FSR1L
        movlw   3
        goto    cf_ok
cf_10:  movf    tmp, W
        xorlw   10
        IFNZ
        goto    cf_11
        movlw   0x18            ; CCPR4L = 0x318
        movwf   FSR1L
        movlw   3
        goto    cf_ok
cf_11:  movf    tmp, W
        xorlw   11
        IFNZ
        goto    cf_13
        movlw   0x98            ; CCPR2L = 0x298
        movwf   FSR1L
        movlw   2
        goto    cf_ok
cf_13:  movf    tmp, W
        xorlw   13
        IFNZ
        goto    cf_no
        movlw   0x91            ; CCPR1L = 0x291
        movwf   FSR1L
        movlw   2
cf_ok:  movwf   FSR1H
        bsf     STATUS, 0
        return
cf_no:  bcf     STATUS, 0
        return

; pata en dest, ciclo en hiH:hiL
hw_pwm_duty:
        movf    dest, W
        call    ccp_find
        IFNC
        return
        movf    hiH, W
        movwf   tmp
        movf    hiL, W
        movwf   tn
        lsrf    tmp, F
        rrf     tn, F
        lsrf    tmp, F
        rrf     tn, W
        movwf   INDF1           ; CCPRxL = ciclo >> 2
        addfsr  FSR1, 2
        swapf   hiL, W
        andlw   0x30
        iorlw   0x0C
        movwf   INDF1           ; CCPxCON
        return

; pata en dest, periodo en flags, ciclo en hi, T2CON en loL: 4, 5 y 6 son
; prescaler 1, 4 y 16; 0 apaga. pwmdiv64 pediría x256 y este PIC no lo tiene.
hw_pwm_start:
        movf    dest, W
        movwf   valL            ; la pata, para pin_write
        call    ccp_find
        IFNC
        return
        movlw   4
        subwf   loL, W
        IFNC
        goto    pw_off
        movlw   7
        subwf   loL, W
        IFC
        goto    pw_off
        clrf    FSR1H           ; TMR2, PR2, T2CON seguidos en 0x1A
        movlw   0x1A
        movwf   FSR1L
        movlw   1
        xorwf   dest, W
        IFZ
        goto    ps_timer
        movlw   4
        movwf   FSR1H
        movlw   0x15            ; Timer4
        movwf   FSR1L
        movlw   10
        xorwf   dest, W
        IFZ
        goto    ps_timer
        movlw   0x1C            ; Timer6
        movwf   FSR1L
ps_timer:
        clrw
        movwi   FSR1++
        movf    flags, W
        movwi   FSR1++
        incf    loL, W          ; x4, x16, x64
        movwf   INDF1
        call    hw_pwm_duty
        movlw   0
        goto    hw_pin_write    ; la pata como salida; manda el CCP
pw_off: addfsr  FSR1, 2
        clrf    INDF1
        movlw   0
        goto    hw_pin_write

hw_pwm_stop:
        movlb   5
        clrf    CCP1CON
        clrf    CCP2CON
        movlb   6
        clrf    CCP3CON
        clrf    CCP4CON
        movlb   0
        return

; --- relojes -----------------------------------------------------------------
; W = 0: 16 MHz. Otro: 32 MHz (8 MHz y PLL). Timer1 sigue a 4 MHz.
set_clock:
        andlw   0xFF
        IFZ
        goto    sc_slow
        movlb   1
        movlw   0xF0
        movwf   OSCCON
        btfss   OSCSTAT, 6      ; PLLR
        goto    $-1
        movlb   0
        movlw   0x11
        movwf   T1CON
        goto    sv_prescale
sc_slow:
        movlb   1
        movlw   0x78
        movwf   OSCCON
        movlb   0
        movlw   0x01
        movwf   T1CON
        goto    sv_prescale

; setfreq: m8, m16 y m32 usan 32 MHz y solo cambian los tiempos
hw_set_speed:
        movf    speed, W
        goto    set_clock

hw_chip_reset:
        movlb   2               ; bajar las salidas antes de soltarlas
        clrf    LATA
        clrf    LATB
        clrf    LATC
        movlb   0
        movlw   52              ; 10 ms a 16 MHz
        movwf   sCnt
        clrf    sByte
        decfsz  sByte, F
        goto    $-1
        decfsz  sCnt, F
        goto    $-3
        reset

; --- tiempo ------------------------------------------------------------------
; t0 = ahora
t_now:  movf    TMR1H, W
        movwf   t0+1
        movf    TMR1L, W
        movwf   t0
        movf    TMR1H, W
        xorwf   t0+1, W
        IFNZ
        goto    t_now
        return

; t0 += bt
t_bit:  movf    bt, W
        addwf   t0, F
        movf    bt+1, W
        addwfc  t0+1, F
        return

; espera hasta t0 (menos de 8 ms por delante)
t_wait: movf    TMR1H, W
        movwf   tmp
        movf    t0, W
        subwf   TMR1L, W
        movf    t0+1, W
        subwfb  TMR1H, W
        btfsc   WREG, 7
        goto    t_wait
        movf    TMR1H, W
        xorwf   tmp, W
        IFNZ
        goto    t_wait
        return

; C = 1 si ha pasado otro milisegundo
ms_due: movf    TMR1H, W
        movwf   tmp
        movf    msT, W
        subwf   TMR1L, W
        movf    msT+1, W
        subwfb  TMR1H, W
        btfsc   WREG, 7
        goto    md_no
        movf    TMR1H, W
        xorwf   tmp, W
        IFNZ
        goto    ms_due
        movlw   low MS
        addwf   msT, F
        movlw   high MS
        addwfc  msT+1, F
        bsf     STATUS, 0
        return
md_no:  bcf     STATUS, 0
        return

; msT = dentro de 1 ms
ms_restart:
        call    t_now
        movf    t0, W
        addlw   low MS
        movwf   msT
        movf    t0+1, W
        movwf   msT+1
        movlw   high MS
        addwfc  msT+1, F
        return

; bt = bit de 4800 baudios según setfreq
bit_4800:
        movlw   low 833
        movwf   bt
        movlw   high 833
        movwf   bt+1
bit_speed:
        movf    speed, W
        IFZ
        return
        movwf   tmp
bs_shr: lsrf    bt+1, F
        rrf     bt, F
        decfsz  tmp, F
        goto    bs_shr
        return

; bt según el modo de serout y serin: 2400, 1200, 600 o 4800
bit_mode:
        movlw   3
        andwf   omode, W
        movwf   tmp
        call    mode_lo
        movwf   bt
        movf    tmp, W
        call    mode_hi
        movwf   bt+1
        goto    bit_speed
mode_lo:
        brw
        retlw   low 1667
        retlw   low 3333
        retlw   low 6667
        retlw   low 833
mode_hi:
        brw
        retlw   high 1667
        retlw   high 3333
        retlw   high 6667
        retlw   high 833

; --- serie -------------------------------------------------------------------
; W = byte por «Serial Out» (RA0, invertido), a 4800
hw_serial_out:
        movwf   sByte
        call    bit_4800
        movlw   0x0C            ; FSR1 = LATA
        movwf   FSR1L
        movlw   1
        movwf   FSR1H
        call    t_now
        bsf     INDF1, 0        ; inicio
        movlw   8
        movwf   sCnt
so_b:   call    t_bit
        call    t_wait
        btfsc   sByte, 0
        goto    so_0
        bsf     INDF1, 0
        goto    so_n
so_0:   bcf     INDF1, 0
so_n:   lsrf    sByte, F
        decfsz  sCnt, F
        goto    so_b
        call    t_bit
        call    t_wait
        bcf     INDF1, 0        ; parada
        call    t_bit
        goto    t_wait

; W = byte por la pata opin, modo omode: T reposa en alto y N en bajo
hw_serial_put:
        movwf   sByte
        incf    opin, F         ; 0xFE: hserout
        incf    opin, F
        IFZ
        goto    hp_uart
        decf    opin, F
        decf    opin, F
        goto    sp_bits
hp_uart:
        decf    opin, F
        decf    opin, F
        movf    sByte, W
        goto    hs_put
sp_bits:
        call    bit_mode
        movf    opin, W
        call    pin_find
        IFNC
        return
        movf    FSR1L, W
        movwf   sCnt
        call    to_lat
        movlw   0               ; nivel de un 1: máscara en T, 0 en N
        btfss   omode, 2
        movf    sMask, W
        movwf   sIdle
        call    sp_one          ; reposo antes de hacerla salida
        movf    FSR1L, W
        movwf   elL             ; LAT
        movf    sCnt, W
        movwf   FSR1L
        call    to_tris
        comf    sMask, W
        andwf   INDF1, F
        movf    elL, W
        movwf   FSR1L
        movlw   1
        movwf   FSR1H
        call    t_now
        call    t_bit
        call    t_wait
        call    sp_zero         ; inicio
        movlw   8
        movwf   sCnt
sp_bit: call    t_bit
        call    t_wait
        btfsc   sByte, 0
        goto    sp_b1
        call    sp_zero
        goto    sp_nx
sp_b1:  call    sp_one
sp_nx:  lsrf    sByte, F
        decfsz  sCnt, F
        goto    sp_bit
        call    t_bit
        call    t_wait
        call    sp_one          ; parada
        call    t_bit
        goto    t_wait
; poner la pata (FSR1 = LAT) al nivel de un 1 o de un 0
sp_one: movf    sIdle, W
        goto    sp_put
sp_zero:
        movf    sIdle, W
        xorwf   sMask, W
sp_put: movwf   tmp
        comf    sMask, W
        andwf   INDF1, W
        iorwf   tmp, W
        movwf   INDF1
        return

; serin: espera un byte en la pata opin. W: 0 plazo (hi ms), 1 byte en xL,
; 2 el editor quiere descargar. Mientras espera siguen corriendo los relojes.
hw_serial_get:
        call    bit_mode
        movf    opin, W         ; la pata como entrada
        call    pin_find
        IFNC
        goto    sg_in
        call    to_tris
        movf    sMask, W
        iorwf   INDF1, F
sg_in:  clrf    sCnt            ; armado
        clrf    highMs
        clrf    elL
        clrf    elH
        call    ms_restart
sg_pin: movf    opin, W
        call    pin_in
        movlw   0
        btfss   omode, 2
        movf    sMask, W
        movwf   sIdle           ; T reposa en alto
sg_loop:
        movf    INDF1, W
        andwf   sMask, W
        xorwf   sIdle, W
        IFNZ
        goto    sg_edge
        bsf     sCnt, 0
        goto    sg_ms
sg_edge:
        btfsc   sCnt, 0
        goto    sg_start
sg_ms:  call    ms_due
        IFNC
        goto    sg_loop
        FAR0    run_ms
        btfss   RXBIT
        goto    sg_low
        movf    discon, F
        IFNZ
        goto    sg_low
        incf    highMs, F
        movlw   5
        subwf   highMs, W
        IFC
        retlw   2
        goto    sg_time
sg_low: clrf    highMs
sg_time:
        movf    hiL, W
        andwf   hiH, W
        xorlw   0xFF
        IFZ
        goto    sg_pin
        incf    elL, F
        IFZ
        incf    elH, F
        movf    hiL, W
        subwf   elL, W
        movf    hiH, W
        subwfb  elH, W
        IFC
        retlw   0
        goto    sg_pin          ; run_ms usa FSR1
sg_start:
        call    t_now
        call    t_bit
        movf    bt+1, W         ; y medio bit más
        movwf   tmp
        movf    bt, W
        movwf   sByte
        lsrf    tmp, F
        rrf     sByte, W
        addwf   t0, F
        movf    tmp, W
        addwfc  t0+1, F
        movlw   8
        movwf   sCnt
sg_bit: call    t_wait
        call    t_bit
        lsrf    xL, F
        movf    INDF1, W
        andwf   sMask, W
        xorwf   sIdle, W
        IFZ
        bsf     xL, 7
        decfsz  sCnt, F
        goto    sg_bit
        call    t_wait          ; mitad del bit de parada
        retlw   1

; --- descarga ----------------------------------------------------------------
; La descarga reutiliza el estado del intérprete, que run_reset rehace después.
toL     EQU xL                  ; milisegundos de plazo
toH     EQU xH

; C = 1 si RX llega a 1 (W = 1) o a 0 (W = 0) antes del plazo
wait_rx:
        movwf   sIdle
        call    ms_restart
GLOBAL  wr_loop
wr_loop:
        movlw   0
        btfsc   RXBIT
        movlw   1
        xorwf   sIdle, W
        IFZ
        goto    wr_yes
        call    ms_due
        IFNC
        goto    wr_loop
        movlw   1
        subwf   toL, F
        movlw   0
        subwfb  toH, F
        movf    toL, W
        iorwf   toH, W
        IFNZ
        goto    wr_loop
        bcf     STATUS, 0
        return
wr_yes: bsf     STATUS, 0
        return

; byte en sByte; C = 1 si llegó bien. Plazo: 500 ms.
rx500:  movlw   low 500
        movwf   toL
        movlw   high 500
        movwf   toH
receive:
        movlw   1
        call    wait_rx
        IFNC
        return
        call    t_now
        movf    bt+1, W         ; medio bit
        movwf   tmp
        lsrf    tmp, F
        rrf     bt, W
        addwf   t0, F
        movf    tmp, W
        addwfc  t0+1, F
        call    t_wait
        btfss   RXBIT
        goto    rx_bad
        movlw   8
        movwf   sCnt
rx_bit: call    t_bit
        call    t_wait
        lsrf    sByte, F
        btfss   RXBIT
        bsf     sByte, 7
        decfsz  sCnt, F
        goto    rx_bit
        call    t_bit
        call    t_wait
        btfsc   RXBIT
        goto    rx_bad
        bsf     STATUS, 0
        return
rx_bad: bcf     STATUS, 0
        return

send:   call    hw_serial_out
        goto    bit_4800

; FSR0 -> palabra W de row
row_fsr:
        lslf    WREG, W
        addlw   low ROW
        movwf   FSR0L
        movlw   high ROW
        movwf   FSR0H
        return

; valH:valL = comienzo del programa del slot
slot_base:
        movlw   low SLOT0
        movwf   valL
        movlw   high SLOT0
        movwf   valH
        btfss   slot, 0
        return
        movlw   low SLOTSZ
        addwf   valL, F
        movlw   high SLOTSZ
        addwfc  valH, F
        return

dPage   EQU dest
dAtL    EQU hiL
dAtH    EQU hiH
dFirst  EQU flags               ; primer byte de la página
dHigh   EQU ifbits
dNext   EQU loL                 ; primer byte de la página siguiente
dStart  EQU loH                 ; número de bloques extra
; Las pilas de tareas no se usan durante la descarga: empaquetado de table
wL      EQU tpc+0
wH      EQU tpc+1
wBits   EQU tpc+2               ; bits en w
wWord   EQU tpc+3               ; palabras de la mitad ya completas
wByte   EQU tpc+4
dTask0  EQU tpc+5

; La descarga empieza por AA (slot 0) o A8 (slot 1) y el número N de bloques
; extra, que llegan del último al primero; la página 0 llega al final. Las
; páginas 0 a 4 son el programa: la palabra k son sus bytes 2k+1 y 2k+2. Las
; páginas 5 y 6 son table: sus bytes pares. El slot 0 sigue con 256 bytes de
; EEPROM y 69; el slot 1 termina en la imagen.
download:
        call    bit_4800
        movlw   64
        movwf   rL
dl_hello:
        movlw   0xF0
        call    send
        decfsz  rL, F
        goto    dl_hello
        movlw   0xA5
        call    send
        movlw   0x8A            ; 20M2, firmware 8.A
        call    send
        movlw   low 3000
        movwf   toL
        movlw   high 3000
        movwf   toH
        movlw   0
        call    wait_rx
        IFNC
        return
        call    rx500
        IFNC
        return
        movf    sByte, W
        xorlw   0xAA
        IFZ
        goto    dl_slot0
        movf    sByte, W
        xorlw   0xA8
        IFNZ
        return
        movlw   1
        goto    dl_slot
dl_slot0:
        movlw   0
dl_slot:
        movwf   slot
        movlw   100
        movwf   toL
        clrf    toH
        call    receive
        IFNC
        return
        movlw   7
        subwf   sByte, W
        IFC
        return
        movf    sByte, W
        movwf   dPage
        movwf   dStart
        clrf    dNext
dl_page:
        call    rx500
        IFNC
        return
        movf    sByte, W
        movwf   dFirst
        ; escribir en Flash detiene la CPU: va siempre antes del eco
        movf    dPage, W
        xorwf   dStart, W
        IFNZ
        goto    dl_echo_first
        call    slot_base
        bcf     STATUS, 0
        call    flash_row       ; invalida el programa anterior del slot
dl_echo_first:
        movlw   5
        subwf   dPage, W
        IFNC
        goto    dl_send_first
        clrf    wBits           ; página de table: su byte 0 es el primero
        clrf    wWord
        movf    dFirst, W
        call    pack
dl_send_first:
        movf    dFirst, W
        call    send
        movlw   1
        movwf   dAtL
        clrf    dAtH
        clrf    dHigh
dl_byte:
        call    rx500
        IFNC
        return
        movlw   5
        subwf   dPage, W
        IFNC
        goto    dl_program
        btfsc   dAtL, 0         ; table: solo los bytes pares
        goto    dl_tab_odd
        movf    sByte, W
        call    pack
        goto    dl_echo
dl_tab_odd:
        movlw   0xFF            ; el 511 cierra la mitad
        xorwf   dAtL, W
        IFNZ
        goto    dl_echo
        btfsc   dAtH, 0
        call    pack_end
        goto    dl_echo
dl_program:
        btfss   dAtL, 0
        goto    dl_even
        movlw   0x3F
        andwf   sByte, W
        movwf   dHigh
        movlw   0xFF            ; el 511 cierra la página
        xorwf   dAtL, W
        IFNZ
        goto    dl_echo
        btfss   dAtH, 0
        goto    dl_echo
        movlw   255
        movwf   rL              ; k
        movf    dNext, W
        movwf   valL
        goto    dl_word
dl_even:
        lsrf    dAtH, W         ; k = at/2 - 1
        rrf     dAtL, W
        addlw   -1
        movwf   rL
        movf    sByte, W
        movwf   valL
dl_word:
        movf    dHigh, W
        movwf   valH
        movlw   4               ; en un slot caben 1184 palabras
        xorwf   dPage, W
        IFNZ
        goto    dl_keep
        movlw   160
        subwf   rL, W
        IFC
        goto    dl_echo
dl_keep:
        movlw   0x1F
        andwf   rL, W
        movwf   rH              ; hueco en la fila
        call    row_fsr
        movf    valL, W
        movwi   FSR0++
        movf    valH, W
        movwi   FSR0++
        movf    dPage, F
        IFNZ
        goto    dl_flush
        movlw   0xE0            ; página 0: la fila 0 se escribe al final
        andwf   rL, W
        IFNZ
        goto    dl_flush
        movf    rH, W
        addlw   32
        call    row_fsr
        movf    valL, W
        movwi   FSR0++
        movf    valH, W
        movwi   FSR0++
        goto    dl_echo
dl_flush:
        movlw   31
        xorwf   rH, W
        IFNZ
        goto    dl_echo
        call    slot_base
        movlw   31
        subwf   rL, W
        addwf   valL, F
        movf    dPage, W
        addwfc  valH, F
        clrw
        call    row_fsr
        bsf     STATUS, 0
        call    flash_row
dl_echo:
        movf    sByte, W
        call    send
        incf    dAtL, F
        IFZ
        incf    dAtH, F
        btfss   dAtH, 1         ; hasta 511
        goto    dl_byte
        movf    dFirst, W
        movwf   dNext
        movf    dPage, F
        IFZ
        goto    dl_data
        decf    dPage, F
        goto    dl_page
dl_data:
        btfsc   slot, 0         ; el slot 1 no trae EEPROM
        goto    dl_commit
        clrf    dAtL            ; 256 bytes de EEPROM
dl_ee:  call    rx500
        IFNC
        return
        movf    sByte, W
        movwf   dHigh
        call    send
        movf    dHigh, W
        movwf   valL
        movf    dAtL, W
        call    hw_data_write
        incfsz  dAtL, F
        goto    dl_ee
        call    rx500
        IFNC
        return
        movf    sByte, W
        xorlw   0x69
        IFNZ
        return
dl_commit:
        ; mapa de tareas: se conserva el del otro slot
        movlw   low TASKS_AT
        movwf   valL
        movlw   high TASKS_AT
        movwf   valH
        btfss   slot, 0
        incf    valL, F
        FAR0    flash_abs
        movf    valL, W
        movwf   dTask0
        movlw   low ROW
        movwf   FSR0L
        movlw   high ROW
        movwf   FSR0H
        movlw   32
        movwf   tn
dl_zero:
        clrw
        movwi   FSR0++
        movwi   FSR0++
        decfsz  tn, F
        goto    dl_zero
        movf    slot, W         ; palabra del otro slot
        xorlw   1
        call    row_fsr
        movf    dTask0, W
        movwf   INDF0
        movf    slot, W
        call    row_fsr
        movf    dFirst, W       ; primer byte de la imagen: un bit por tarea
        movwf   INDF0
        clrw
        call    row_fsr
        movlw   low TASKS_AT
        movwf   valL
        movlw   high TASKS_AT
        movwf   valH
        bsf     STATUS, 0
        call    flash_row
        movlw   32              ; la fila que valida el programa
        call    row_fsr
        call    slot_base
        bsf     STATUS, 0
        goto    flash_row

; --- empaquetado de table ----------------------------------------------------
; Añade el byte W a la ristra de bits de la mitad en curso (página 5 o 6).
pack:   movwf   wByte
        movlw   8
        movwf   tn
pk_bit: lslf    wByte, F
        rlf     wL, F
        rlf     wH, F
        incf    wBits, F
        movlw   14
        xorwf   wBits, W
        IFZ
        call    pack_word       ; conserva tn
        decfsz  tn, F
        goto    pk_bit
        return

; guarda la palabra completa; cada 32 escribe la fila
pack_word:
        clrf    wBits
        movlw   31
        andwf   wWord, W
        call    row_fsr
        movf    wL, W
        movwi   FSR0++
        movf    wH, W
        movwi   FSR0++
        incf    wWord, F
        movlw   31
        andwf   wWord, W
        IFNZ
        return
        movf    tn, W
        movwf   rH
        movlw   32
        call    pack_row
        movf    rH, W
        movwf   tn
        return

; escribe la fila de row en la palabra wWord - W de la mitad
pack_row:
        subwf   wWord, W
        movwf   valL
        clrf    valH
        movlw   6               ; la segunda mitad empieza 160 palabras después
        xorwf   dPage, W
        IFNZ
        goto    pr_tab
        movlw   160
        addwf   valL, F
        IFC
        incf    valH, F
pr_tab: movlw   low TAB0
        addwf   valL, F
        movlw   high TAB0
        addwfc  valH, F
        btfss   slot, 0
        goto    pr_write
        movlw   low TABSZ
        addwf   valL, F
        movlw   high TABSZ
        addwfc  valH, F
pr_write:
        clrw
        call    row_fsr
        bsf     STATUS, 0
        goto    flash_row

; completa la última palabra y escribe la fila a medias
pack_end:
pe_pad: movf    wBits, F
        IFZ
        goto    pe_row
        lslf    wL, F
        rlf     wH, F
        incf    wBits, F
        movlw   14
        xorwf   wBits, W
        IFNZ
        goto    pe_pad
        call    pack_word
pe_row: movlw   31
        andwf   wWord, W
        IFZ
        return
        goto    pack_row

; --- arranque y bucle principal ----------------------------------------------
pins_safe:
        movlp   16
        call    (an_off) & 0x7FF
        movlp   8
        call    sv_off
        call    hs_off
        call    hw_pwm_stop
        movlb   1
        movlw   0x16            ; RA1, RA2, RA4; RA0 sigue de salida serie
        iorwf   TRISA, F
        movlw   0xFF
        movwf   TRISB
        movwf   TRISC
        movlb   2
        clrf    LATA
        clrf    LATB
        clrf    LATC
        movlb   0
        return

hw_main:
        movlb   3
        clrf    ANSELA
        clrf    ANSELB
        clrf    ANSELC
        movlb   7               ; entradas TTL, como el 20M2
        clrf    INLVLA
        clrf    INLVLB
        clrf    INLVLC
        movlb   2
        clrf    LATA
        movlb   1
        bcf     TRISA, 0
        movlb   5
        movlw   0x4A            ; CCP1 y 2 con Timer6, 3 con Timer2, 4 con Timer4
        movwf   CCPTMRS
        movlb   0
        clrw
        call    set_clock
        FAR0    run_reset
mn_clock:
        movlb   4               ; sin pull-ups hasta que el programa las pida
        clrf    WPUA & 0x7F
        clrf    WPUB & 0x7F
        clrf    WPUC & 0x7F
        movlb   0
        clrf    dirC6
        call    sv_off
        call    it_off
        FAR0    program_tasks
        call    set_clock
        clrf    highMs
        movlw   30              ; al alimentar se mira la línea antes de ejecutar,
        movwf   boot            ; para poder regrabar tras un disconnect
        call    ms_restart
GLOBAL  mn_loop, msT            ; para pruebas/emu_asm.py
mn_loop:
        call    ms_due
        IFNC
        goto    mn_step
        FAR0    run_ms
        btfss   RXBIT
        goto    mn_low
        movf    discon, F
        IFNZ
        goto    mn_low
        incf    highMs, F
        goto    mn_boot
mn_low: clrf    highMs
mn_boot:
        movf    boot, F
        IFNZ
        decf    boot, F
        movlw   5               ; 5 ms seguidos en alto: el editor busca el chip
        subwf   highMs, W
        IFNC
        goto    mn_step
        call    pins_safe
        clrf    speed
        clrw
        call    set_clock
        call    download
        FAR0    run_reset
        goto    mn_clock
mn_step:
        movf    boot, F
        IFNZ
        goto    mn_loop
        call    it_check
        FAR0    run_step
        goto    mn_loop
