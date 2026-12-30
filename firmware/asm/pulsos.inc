; pulsout, pauseus, pulsin, count, button, sound y pullup. Van en la página 1:
; a las rutinas del intérprete (página 0) se llama con LLAMA0.
; Temporales: los de la plataforma y los de la orden en curso; sin RAM propia.

LLAMA0  MACRO   destino
        movlp   0
        call    destino
        movlp   8
        ENDM

; operando pata -> dest
o2_pin:
        LLAMA0  operand
        movf    valL, W
        movwf   dest
        return

o2_done:
        movlp   0
        goto    (done) & 0x7FF

; la pata de dest como entrada; FSR1 -> su PORT y sMask = máscara
o2_input:
        movf    dest, W
        call    pin_find
        IFNC
        goto    oi_port         ; C.6 ya lo es
        call    to_tris
        movf    sMask, W
        iorwf   INDF1, F
oi_port:
        movf    dest, W
        goto    pin_in

; la pata de dest como salida; FSR1 -> su LAT y sMask. C = 0 si no puede (C.6)
o2_output:
        movf    dest, W
        call    pin_find
        IFNC
        return
        movf    FSR1L, W
        movwf   sCnt
        call    to_tris
        comf    sMask, W
        andwf   INDF1, F
        movf    sCnt, W
        movwf   FSR1L
        call    to_lat
        bsf     STATUS, 0
        return

; sCnt = log2 de las vueltas de 10 ciclos por cada 10 us: 2 con el reloj de
; 16 MHz; con el de 32 MHz (setfreq o tareas) depende de la velocidad
o2_k:   movlw   2
        movwf   sCnt
        btfss   T1CON, 4
        return
        movf    speed, W
        sublw   3
        movwf   sCnt
        return

; flags:rH:rL = unidades de 10 us -> vueltas
o2_scale:
        clrf    flags
        call    o2_k
        movf    sCnt, F
        IFZ
        return                  ; setfreq m32
os_1:   lslf    rL, F
        rlf     rH, F
        rlf     flags, F
        decfsz  sCnt, F
        goto    os_1
        return

; flags:rH:rL vueltas (más una) de 10 ciclos exactos
o2_delay:
        goto    $+1
        movlw   1
        subwf   rL, F
        movlw   0
        subwfb  rH, F
        subwfb  flags, F
        btfsc   STATUS, 0
        goto    o2_delay
        return

; --- pulsout (pauseus es un pulsout en C.6) ----------------------------------
hw_op_pulsout:
        call    o2_pin
        LLAMA0  operand
        movf    valL, W
        movwf   rL
        iorwf   valH, W
        IFZ
        goto    o2_done
        movf    valH, W
        movwf   rH
        call    o2_scale
        call    o2_output
        IFNC
        goto    po_wait
        movf    sMask, W
        xorwf   INDF1, F
        call    o2_delay
        movf    sMask, W
        xorwf   INDF1, F
        goto    o2_done
po_wait:
        call    o2_delay
        goto    o2_done

; --- pulsin ------------------------------------------------------------------
; cuenta vueltas hasta que (pata & sMask) == elH; C = 0 tras 65536 unidades
o2_wait:
        clrf    rL
        clrf    rH
        clrf    flags
ow_lp:  movf    INDF1, W
        andwf   sMask, W
        xorwf   elH, W
        btfsc   STATUS, 2
        goto    ow_hit
        goto    $+1
        incfsz  rL, F
        goto    ow_lp
        incf    rH, F
        btfss   STATUS, 2
        goto    ow_lp
        incf    flags, F
        movf    elL, W          ; vueltas por unidad
        subwf   flags, W
        btfss   STATUS, 0
        goto    ow_lp
        bcf     STATUS, 0
        return
ow_hit: bsf     STATUS, 0
        return

hw_op_pulsin:
        call    o2_pin
        LLAMA0  operand         ; estado que se mide
        movf    valL, W
        movwf   ifbits
        LLAMA0  take7
        movf    valL, W
        movwf   hiL             ; variable
        call    o2_input
        call    o2_k
        movlw   1
        movwf   elL
        movf    sCnt, F
        IFZ
        goto    pi_k
pi_shl: lslf    elL, F
        decfsz  sCnt, F
        goto    pi_shl
