; El resto de las órdenes. La plataforma aporta: pin_write (pata en valL,
; acción en W), pin_read, serial_out, serial_put, serial_get, data_read,
; data_write, adc_read, pwm_start, pwm_duty, pwm_stop, set_speed, chip_reset y
; program_tasks. Todas devuelven con BSR = 0.

; --- Flash del programa ------------------------------------------------------
; valH:valL = palabra número valH:valL del programa
flash_word:
        movlw   low SLOT0
        addwf   valL, F
        movlw   high SLOT0
        addwfc  valH, F
        btfss   slot, 0
        goto    flash_abs
        movlw   low SLOTSZ
        addwf   valL, F
        movlw   high SLOTSZ
        addwfc  valH, F
; valH:valL = palabra de Flash en la dirección valH:valL
flash_abs:
        movf    valL, W
        movlb   3
        btfsc   EECON1, 1       ; la EEPROM puede estar escribiendo
        goto    $-1
        movwf   EEADRL
        movf    valH, W
        movwf   EEADRH
        bcf     EECON1, 6
        bsf     EECON1, 7
        bsf     EECON1, 0
        nop
        nop
        movf    EEDATL, W
        movwf   valL
        movf    EEDATH, W
        movwf   valH
        movlb   0
        return

; valL = byte xH:xL (módulo 512) de la table del slot. La table es una ristra de
; bits, así que se lee con el mismo lector del programa y luego se vuelve.
table_read:
        movf    pcL, W
        movwf   rL
        movf    pcH, W
        movwf   rH
        movlw   low TAB0
        movwf   adrL
        movlw   high TAB0
        movwf   adrH
        btfss   slot, 0
        goto    tr_half
        movlw   low TABSZ
        addwf   adrL, F
        movlw   high TABSZ
        addwfc  adrH, F
tr_half:
        btfss   xH, 0
        goto    tr_bit
        movlw   160
        addwf   adrL, F
        movlw   0
        addwfc  adrH, F
tr_bit: movf    xL, W           ; bit = byte * 8
        movwf   valL
        clrf    valH
        lslf    valL, F
        rlf     valH, F
        lslf    valL, F
        rlf     valH, F
        lslf    valL, F
        rlf     valH, F
        call    seek_at
        call    take8
        movf    valL, W
        movwf   flags
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        call    seek
        movf    flags, W
        movwf   valL
        return

; valH:valL -= 22
sub22:  movlw   22
        subwf   valL, F
        movlw   0
        subwfb  valH, F
        return

; W = n (desde 1) -> valH:valL = entrada n de la tabla que sigue al programa
; (retorno del gosub n o comienzo de la tarea n). Mueve la lectura.
table_entry:
        movwf   tmp
        movlw   16              ; longitud + 16 + 14 (n - 1)
        addwf   lenL, W
        movwf   valL
        movlw   0
        addwfc  lenH, W
        movwf   valH
te_mul: decf    tmp, F
        IFZ
        goto    te_go
        movlw   14
        addwf   valL, F
        movlw   0
        addwfc  valH, F
        goto    te_mul
te_go:  call    seek
        call    take14
        call    sub22
        movf    lenL, W
        subwf   valL, W
        movf    lenH, W
        subwfb  valH, W
        IFNC
        return
        movf    lenL, W
        movwf   valL
        movf    lenH, W
        movwf   valH
        return

; pc += W
skip:   movwf   tmp
        movf    pcH, W
        movwf   valH
        movf    tmp, W
        addwf   pcL, W
        movwf   valL
        IFC
        incf    valH, F
        goto    seek

; --- patas, pausas, tareas ---------------------------------------------------
op_high:
        call    operand
        movlw   1
        call    pin_write
        goto    done
op_low: call    operand
        movlw   0
        call    pin_write
        goto    done

op_pause:
        call    operand
        call    wait_fsr
        movf    valL, W
        movwi   FSR1++
        movf    valH, W
        movwi   FSR1++
        goto    done

; toggle, input, output, reverse, o suspend (111), resume (110) y restart (101) con el mismo código
op_toggle:
        call    operand
        movf    valL, W
        movwf   dest
        movlw   3
        call    take
        movf    valL, F
        IFZ
        goto    tg_pin
        movlw   4
        subwf   valL, W
        IFC
        goto    tg_task
        movf    valL, W         ; 1 input, 2 output, 3 reverse
        movwf   flags
        movf    dest, W
        movwf   valL
        movf    flags, W
        call    pin_dir
        goto    done
