; Plataforma del simulador: hace lo mismo que el arnés de C de pruebas/simular.py.
; La salida serie se guarda en 0x22D0 (bancos 9 y 10, 160 bytes) y los
; contadores en 0x2370 (banco 11).
OUTBUF  EQU 0x22D0
SIMV    EQU 0x2370
pulses  EQU SIMV + 0            ; 2 bytes
outlen  EQU SIMV + 2
inpos   EQU SIMV + 3
steps   EQU SIMV + 4            ; 2
msecs   EQU SIMV + 6            ; 2
EE      EQU 0x2380              ; 64 bytes de EEPROM

#include "programa.inc"
#include "tramp.inc"

program_tasks:
        retlw   TASKS_MASK

PSECT code1,class=CODE,delta=2

fsr_simv:                       ; FSR0 -> SIMV + W
        addlw   low SIMV
        movwf   FSR0L
        movlw   high SIMV
        movwf   FSR0H
        return

hw_main:
        movlw   0               ; borra los contadores y la EEPROM simulada
        call    fsr_simv
        movlw   80
        movwf   tn
pf_clr: clrw
        movwi   FSR0++
        decfsz  tn, F
        goto    pf_clr
        movlw   low EE
        movwf   FSR0L
        movlw   high EE
        movwf   FSR0H
        movlw   10
        movwi   FSR0++
        movlw   20
        movwi   FSR0++
        movlw   30
        movwi   FSR0++
        FAR0    run_reset
; hasta 5000 órdenes o 40000 ms
pf_loop:
        movf    lenL, W
        iorwf   lenH, W
        IFZ
        goto    pf_end
        FAR0    run_step
        IFNC
        goto    pf_idle
        movlw   4
        call    count
        xorlw   high 5000
        IFNZ
        goto    pf_loop
        goto    pf_end
pf_idle:
        FAR0    run_ms
        movlw   6
        call    count
        xorlw   high 40000
        IFNZ
        goto    pf_loop
pf_end: ljmp    fin

; suma 1 al contador de 16 bits SIMV + W; devuelve su byte alto
count:  call    fsr_simv
        movlw   1
        addwf   INDF0, F
        incf    FSR0L, F
        movlw   0
        addwfc  INDF0, F
        movf    INDF0, W
        return

hw_pin_write:
        movlw   0
        call    count
        return
hw_isr:
        retfie
it_off:
        return
hw_op_setint:
hw_op_hser:
hw_op_tune:
an_reg:
an_adcsetup:
hw_op_servo:
hw_op_nap:
hw_op_bod:
hw_op_pulsout:
hw_op_pulsin:
hw_op_count:
hw_op_button:
hw_op_sound:
hw_op_pullup:
        movlp   0
        goto    (op_halt) & 0x7FF
hw_pin_dir:
        return
hw_port_read:
        retlw   0
hw_port_write:
        return
hw_pin_read:
        retlw   0

hw_serial_out:                     ; byte en W
        movwf   tmp
        movlw   2
        call    fsr_simv
        movf    INDF0, W
        movwf   tn
        sublw   159
        IFNC
        return
        incf    INDF0, F
        movf    tn, W
        addlw   low OUTBUF
        movwf   FSR0L
        movlw   high OUTBUF
        movwf   FSR0H
        IFC
        incf    FSR0H, F
        movf    tmp, W
        movwf   INDF0
        return

hex1:   andlw   0x0F            ; W = cifra hexadecimal
        addlw   -10
        IFC
        addlw   'A' - '0' - 10
        addlw   '0' + 10
        goto    hw_serial_out

hw_serial_put:                     ; 'o', pata, modo, byte
        movwf   hiH
        movlw   'o'
        call    hw_serial_out
        movf    opin, W
        call    hex1
        movf    omode, W
        call    hex1
        movf    hiH, W
        goto    hw_serial_out

hw_serial_get:                     ; el texto de «entrada»; al acabarse, plazo o descarga
        movlw   3
        call    fsr_simv
        movf    INDF0, W
        addlw   low entrada
        movwf   valL
        movlw   high entrada
        movwf   valH
        IFC
        incf    valH, F
        FAR0    flash_abs
        movf    valL, F
        IFZ
        goto    sg_end
        movf    valL, W
        movwf   xL
        movlw   3
        call    fsr_simv
        incf    INDF0, F
        retlw   1
sg_end: movf    hiL, W
        andwf   hiH, W
        xorlw   0xFF
        IFZ
        retlw   2
        retlw   0

hw_data_read:                      ; W = dirección -> W
        movwf   tmp
        movlw   200
        xorwf   tmp, W
        IFZ
        retlw   65
        movlw   201
        xorwf   tmp, W
        IFZ
        retlw   66
        movlw   0xC0
        andwf   tmp, W
        IFNZ
        retlw   0
        movf    tmp, W
        addlw   low EE
        movwf   FSR0L
        movlw   high EE
        movwf   FSR0H
        movf    INDF0, W
        return

hw_data_write:                     ; W = dirección, valL = valor
        movwf   tmp
        andlw   0xC0
        IFNZ
        return
        movf    tmp, W
        addlw   low EE
        movwf   FSR0L
        movlw   high EE
        movwf   FSR0H
        movf    valL, W
        movwf   INDF0
        return

hw_adc_read:                       ; pata * 61 + 5
        movf    valL, W
        movwf   tmp
        movlw   5
        movwf   valL
        clrf    valH
        incf    tmp, F
ad_add: decf    tmp, F
        IFZ
        return
        movlw   61
        addwf   valL, F
        movlw   0
        addwfc  valH, F
        goto    ad_add

hex3:                           ; hi como 3 cifras
        movf    hiH, W
        call    hex1
        swapf   hiL, W
        call    hex1
        movf    hiL, W
        goto    hex1

hw_pwm_start:                      ; 'P', pata, periodo, ciclo, temporizador
        movlw   'P'
        call    hw_serial_out
        movf    dest, W
        call    hex1
        swapf   flags, W
        call    hex1
        movf    flags, W
        call    hex1
        call    hex3
        movf    loL, W
        goto    hex1

hw_pwm_duty:
        movlw   'D'
        call    hw_serial_out
        movf    dest, W
        call    hex1
        goto    hex3

hw_pwm_stop:
        return

hw_set_speed:
        movlw   'F'
        call    hw_serial_out
        movf    speed, W
        addlw   '0'
        goto    hw_serial_out

hw_chip_reset:
        movlp   0
        goto    run_reset

        PSECT finv,class=CODE,delta=2
fin:    goto    fin
