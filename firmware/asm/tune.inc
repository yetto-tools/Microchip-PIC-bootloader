; tune: pata, velocidad, un operando que no se usa y notas con «hay más».
; Nota: bits 7-6 duración, 5-4 octava, 3-0 nota (12 a 15: silencio). La unidad
; de tiempo son 16458 ticks x velocidad: la negra son 16 y detrás de cada nota
; hay un silencio de 1/8 de su duración. Medido en el 20M2.
; flags = suena; xH:xL = unidades; rH:rL = medio periodo; hiH:loH = resto

PSECT code2,class=CODE,delta=2

TN_UNIT EQU 16458
TN_REST EQU 2000

tn_op:  movlp   0
        call    (operand) & 0x7FF
        movlp   16
        movf    valL, W
        return

hw_op_tune:
        call    tn_op
        movwf   dest
        call    tn_op
        andlw   0x0F
        IFZ
        movlw   1
        movwf   hiL             ; velocidad
        call    tn_op
tn_note:
        call    tn_op
        movwf   ifbits
        movlp   0
        call    (take1) & 0x7FF
        movlp   16
        movf    valL, W
        movwf   loL             ; hay más
        movf    dest, W         ; pata como salida; FSR1 -> LAT
        movlp   8
        call    (pin_find) & 0x7FF
        movlp   16
        IFNC
        goto    tn_next         ; C.6 es solo entrada
        movf    FSR1L, W
        movwf   sCnt
        movlp   8
        call    (to_tris) & 0x7FF
        comf    sMask, W
        andwf   INDF1, F
        movf    sCnt, W
        movwf   FSR1L
        call    (to_lat) & 0x7FF
        movlp   16

        movlw   16              ; 00 negra
        btfsc   ifbits, 6
        movlw   8               ; 01 corchea
        btfsc   ifbits, 7
        movlw   32              ; 11 blanca
        movwf   hiH             ; unidades de la nota
        movf    ifbits, W
        andlw   0xC0
        xorlw   0x80
        movlw   64              ; 10 redonda
        IFZ
        movwf   hiH

        movlw   low TN_REST
        movwf   rL
        movlw   high TN_REST
        movwf   rH
        clrf    flags
        movf    ifbits, W
        andlw   0x0F
        sublw   11
        IFNC
        goto    tn_play
        incf    flags, F
        movf    ifbits, W
        andlw   0x0F
        call    tn_low
        movwf   rL
        movf    ifbits, W
        andlw   0x0F
        call    tn_high
        movwf   rH
        btfsc   ifbits, 4       ; x1: una octava arriba
        goto    tn_up
        btfss   ifbits, 5       ; 10: una octava abajo
        goto    tn_play
        lslf    rL, F
        rlf     rH, F
        goto    tn_play
tn_up:  lsrf    rH, F
        rrf     rL, F
tn_play:
        call    tn_count
        call    tn_run
        comf    sMask, W
        andwf   INDF1, F        ; en bajo entre notas
        lsrf    hiH, F
        lsrf    hiH, F
        lsrf    hiH, F
        clrf    flags
        movlw   low TN_REST
        movwf   rL
        movlw   high TN_REST
        movwf   rH
        call    tn_count
        call    tn_run
tn_next:
        btfsc   loL, 0
        goto    tn_note
        movlp   0
        goto    (done) & 0x7FF

; xH:xL = hiH x velocidad
tn_count:
        clrf    xL
        clrf    xH
        movf    hiL, W
        movwf   tn
tc_add: movf    hiH, W
        addwf   xL, F
        IFC
        incf    xH, F
        decfsz  tn, F
        goto    tc_add
        return

; xH:xL unidades, cambiando la pata cada rH:rL ticks si flags
tn_run: movf    TMR1H, W
        movwf   t0+1
        movf    TMR1L, W
        movwf   t0
        movf    TMR1H, W
        xorwf   t0+1, W
        IFNZ
        goto    tn_run
        movlw   low TN_UNIT
        movwf   loH
        movlw   high TN_UNIT
        movwf   msT             ; resto de la unidad en curso
tn_half:
        movf    rL, W
        addwf   t0, F
        movf    rH, W
        addwfc  t0+1, F
        movlp   8
        call    (t_wait) & 0x7FF
        movlp   16
        movf    sMask, W
        btfsc   flags, 0
        xorwf   INDF1, F
        movf    rL, W
        subwf   loH, F
        movf    rH, W
        subwfb  msT, F
        IFC
        goto    tn_half
        movlw   low TN_UNIT
        addwf   loH, F
        movlw   high TN_UNIT
        addwfc  msT, F
        movlw   1
        subwf   xL, F
        movlw   0
        subwfb  xH, F
        movf    xL, W
        iorwf   xH, W
        IFNZ
        goto    tn_half
        return

; medio periodo de la octava central (do = 527,8 Hz) en ticks de 0,25 us
tn_low: brw
        retlw   low 3792
        retlw   low 3549
        retlw   low 3382
        retlw   low 3154
        retlw   low 2987
        retlw   low 2821
        retlw   low 2667
        retlw   low 2501
        retlw   low 2349
        retlw   low 2272
        retlw   low 2106
        retlw   low 2029
tn_high:
        brw
        retlw   high 3792
        retlw   high 3549
        retlw   high 3382
        retlw   high 3154
        retlw   high 2987
        retlw   high 2821
        retlw   high 2667
        retlw   high 2501
        retlw   high 2349
        retlw   high 2272
        retlw   high 2106
        retlw   high 2029

PSECT code1             ; lo que sigue en hw.inc
