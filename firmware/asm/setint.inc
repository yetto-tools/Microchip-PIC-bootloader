; setint: si (pinsC & máscara) es igual (o distinto, con «not») al valor, llama a
; la rutina «interrupt:» como un gosub. Se mira entre órdenes y durante las
; pausas, y la pausa se corta, como en el 20M2. La dirección de la rutina son los
; 16 bits que siguen al programa: «11» y la posición + 22.

PSECT udata_bank9
it_mask:  DS 1                  ; 0 = desarmada
it_val:   DS 1                  ; ya filtrado por la máscara
it_not:   DS 1
it_depth: DS 1                  ; 0, o la profundidad de pila dentro de la rutina
it_task:  DS 1

PSECT code1
it_off: movlb   9
        clrf    it_mask
        clrf    it_depth
        movlb   0
        return

hw_op_setint:
        LLAMA0  operand         ; entrada
        movf    valL, W
        movwf   xL
        LLAMA0  operand         ; máscara
        movf    valL, W
        movwf   xH
        LLAMA0  take1           ; 1 = not
        movlb   9
        movf    valL, W
        movwf   it_not
        movf    xH, W
        movwf   it_mask
        andwf   xL, W
        movwf   it_val
        call    it_inside       ; fuera de la rutina se olvida la anterior
        IFNC
        clrf    it_depth
        movlb   0
        goto    o2_done

; C = 1 si la tarea actual sigue dentro de la rutina. Entra y sale en banco 9.
it_inside:
        movf    it_depth, F
        IFZ
        goto    ii_no
        movlb   0
        movf    task, W
        movlb   9
        xorwf   it_task, W
        IFNZ
        goto    ii_yes          ; otra tarea: la rutina no ha vuelto
        movlb   0
        LLAMA0  depth_fsr
        movlb   9
        movf    it_depth, W
        subwf   INDF1, W        ; C = 1 si profundidad >= la de la rutina
        return
ii_yes: bsf     STATUS, 0
        return
ii_no:  bcf     STATUS, 0
        return

; en cada vuelta del bucle principal
it_check:
        movlb   9
        movf    it_mask, F
        IFZ
        goto    ic_end
        call    it_inside
        IFC
        goto    ic_end
        clrf    it_depth
        movlb   0
        movf    lenL, W
        iorwf   lenH, W
        IFZ
        return                  ; programa terminado
        movlw   1               ; pinsC
        movwf   vcode
        call    hw_port_read
        movlb   9
        andwf   it_mask, W
        xorwf   it_val, W
        movlw   0
        IFZ
        movlw   1               ; 1 = coincide
        xorwf   it_not, W
        andlw   1
        IFZ
        goto    ic_end
        movlb   0
        LLAMA0  depth_fsr
        btfsc   INDF1, 3        ; 8 niveles
        return
        movf    INDF1, W
        addlw   1
        movlb   9
        movwf   it_depth
        clrf    it_mask         ; hay que volver a armarla
        movlb   0
        movf    task, W
        movlb   9
        movwf   it_task
        movlb   0
        LLAMA0  stack_fsr       ; como un gosub: vuelve a la orden siguiente
        movf    pcL, W
        movwi   FSR0++
        movf    pcH, W
        movwi   FSR0++
        LLAMA0  depth_fsr
        incf    INDF1, F
        lslf    task, W         ; corta la pausa de esta tarea
        addlw   low twait
        movwf   FSR1L
        clrf    FSR1H
        clrf    INDF1
        incf    FSR1L, F
        clrf    INDF1
        movf    lenL, W
        movwf   valL
        movf    lenH, W
        movwf   valH
        LLAMA0  seek
        movlw   16
        LLAMA0  take
        movlw   0x3F
        andwf   valH, F
        LLAMA0  jump
        return
ic_end: movlb   0
        return