tg_pin: movf    dest, W
        movwf   valL
        movlw   2
        call    pin_write
        goto    done
tg_task:
        movf    valL, W
        movwf   flags
        movlw   0xF8
        andwf   dest, W
        IFNZ
        goto    done
        movf    dest, W
        call    bit_w
        movwf   ifbits
        andwf   alive, W
        IFZ
        goto    done
        movlw   7
        xorwf   flags, W
        IFNZ
        goto    tg_on
        movf    ifbits, W
        iorwf   susp, F
        goto    done
tg_on:  comf    ifbits, W
        andwf   susp, F
        movlw   5
        xorwf   flags, W
        IFNZ
        goto    done
        movf    task, W         ; restart: desde su comienzo
        movwf   flags
        movf    pcL, W
        movwf   loL
        movf    pcH, W
        movwf   loH
        movf    dest, W
        movwf   task
        call    wait_fsr
        clrw
        movwi   FSR1++
        movwi   FSR1++
        call    depth_fsr
        clrf    INDF1
        movf    task, W
        call    task_start
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        call    tpc_fsr
        movf    hiL, W
        movwi   FSR1++
        movf    hiH, W
        movwi   FSR1++
        movf    flags, W
        movwf   task
        xorwf   dest, W
        IFZ
        goto    tg_self
        movf    loL, W          ; la lectura vuelve a donde estaba
        movwf   valL
        movf    loH, W
        movwf   valH
        call    seek
        goto    done
tg_self:
        movf    hiL, W
        movwf   valL
        movf    hiH, W
        movwf   valH
        call    seek
        goto    done

; --- gosub, return, end ------------------------------------------------------
; FSR0 -> hueco número «depth» de la pila de la tarea
stack_fsr:
        swapf   task, W         ; tarea * 16
        andlw   0xF0
        movwf   tmp
        call    depth_fsr
        lslf    INDF1, W
        addwf   tmp, W
        addlw   low STACKS
        movwf   FSR0L
        movlw   high STACKS
        movwf   FSR0H
        IFC
        incf    FSR0H, F
        return

op_gosub:
        call    take8
        movf    valL, W
        movwf   dest            ; número de llamada
        call    take14
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        call    depth_fsr
        btfsc   INDF1, 3        ; 8 niveles
        goto    op_halt
        call    program_tasks   ; con tareas, 1..7 son sus comienzos
        addlw   0
        movlw   7
        IFNZ
        addwf   dest, F
        movf    dest, W
        call    table_entry
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        call    stack_fsr
        movf    loL, W
        movwi   FSR0++
        movf    loH, W
        movwi   FSR0++
        call    depth_fsr
        incf    INDF1, F
        movf    hiL, W
        movwf   valL
        movf    hiH, W
        movwf   valH
        call    jump
        goto    done

op_return:
        call    depth_fsr
        movf    INDF1, F
        IFZ
        goto    op_halt         ; return sin gosub
        decf    INDF1, F
        call    stack_fsr
        moviw   FSR0++
        movwf   valL
        moviw   FSR0++
        movwf   valH
        call    seek
        goto    done

; 01101 + 111; reset 110, disconnect 000, reconnect 001
op_end: movlw   3               ; si pc + 3 <= longitud hay subcódigo
        addwf   pcL, W
        movwf   valL
        movlw   0
        addwfc  pcH, W
        movwf   valH
        movf    valL, W
        subwf   lenL, W
        movf    valH, W
        subwfb  lenH, W
        IFNC
        goto    op_bad
        movlw   3
        call    take
        movlw   6
        xorwf   valL, W
        IFZ
        goto    end_reset
        movlw   0xFE
        andwf   valL, W
        IFZ
        goto    end_disc
        xorlw   2               ; 010 disablebod, 011 enablebod
        IFZ
        goto    op_bod
        goto    op_bad          ; end
end_disc:
        clrf    discon
        btfss   valL, 0
        incf    discon, F
        goto    done
end_reset:
        call    chip_reset
        goto    done

; --- memoria -----------------------------------------------------------------
; read, y peek si lleva la marca «RAM»
op_read:
        call    operand_x
        call    take7
        movf    valL, W
        movwf   dest
        call    take1
        btfss   valL, 0
        goto    rd_ee
        call    take1
        call    ram_fsr
        movf    INDF0, W
        goto    rd_put