pi_k:   movf    sMask, W
        btfss   ifbits, 0
        movlw   0
        xorwf   sMask, W
        movwf   elH             ; primero, fuera de él
        call    o2_wait
        IFNC
        goto    pi_zero
        movf    elH, W
        xorwf   sMask, W
        movwf   elH             ; el flanco
        call    o2_wait
        IFNC
        goto    pi_zero
        movf    elH, W
        xorwf   sMask, W
        movwf   elH             ; hasta que se va
        call    o2_wait
        IFNC
        goto    pi_zero
        call    o2_k
        movf    sCnt, F
        IFZ
        goto    pi_store
pi_shr: lsrf    flags, F
        rrf     rH, F
        rrf     rL, F
        decfsz  sCnt, F
        goto    pi_shr
        goto    pi_store
pi_zero:
        clrf    rL
        clrf    rH
pi_store:
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        movf    hiL, W
        movwf   vcode
        LLAMA0  var_write
        goto    o2_done

; --- count: flancos de subida durante un periodo en ms ------------------------
; loH:loL = milisegundos; con setfreq el periodo se acorta igual que las pausas
o2_ms_scale:
        movf    speed, W
        IFZ
        return
        movwf   sCnt
om_1:   lsrf    loH, F
        rrf     loL, F
        decfsz  sCnt, F
        goto    om_1
        return

; descuenta de loH:loL los ms cumplidos; C = 1 cuando se acaban
o2_tick:
        call    ms_due
        IFNC
        return
        movlw   1
        subwf   loL, F
        movlw   0
        subwfb  loH, F
        movf    loL, W
        iorwf   loH, W
        IFNZ
        goto    o2_tick         ; puede haber más de un ms pendiente
        bsf     STATUS, 0
        return

hw_op_count:                    ; la pata llega en hiL
        movf    hiL, W
        movwf   dest
        LLAMA0  operand
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        LLAMA0  take7
        movf    valL, W
        movwf   hiL             ; variable
        clrf    rL
        clrf    rH
        call    o2_ms_scale
        movf    loL, W
        iorwf   loH, W
        IFZ
        goto    pi_store
        call    o2_input
        movf    INDF1, W
        andwf   sMask, W
        movwf   elH             ; nivel anterior
        call    ms_restart
cn_lp:  movf    INDF1, W
        andwf   sMask, W
        movwf   elL
        xorwf   elH, W
        IFZ
        goto    cn_t
        movf    elL, W
        movwf   elH
        IFZ
        goto    cn_t            ; bajada
        incf    rL, F
        IFZ
        incf    rH, F
cn_t:   call    o2_tick
        IFNC
        goto    cn_lp
        goto    pi_store

; --- button: pata (hiL), estado, delay, rate, variable, objetivo, dirección --
hw_op_button:
        movf    hiL, W
        movwf   dest
        LLAMA0  operand
        movf    valL, W
        movwf   ifbits          ; estado de pulsado
        LLAMA0  operand
        movf    valL, W
        movwf   loL             ; delay
        LLAMA0  operand
        movf    valL, W
        movwf   loH             ; rate
        LLAMA0  take7
        movf    valL, W
        movwf   hiL             ; variable
        LLAMA0  operand
        movf    valL, W
        movwf   hiH             ; salta si disparo == esto
        LLAMA0  take14
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
        movf    hiL, W
        LLAMA0  var_read
        call    o2_input
        clrf    flags           ; disparo
        movf    INDF1, W
        andwf   sMask, W
        IFNZ
        movlw   1
        xorwf   ifbits, W
        andlw   1
        IFNZ
        goto    bn_up
        movf    valL, F
        IFZ
        goto    bn_first
        movlw   255
        xorwf   valL, W
        IFZ
        goto    bn_save         ; delay 255: no repite
        decfsz  valL, F
        goto    bn_save
        movf    loH, W
        goto    bn_fire
bn_first:
        movf    loL, W
bn_fire:
        movwf   valL
        bsf     flags, 0
        goto    bn_save
bn_up:  clrf    valL
bn_save:
        clrf    valH
        movf    hiL, W
        movwf   vcode
        LLAMA0  var_write
        movf    flags, W
        xorwf   hiH, W
        andlw   1
        IFNZ
        goto    o2_done
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        LLAMA0  jump
        goto    o2_done

