; hsersetup, hserout y hserin con la UART del chip: sale por C.0 (RB7) y entra
; por B.6 (RB5), las mismas patas que en el 20M2. Sin recepción en segundo plano.
; hserout usa el envío de serout con opin = 0xFE.

RCREG3  EQU 0x19                ; banco 3
TXREG3  EQU 0x1A
SPBRGL3 EQU 0x1B
SPBRGH3 EQU 0x1C
RCSTA3  EQU 0x1D
TXSTA3  EQU 0x1E
BAUD3   EQU 0x1F

PSECT code1
hs_off: movlb   3
        clrf    RCSTA3
        clrf    TXSTA3
        movlb   0
        return

hw_op_hser:                     ; ifbits: 0xA setup, 0xB hserin, 0xC hserout
        movf    ifbits, W
        xorlw   0xB
        IFZ
        goto    hs_in
        xorlw   0xB ^ 0xC
        IFZ
        goto    hs_out

        LLAMA0  operand         ; divisor para el reloj que cree el programa
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        LLAMA0  take1
        LLAMA0  operand         ; modo: bit 1 invierte la salida
        call    hs_off
        movf    hiL, W
        iorwf   hiH, W
        IFZ
        goto    o2_done         ; hsersetup off
        call    o2_k            ; sCnt = log2(reloj real / reloj del programa)
        incf    hiL, F
        IFZ
        incf    hiH, F
        movf    sCnt, F
        IFZ
        goto    hs_n
hs_shl: lslf    hiL, F
        rlf     hiH, F
        decfsz  sCnt, F
        goto    hs_shl
hs_n:   movlw   1
        subwf   hiL, F
        movlw   0
        subwfb  hiH, F
        movlb   1
        bcf     TRISB & 0x7F, 7
        bsf     TRISB & 0x7F, 5
        movlb   3
        movlw   0x08            ; BRG16
        btfsc   valL, 1
        iorlw   0x10            ; SCKP: salida invertida
        movwf   BAUD3
        movlb   0
        movf    hiL, W
        movlb   3
        movwf   SPBRGL3
        movlb   0
        movf    hiH, W
        movlb   3
        movwf   SPBRGH3
        movlw   0x24            ; TXEN, BRGH
        movwf   TXSTA3
        movlw   0x90            ; SPEN, CREN
        movwf   RCSTA3
        movlb   0
        goto    o2_done

hs_in:  LLAMA0  take7
        movf    valL, W
        movwf   vcode
        btfss   PIR1, 5         ; RCIF
        goto    hs_over
        movlb   3
        movf    RCREG3, W
        movlb   0
        movwf   valL
        clrf    valH
        LLAMA0  var_write
hs_over:                        ; desbordada y ya vacía: se rearma
        movlb   3
        btfss   RCSTA3, 1       ; OERR
        goto    hs_i1
        movlb   0
        btfsc   PIR1, 5
        goto    o2_done
        movlb   3
        bcf     RCSTA3, 4
        bsf     RCSTA3, 4
hs_i1:  movlb   0
        goto    o2_done

hs_out: LLAMA0  operand         ; 1 = enviar antes un break
        movlw   0xFE
        movwf   opin
        btfss   valL, 0
        goto    hs_item
        movlb   3
        btfss   TXSTA3, 5
        goto    hs_nb
        bsf     TXSTA3, 3       ; SENDB
        clrf    TXREG3
hs_nb:  movlb   0
hs_item:
        LLAMA0  send_value
        LLAMA0  take1
        btfsc   valL, 0
        goto    hs_item
        goto    o2_done

; W -> UART; sin hsersetup no hace nada
hs_put: movwf   sByte
        movlb   3
        btfss   TXSTA3, 5       ; TXEN
        goto    hp_end
        movlb   0
hp_w:   btfss   PIR1, 4         ; TXIF
        goto    hp_w
        movf    sByte, W
        movlb   3
        movwf   TXREG3
hp_end: movlb   0
        return
