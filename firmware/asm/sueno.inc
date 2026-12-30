; sleep, nap, disablebod y enablebod. En la página 2: la 1 está llena.

PSECT code2,class=CODE,delta=2
; --- sleep y nap: SLEEP con el watchdog --------------------------------------
; nap n = 16 ms x 2^n (n hasta 14). sleep n = n periodos de 2 s; sleep 0 duerme
; hasta que se quite la alimentación. El Timer1 se para mientras tanto.
hw_op_nap:
        movlp   0
        call    operand
        movlp   16
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        movlp   0
        call    take1
        movlp   16
        btfss   valL, 0
        goto    sl_sleep
        movf    loL, W          ; nap: n, con tope en 14
        sublw   14
        movlw   14
        IFC
        movf    loL, W
        movf    loH, F
        IFNZ
        movlw   14
        addlw   4               ; WDTPS 4 = 16 ms
        call    sl_wdt
        movlp   0
        goto    (done) & 0x7FF
sl_sleep:
        movf    loL, W
        iorwf   loH, W
        IFNZ
        goto    sl_lp
        movlb   1
        bcf     WDTCON & 0x7F, 0
        movlb   0
sl_ever:
        sleep
        nop
        goto    sl_ever
sl_lp:  movlw   11              ; 2 s
        call    sl_wdt
        movlw   1
        subwf   loL, F
        movlw   0
        subwfb  loH, F
        movf    loL, W
        iorwf   loH, W
        IFNZ
        goto    sl_lp
        movlp   0
        goto    (done) & 0x7FF

; W = WDTPS: duerme un periodo del watchdog
sl_wdt: movwf   sByte
        lslf    sByte, W
        iorlw   1               ; SWDTEN
        movlb   1
        movwf   WDTCON & 0x7F
        clrwdt
        sleep
        nop
        bcf     WDTCON & 0x7F, 0
        movlb   0
        return

hw_op_bod:                      ; valL: subcódigo 010 apaga, 011 enciende
        movlb   2
        bcf     BORCON & 0x7F, 7
        btfsc   valL, 0
        bsf     BORCON & 0x7F, 7
        movlb   0
        movlp   0
        goto    (done) & 0x7FF

PSECT code1             ; lo que sigue en hw.inc