rd_ee:  movf    xL, W
        call    data_read
rd_put: movwf   valL
        clrf    valH
        movf    dest, W
        call    store_w
        goto    done

op_write:
        call    operand_x       ; dirección
        call    operand         ; valor
        movf    valL, W
        movwf   loL
        call    take1
        btfss   valL, 0
        goto    wr_ee
        call    take1
        btfsc   valL, 0
        goto    wr_mark
        call    ram_fsr
        movf    loL, W
        movwf   INDF0
        goto    done
wr_mark:                        ; swap marca la 36; otra especial no está
        movlw   36
        xorwf   xL, W
        iorwf   xH, W
        IFNZ
        goto    op_halt
        goto    done
wr_ee:  movf    loL, W
        movwf   valL
        movf    xL, W
        call    data_write
        goto    done

; Registro de desplazamiento del 20M2: entra la paridad de los bits 1, 2, 4 y 15.
op_random:
        call    take7
        movf    valL, W
        movwf   dest
        call    var_read
        movf    valL, W
        iorwf   valH, W
        IFZ
        incf    valL, F
        movlw   0x16
        andwf   valL, W
        movwf   tmp
        movlw   0x80
        andwf   valH, W
        xorwf   tmp, F
        swapf   tmp, W
        xorwf   tmp, F
        lsrf    tmp, W
        lsrf    WREG, F
        xorwf   tmp, F
        lsrf    tmp, W
        xorwf   tmp, F
        lslf    valL, F
        rlf     valH, F
        btfsc   tmp, 0
        bsf     valL, 0
        movf    dest, W
        call    store_w
        goto    done

; --- ADC y PWM ---------------------------------------------------------------
op_readadc:
        call    operand
        movf    valL, W
        movwf   dest
        call    take1
        movf    valL, W
        movwf   flags
        movf    dest, W
        movwf   valL
        call    adc_read        ; pata en valL -> valH:valL
        btfsc   flags, 0
        goto    adc_put
        lsrf    valH, F
        rrf     valL, F
        lsrf    valH, F
        rrf     valL, F
adc_put:
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        call    take7
        movf    valL, W
        movwf   vcode
        movf    loL, W
        movwf   valL
        movf    loH, W
        movwf   valH
        call    var_write
        goto    done

; dest = pata, flags = periodo, hi = ciclo, loL = T2CON
op_pwmout:
        call    operand
        movf    valL, W
        movwf   dest
        call    operand
        movf    valL, W
        movwf   flags
        call    operand
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        call    take1
        call    operand
        movf    valL, W
        movwf   loL
        call    pwm_start
        goto    done

; --- look: on...goto, lookup, lookdown, readtable y setfreq ------------------
op_look:
        movlw   4
        call    take
        movf    valL, W
        movwf   ifbits          ; clase
        movlw   10              ; 0xA-0xC: hsersetup, hserin y hserout
        subwf   ifbits, W
        sublw   2
        IFC
        goto    op_hser
        call    operand
        movf    valL, W         ; clave
        movwf   hiL
        movf    valH, W
        movwf   hiH
        movlw   3
        xorwf   ifbits, W
        IFZ
        goto    op_button
        movlw   4
        xorwf   ifbits, W
        IFZ
        goto    op_servo
        movlw   6
        xorwf   ifbits, W
        IFZ
        goto    op_count
        movlw   7
        xorwf   ifbits, W
        IFZ
        goto    lk_freq
        movlw   0xE
        xorwf   ifbits, W
        IFZ
        goto    lk_table
        clrf    loL             ; índice
        clrf    loH
        clrf    flags           ; bit0: encontrado
        movf    ifbits, F
        IFNZ
        goto    lk_value
lk_goto:
        call    take14
        call    lk_index_key
        IFNZ
        goto    lk_gn
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
        bsf     flags, 0
lk_gn:  call    lk_more
        IFNZ
        goto    lk_goto
        btfss   flags, 0
        goto    done
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        call    jump
        goto    done

lk_value:
        call    take7
        movf    valL, W
        movwf   dest
lk_next:
        call    operand
        btfss   ifbits, 0       ; 0001 lookup, 0010 lookdown
        goto    lk_down
        call    lk_index_key
        IFNZ
        goto    lk_vn
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
        bsf     flags, 0
        goto    lk_vn
