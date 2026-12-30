; servo y servopos en B.0-B.7: pulso de valor x 10 us cada 20 ms (como el 20M2),
; uno detrás de otro, con la interrupción del Timer0 a 2 us por paso.
; high, low y toggle sobre la pata detienen su servo.

FRAME   EQU 10025               ; 20,05 ms en pasos de 2 us

PSECT udata_bank9               ; lineal 0x22D0: RAM del sistema libre
sv_mask: DS 1                   ; bit n = servo en B.n
sv_ch:   DS 1                   ; canal en alto; 0xFF = en el hueco
sv_rem:  DS 2                   ; pasos que faltan para el siguiente flanco
sv_sum:  DS 2                   ; pasos gastados en esta vuelta
sv_val:  DS 8

PSECT code2,class=CODE,delta=2  ; la interrupción, en la página 2
sv_lat: brw                     ; byte bajo del LAT de B.n (banco 2)
        retlw   0x0C            ; B.0 = RA1
        retlw   0x0C            ; B.1 = RA2
        retlw   0x0E            ; B.2 = RC0
        retlw   0x0E
        retlw   0x0E
        retlw   0x0D            ; B.5 = RB4
        retlw   0x0D
        retlw   0x0D
sv_bit: brw                     ; máscara de B.n
        retlw   0x02
        retlw   0x04
        retlw   0x01
        retlw   0x02
        retlw   0x04
        retlw   0x10
        retlw   0x20
        retlw   0x40
sv_of:  brw                     ; 1 << n
        retlw   1
        retlw   2
        retlw   4
        retlw   8
        retlw   16
        retlw   32
        retlw   64
        retlw   128

hw_isr:
        bcf     INTCON, 2       ; TMR0IF
        movlb   9
        movf    sv_rem, W
        iorwf   sv_rem+1, W
        IFNZ
        goto    sv_sched
        movf    sv_ch, W        ; flanco: baja el canal en alto
        btfsc   WREG, 7
        goto    sv_next
        call    sv_at
        comf    FSR0L, W
        andwf   INDF1, F
sv_next:
        incf    sv_ch, F
        btfsc   sv_ch, 3
        goto    sv_gap
        movf    sv_ch, W
        call    sv_of
        andwf   sv_mask, W
        IFZ
        goto    sv_next
        movlw   low sv_val
        addwf   sv_ch, W
        movwf   FSR1L
        movlw   high sv_val
        movwf   FSR1H
        movf    INDF1, W
        IFZ
        goto    sv_next         ; 0: sin pulso
        movwf   sv_rem          ; valor x 5
        clrf    sv_rem+1
        lslf    sv_rem, F
        rlf     sv_rem+1, F
        lslf    sv_rem, F
        rlf     sv_rem+1, F
        addwf   sv_rem, F
        IFC
        incf    sv_rem+1, F
        movlw   6               ; lo que tarda la interrupción en subir la pata
        addwf   sv_rem, F
        IFC
        incf    sv_rem+1, F
        movf    sv_rem, W
        addwf   sv_sum, F
        movf    sv_rem+1, W
        addwfc  sv_sum+1, F
        movf    sv_ch, W
        call    sv_at
        movf    FSR0L, W
        iorwf   INDF1, F
        goto    sv_sched
sv_gap: movlw   0xFF
        movwf   sv_ch
        movlw   low FRAME
        movwf   sv_rem
        movlw   high FRAME
        movwf   sv_rem+1
        movf    sv_sum, W
        subwf   sv_rem, F
        movf    sv_sum+1, W
        subwfb  sv_rem+1, F
        clrf    sv_sum
        clrf    sv_sum+1
        IFC
        goto    sv_sched
        movlw   50              ; ocho pulsos largos llenan la vuelta
        movwf   sv_rem
        clrf    sv_rem+1
sv_sched:                       ; el siguiente desborde, a sv_rem pasos
        movf    sv_rem+1, F
        IFZ
        goto    sv_last
        decf    sv_rem+1, F     ; una vuelta entera de 256
        retfie
sv_last:
        comf    sv_rem, W
        addlw   1
        clrf    sv_rem
        movlb   0
        addwf   TMR0, F
        btfss   STATUS, 0
        retfie
        movlw   0xFF            ; el flanco ya toca
        movwf   TMR0
        retfie

; W = canal: FSR1 -> su LAT y FSR0L = máscara (la interrupción guarda los FSR)
sv_at:  movwf   FSR0H
        call    sv_bit
        movwf   FSR0L
        movf    FSR0H, W
        call    sv_lat
        movwf   FSR1L
        movlw   1
        movwf   FSR1H
        return

PSECT code1
; Timer0 a 2 us por paso con cualquiera de los dos relojes
sv_prescale:
        movlb   1
        movf    OPTION_REG & 0x7F, W
        andlw   0x80            ; se conserva nWPUEN
        iorlw   2               ; 16 MHz: 1:8
        movlb   0
        btfsc   T1CON, 4
        iorlw   1               ; 32 MHz: 1:16
        movlb   1
        movwf   OPTION_REG & 0x7F
        movlb   0
        return

; para todos (al arrancar y antes de una descarga)
sv_off: bcf     INTCON, 7
        bcf     INTCON, 5
        movlb   9
        clrf    sv_mask
        movlb   0
        return

; para el servo de la pata W, si lo tiene
sv_stop:
        movwf   sIdle
        sublw   7
        IFNC
        return
        movf    sIdle, W
        call    mask_of
        movlb   9
        andwf   sv_mask, W
        IFZ
        goto    ss_end
        bcf     INTCON, 7
        xorwf   sv_mask, F
        IFZ
        goto    ss_off          ; era el último
        bsf     INTCON, 7
        goto    ss_end
ss_off: bcf     INTCON, 5
ss_end: movlb   0
        return

; --- orden: pata (hiL), valor y un bit (0 servo, 1 servopos) -----------------
hw_op_servo:
        movf    hiL, W
        movwf   dest
        LLAMA0  operand
        movf    valL, W
        movwf   loL
        LLAMA0  take1
        movf    dest, W
        sublw   7
        IFNC
        goto    o2_done
        movlw   low sv_val
        addwf   dest, W
        movwf   FSR1L
        movlw   high sv_val
        movwf   FSR1H
        movf    loL, W
        movwf   INDF1
        btfsc   valL, 0
        goto    o2_done         ; servopos: solo el valor
        movf    dest, W
        call    mask_of
        movwf   sByte
        movlb   9
        andwf   sv_mask, W
        movlb   0
        IFNZ
        goto    o2_done         ; ya estaba en marcha
        movf    dest, W
        movwf   valL
        clrw
        call    hw_pin_write    ; baja y como salida
        bcf     INTCON, 7
        movlb   9
        movf    sv_mask, F
        IFNZ
        goto    sv_add
        movlw   0xFF
        movwf   sv_ch
        clrf    sv_rem
        clrf    sv_rem+1
        clrf    sv_sum
        clrf    sv_sum+1
        movlb   0
        call    sv_prescale
        bcf     INTCON, 2
        bsf     INTCON, 5
        movlb   9
sv_add: movlb   0
        movf    dest, W
        call    mask_of
        movlb   9
        iorwf   sv_mask, F
        movlb   0
        bsf     INTCON, 7
        goto    o2_done