; --- sound: pata y pares (duración, nota) ------------------------------------
; Paso de la nota: (128 - n) x 63 us para tonos (1-127) y (256 - n) x 63 us para
; el ruido (128-255), que saca un bit pseudoaleatorio por paso. 0 es silencio.
; Duración en unidades de 16 ms.
hw_op_sound:
        call    o2_pin
sd_next:
        LLAMA0  operand
        movlw   16
        movwf   rL
        clrf    loL             ; loH:loL = dur x 16
        clrf    loH
        movf    valL, W
        movwf   elL
sd_mul: movf    elL, W
        addwf   loL, F
        IFC
        incf    loH, F
        decfsz  rL, F
        goto    sd_mul
        LLAMA0  operand
        movf    valL, W
        movwf   ifbits          ; nota
        LLAMA0  take1
        movf    valL, W
        movwf   hiL             ; hay más
        call    o2_ms_scale
        movf    loL, W
        iorwf   loH, W
        IFZ
        goto    sd_end
        movf    ifbits, W       ; paso = 128 - n o 256 - n
        sublw   0
        btfss   ifbits, 7
        andlw   0x7F
        movwf   elL
        ; vueltas = paso x 6,25 x k - 4 (lo que cuesta el resto del bucle)
        movwf   hiH             ; hiH:elL = paso x 2
        clrf    elH
        lslf    elL, F
        rlf     elH, F
        movf    elH, W
        movwf   valH
        movf    elL, W
        movwf   valL            ; valH:valL = paso x 2
        lslf    valL, F
        rlf     valH, F         ; x 4
        movf    elL, W
        addwf   valL, F
        movf    elH, W
        addwfc  valH, F         ; x 6
        lsrf    hiH, F
        lsrf    hiH, W
        addwf   valL, F
        IFC
        incf    valH, F         ; x 6,25
        call    o2_k
        movf    sCnt, F
        IFZ
        goto    sd_sub
sd_k:   lslf    valL, F
        rlf     valH, F
        decfsz  sCnt, F
        goto    sd_k
sd_sub: movlw   4
        subwf   valL, F
        movlw   0
        subwfb  valH, F
        IFNC
        clrf    valL
        IFNC
        clrf    valH
        movf    valL, W
        movwf   xL
        movf    valH, W
        movwf   xH              ; vueltas por paso
        movlw   0xA5
        movwf   elL             ; registro del ruido
        movwf   elH
        call    o2_output       ; FSR1 queda en su LAT todo el sonido
        IFNC
        clrf    ifbits          ; C.6 no suena
        call    ms_restart
sd_lp:  movf    xL, W
        movwf   rL
        movf    xH, W
        movwf   rH
        clrf    flags
        call    o2_delay
        movf    ifbits, F
        IFZ
        goto    sd_t            ; silencio
        btfsc   ifbits, 7
        goto    sd_noise
        movf    sMask, W
        xorwf   INDF1, F
        goto    sd_t
sd_noise:
        lsrf    elH, F
        rrf     elL, F
        IFNC
        goto    sd_n0
        movlw   0xB4
        xorwf   elH, F
        movf    sMask, W
        iorwf   INDF1, F
        goto    sd_t
sd_n0:  comf    sMask, W
        andwf   INDF1, F
sd_t:   call    o2_tick
        IFNC
        goto    sd_lp
sd_end: btfsc   hiL, 0
        goto    sd_next
        goto    o2_done

; --- pullup: WPUA, WPUB o WPUC (cola 0x68C, 0x68D, 0x68E) --------------------
hw_op_pullup:
        LLAMA0  take1
        LLAMA0  operand
        movf    loL, W
        addlw   0x80            ; 0x8C.. -> 0x20C..
        movwf   FSR1L
        movlw   2
        movwf   FSR1H
        movf    valL, W
        movwf   INDF1
        movlb   1
        bcf     OPTION_REG & 0x7F, 7
        movlb   0
        goto    o2_done

; --- sleep y nap: SLEEP con el watchdog --------------------------------------
; nap n = 16 ms x 2^n (n hasta 14). sleep n = n periodos de 2 s; sleep 0 duerme
; hasta que se quite la alimentación. El Timer1 se para mientras tanto.
hw_op_nap:
        LLAMA0  operand
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        LLAMA0  take1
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
        goto    o2_done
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
        goto    o2_done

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
        goto    o2_done