lk_down:
        movf    valL, W
        xorwf   hiL, W
        IFNZ
        goto    lk_vn
        movf    valH, W
        xorwf   hiH, W
        IFNZ
        goto    lk_vn
        movf    loL, W
        movwf   rL
        movf    loH, W
        movwf   rH
        bsf     flags, 0
lk_vn:  call    lk_more
        IFNZ
        goto    lk_next
        btfss   flags, 0
        goto    done
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        movf    dest, W
        call    store_w
        goto    done

; Z = 1 si el índice es la clave
lk_index_key:
        movf    loL, W
        xorwf   hiL, W
        IFNZ
        return
        movf    loH, W
        xorwf   hiH, W
        return
; avanza el índice; Z = 0 si la lista sigue
lk_more:
        incf    loL, F
        IFZ
        incf    loH, F
; Z = 0 si queda programa y el bit siguiente es 1
list_more:
        call    pc_lt_len
        IFNC
        goto    lm_read
        bsf     STATUS, 2
        return
lm_read:
        call    take1
        movf    valL, F
        return

lk_table:
        call    take1
        call    take7
        movf    valL, W
        movwf   dest
        movf    hiL, W
        movwf   xL
        movf    hiH, W
        movwf   xH
        call    table_read
        clrf    valH
        movf    dest, W
        call    store_w
        goto    done

; setfreq llega como el valor que iría a OSCCON
lk_freq:
        clrf    dest
        movlw   0x6A            ; m4
        xorwf   hiL, W
        IFZ
        goto    fq_set
        incf    dest, F
        movlw   0x72            ; m8
        xorwf   hiL, W
        IFZ
        goto    fq_set
        incf    dest, F
        movlw   0x7A            ; m16
        xorwf   hiL, W
        IFZ
        goto    fq_set
        incf    dest, F
        movlw   0xF2            ; m32
        xorwf   hiL, W
        IFNZ
        goto    op_halt
fq_set: movlw   1               ; con tareas el reloj lo gobierna el firmware
        xorwf   alive, W
        IFNZ
        goto    done
        movf    dest, W
        movwf   speed
        call    set_speed
        goto    done

; --- 11111: disabletime, enabletime, tablecopy y pwmduty ---------------------
op_extended:
        movlw   11
        call    take
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        movlw   high 0x674      ; run
        xorwf   loH, W
        IFNZ
        goto    op_halt
        movlw   low 0x674
        xorwf   loL, W
        IFZ
        goto    ex_run
        movlw   high 0x618
        xorwf   loH, W
        IFNZ
        goto    op_halt         ; las demás colas empiezan también por 0x6
        movf    loL, W
        andlw   0xFC
        xorlw   0x8C            ; 0x68C-0x68E: pullup
        IFZ
        goto    op_pullup
        movlw   low 0x618
        xorwf   loL, W
        IFZ
        goto    ex_time
        movlw   low 0x675
        xorwf   loL, W
        IFZ
        goto    ex_copy
        movlw   1
        movwf   dest
        movlw   low 0x6D3       ; B.1
        xorwf   loL, W
        IFZ
        goto    ex_duty
        movlw   10
        movwf   dest
        movlw   low 0x6DA       ; C.2
        xorwf   loL, W
        IFZ
        goto    ex_duty
        movlw   11
        movwf   dest
        movlw   low 0x6BA       ; C.3
        xorwf   loL, W
        IFZ
        goto    ex_duty
        movlw   13
        movwf   dest
        movlw   low 0x6B3       ; C.5
        xorwf   loL, W
        IFNZ
        goto    op_reg          ; escribir o leer un registro
ex_duty:
        movlw   37
        call    skip
        call    operand
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        movlw   70
        call    skip
        call    operand
        movlw   74
        call    skip
        call    pwm_duty        ; pata en dest, ciclo en hi
        goto    done

; run: variables y patas siguen; lo demás empieza de nuevo
ex_run: call    operand
        movlw   1
        andwf   valL, W
        movwf   slot
        call    int_off
        call    start_slot
        goto    done

ex_time:
        movlw   5
        call    take
        movlw   0x1E
        andwf   valL, W
        xorlw   0x18
        IFNZ
        goto    op_halt
        clrf    timeoff
        btfss   valL, 0
        incf    timeoff, F
        goto    done

