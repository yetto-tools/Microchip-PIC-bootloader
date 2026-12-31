; Grupo analógico: canales internos del ADC, adcsetup y los registros que el
; compilador escribe para fvrsetup, dacsetup, daclevel y calibfreq. Los
; registros son los del propio chip: el 20M2 es el mismo PIC16F1829.

PSECT code2,class=CODE,delta=2

; readadc de un canal interno (sByte = 29 temperatura, 30 DAC, 31 referencia)
; -> valH:valL. calibadc usa siempre 1,024 V, diga lo que diga fvrsetup.
an_intern:
        movlw   29
        subwf   sByte, W
        IFNC
        return
        lslf    sByte, F        ; canal y encendido, antes de dejar el banco 0
        lslf    sByte, W
        iorlw   1
        movwf   xL
        movlb   2
        movf    0x17, W         ; FVRCON
        movwf   xH
        movf    xL, W
        xorlw   31 << 2 | 1
        IFNZ
        goto    an_conv
        movf    xH, W
        andlw   0x30            ; TSEN y TSRNG como estaban
        iorlw   0x81            ; FVREN, 1,024 V al ADC
        movwf   0x17
an_rdy: btfss   0x17, 6         ; FVRRDY
        goto    an_rdy
an_conv:
        movlb   1
        movf    xL, W
        movwf   ADCON0
        movlw   0xA0            ; justificado a la derecha, Fosc/32, VDD
        movwf   ADCON1
        movlw   0               ; 256 vueltas: el sensor pide 200 us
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
        movlb   2
        movf    xH, W
        movwf   0x17
        movlb   0
        return

; adcsetup = valH:valL: el bit n deja analógica la pata n (B.0 = 0, C.0 = 8)
an_adcsetup:
        movlb   3
        clrw
        btfsc   valL, 0         ; RA1
        iorlw   0x02
        btfsc   valL, 1         ; RA2
        iorlw   0x04
        btfsc   valH, 7         ; RA4
        iorlw   0x10
        movwf   ANSELA
        clrw
        btfsc   valL, 5         ; RB4
        iorlw   0x10
        btfsc   valL, 6         ; RB5
        iorlw   0x20
        movwf   ANSELB
        clrw
        btfsc   valL, 2         ; RC0
        iorlw   0x01
        btfsc   valL, 3         ; RC1
        iorlw   0x02
        btfsc   valL, 4         ; RC2
        iorlw   0x04
        btfsc   valH, 3         ; RC3
        iorlw   0x08
        btfsc   valH, 1         ; RC7
        iorlw   0x80
        btfsc   valH, 2         ; RC6
        iorlw   0x40
        movwf   ANSELC
        movlb   0
        return

; Cola extendida 0x6nn (loL = nn): registro nn de la tabla. Sigue un bit:
; 1 = escribir un operando, 0 = leer a una variable.
an_reg: movf    loL, W
        xorlw   0x38            ; 0x098 OSCTUNE: calibfreq
        IFZ
        goto    an_ok
        xorlw   0x38 ^ 0x3D     ; 0x09D ADCON0
        IFZ
        goto    an_ok
        xorlw   0x3D ^ 0x57     ; 0x117 FVRCON
        IFZ
        goto    an_ok
        xorlw   0x57 ^ 0x58     ; 0x118 DACCON0
        IFZ
        goto    an_ok
        xorlw   0x58 ^ 0x59     ; 0x119 DACCON1
        IFZ
        goto    an_ok
        movlp   0
        goto    (op_halt) & 0x7FF
an_ok:  movlp   0
        call    (take1) & 0x7FF
        movlp   16
        btfss   valL, 0
        goto    an_rd
        movlp   0
        call    (operand) & 0x7FF
        movlp   16
        call    an_fsr
        movf    valL, W
        movwf   INDF0
        goto    an_end
an_rd:  movlp   0
        call    (take7) & 0x7FF
        movlp   16
        movf    valL, W
        movwf   vcode
        call    an_fsr
        movf    INDF0, W
        movwf   valL
        clrf    valH
        movlp   0
        call    (var_write) & 0x7FF
an_end: movlp   0
        goto    (done) & 0x7FF

; FSR0 -> banco loL>>5, posición loL&31
an_fsr: clrf    FSR0H
        movf    loL, W
        andlw   0x1F
        movwf   FSR0L
        btfsc   loL, 5
        bsf     FSR0L, 7
        btfsc   loL, 6
        bsf     FSR0H, 0
        btfsc   loL, 7
        bsf     FSR0H, 1
        return

; una descarga nueva empieza con todo como tras un reinicio
an_off: movlb   3
        clrf    ANSELA
        clrf    ANSELB
        clrf    ANSELC
        movlb   2
        clrf    0x17            ; FVRCON
        clrf    0x18            ; DACCON0
        clrf    0x19            ; DACCON1
        movlb   1
        clrf    0x18            ; OSCTUNE
        movlb   0
        return

PSECT code1             ; lo que sigue en hw.inc