ex_copy:
        call    operand_x       ; inicio
        call    operand         ; cantidad
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
cp_next:
        movf    loL, W
        iorwf   loH, W
        IFZ
        goto    done
        movlw   0xFE            ; hasta la dirección 511
        andwf   xH, W
        IFNZ
        goto    done
        call    table_read
        movf    valL, W
        movwf   tmp
        call    ram_fsr
        movf    tmp, W
        movwf   INDF0
        incf    xL, F
        IFZ
        incf    xH, F
        movlw   1
        subwf   loL, F
        movlw   0
        subwfb  loH, F
        goto    cp_next

; --- serie -------------------------------------------------------------------
; W = byte, por donde diga opin
emit:   incf    opin, W
        IFNZ
        goto    em_pin
        movf    tmp, W
        goto    serial_out
em_pin: movf    tmp, W
        goto    serial_put      ; byte en W; pata en opin, modo en omode

; un valor de la lista: su «#» dice si va en ASCII
send_value:
        call    operand
        movf    valL, W
        movwf   rL
        movf    valH, W
        movwf   rH
        call    take1
        btfsc   valL, 0
        goto    send_number
        movf    rL, W
        movwf   tmp
        goto    emit

DIGITS  EQU 0x23E0              ; 5 cifras
send_number:                    ; rH:rL en decimal
        clrf    flags           ; cifras guardadas
sn_div: movlw   10
        movwf   xL
        clrf    xH
        call    div
        movlw   low DIGITS
        addwf   flags, W
        movwf   FSR1L
        movlw   high DIGITS
        movwf   FSR1H
        movf    hiL, W
        addlw   '0'
        movwf   INDF1
        incf    flags, F
        movf    rL, W
        iorwf   rH, W
        IFNZ
        goto    sn_div
sn_out: decf    flags, F
        movlw   low DIGITS
        addwf   flags, W
        movwf   FSR1L
        movlw   high DIGITS
        movwf   FSR1H
        movf    INDF1, W
        movwf   tmp
        call    emit
        movf    flags, F
        IFNZ
        goto    sn_out
        return

; sertxd es serout por B.0 con 14 bits fijos (0x2343)
op_serout:
        movf    pcL, W
        movwf   loL
        movf    pcH, W
        movwf   loH
        call    take14
        movlw   low 0x2343
        xorwf   valL, W
        IFNZ
        goto    so_pin
        movlw   high 0x2343
        xorwf   valH, W
        IFNZ
        goto    so_pin
        movlw   0xFF
        movwf   opin
so_txd: call    list_more
        IFZ
        goto    done
        call    send_value
        goto    so_txd
so_pin: movf    loL, W
        movwf   valL
        movf    loH, W
        movwf   valH
        call    seek
        call    operand
        movf    valL, W
        movwf   opin
        call    operand
        movf    valL, W
        andlw   0x07
        movwf   omode
so_item:
        call    send_value
        call    list_more
        IFNZ
        goto    so_item
        goto    done

; serin: pata, modo, plazo, salto si vence, calificadores y variables.
; hi = plazo (0xFFFF sin límite), lo = salto, dest = calificadores,
; flags = variables, ifbits = posición, xL = byte recibido
QLIST   EQU 0x23C0
LISTMAX EQU 20

; FSR0 -> elemento W de la lista
list_fsr:
        addlw   low QLIST
        movwf   FSR0L
        movlw   high QLIST
        movwf   FSR0H
        return

; Un byte en xL. C = 0 si hay que dejar la orden (plazo vencido o descarga).
serin_byte:
        call    serial_get      ; W: 0 plazo, 1 byte en xL, 2 descarga
        addlw   -1
        IFZ
        goto    sb_ok
        IFC
        goto    sb_abort
        movf    loL, W
        movwf   valL
        movf    loH, W
        movwf   valH
        call    jump
        bcf     STATUS, 0
        return
sb_abort:
        clrf    lenL
        clrf    lenH
        bcf     STATUS, 0
        return
sb_ok:  bsf     STATUS, 0
        return

op_serin:
        call    operand
        movf    valL, W
        movwf   opin
        call    operand
        movf    valL, W
        andlw   0x07
        movwf   omode
        movlw   0xFF
        btfsc   valL, 7         ; serrxd: lee la entrada de descarga
        movwf   opin
        movwf   hiL
        movwf   hiH
        call    take1
        btfss   valL, 0
        goto    si_target
        call    operand
        movf    valL, W
        movwf   hiL
        movf    valH, W
        movwf   hiH
        andwf   hiL, W
        xorlw   0xFF
        IFZ
        goto    si_target
        movf    speed, W        ; como pause, se acorta con setfreq
        IFZ
        goto    si_target
        movwf   tmp
si_shr: lsrf    hiH, F
        rrf     hiL, F
        decfsz  tmp, F
        goto    si_shr
si_target:
        call    take14
        movf    valL, W
        movwf   loL
        movf    valH, W
        movwf   loH
        clrf    dest
        clrf    flags
        call    take1
        btfss   valL, 0
        goto    si_vars
        call    operand         ; primer calificador
        movlw   0
        call    list_fsr
        movf    valL, W
        movwf   INDF0
        incf    dest, F
        call    take14          ; posición que el 20M2 usa para sí
si_qual:
        call    list_more
        IFZ
        goto    si_qend
        call    operand
        movlw   LISTMAX
        subwf   dest, W
        IFC
        goto    si_qual
        movf    dest, W
        call    list_fsr
        movf    valL, W
        movwf   INDF0
        incf    dest, F
        goto    si_qual
si_qend:
        call    take1
        btfss   valL, 0
        goto    si_match
; los destinos se leen antes de recibir: la Flash no cabe entre dos bytes
si_vars:
        call    pc_lt_len
        IFC
        goto    si_match
        call    take8
        movf    dest, W
        addwf   flags, W
        movwf   tmp
        movlw   LISTMAX
        subwf   tmp, W
        IFC
        goto    si_vn
        movf    tmp, W
        call    list_fsr
        movf    valL, W
        movwf   INDF0
        incf    flags, F
si_vn:  call    take1
        btfsc   valL, 0
        goto    si_vars
si_match:
        clrf    ifbits          ; calificadores acertados
si_m:   movf    dest, W
        xorwf   ifbits, W
        IFZ
        goto    si_recv
        call    serin_byte
        IFNC
        goto    done
        movf    ifbits, W
        call    list_fsr
        movf    INDF0, W
        xorwf   xL, W
        IFNZ
        goto    si_miss
        incf    ifbits, F
        goto    si_m
si_miss:
        clrf    ifbits
        movlw   0
        call    list_fsr
        movf    INDF0, W
        xorwf   xL, W
        IFZ
        incf    ifbits, F
        goto    si_m
si_recv:
        clrf    ifbits          ; variable en curso
si_r:   movf    flags, W
        xorwf   ifbits, W
        IFZ
        goto    done
        movf    ifbits, W
        addwf   dest, W
        call    list_fsr
        movf    INDF0, W
        movwf   vcode
        call    serin_byte
        IFNC
        goto    done
        btfsc   vcode, 7        ; «#»: cifras ASCII
        goto    si_number
        movf    xL, W
        movwf   valL
        clrf    valH
        goto    si_store
si_number:
        clrf    rL
        clrf    rH
si_skip:
        call    is_digit
        IFC
        goto    si_digit
        call    serin_byte
        IFNC
        goto    done
        goto    si_skip
si_digit:
        movwf   tmp             ; cifra
        lslf    rL, F           ; x2
        rlf     rH, F
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
        lslf    rL, F           ; x8
        rlf     rH, F
        lslf    rL, F
        rlf     rH, F
        movf    valL, W         ; x10
        addwf   rL, F
        movf    valH, W
        addwfc  rH, F
        movf    tmp, W
        addwf   rL, F
        movlw   0
        addwfc  rH, F
        call    serin_byte
        IFNC
        goto    done
        call    is_digit
        IFC
        goto    si_digit
        movf    rL, W
        movwf   valL
        movf    rH, W
        movwf   valH
si_store:
        bcf     vcode, 7
        call    var_write
        incf    ifbits, F
        goto    si_r

; C = 1 y W = cifra si xL es '0'..'9'
is_digit:
        movlw   '0'
        subwf   xL, W
        IFNC
        return
        sublw   9               ; C = 1 si la cifra es <= 9
        sublw   9               ; y W vuelve a ser la cifra
        movwf   tmp
        movlw   '0'
        subwf   xL, W
        sublw   9
        movf    tmp, W
        return
