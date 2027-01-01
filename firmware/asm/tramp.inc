; El intérprete está en la página 0 y la plataforma en la 1: desde la 0 se entra
; por estos saltos cortos, y desde la 1 se vuelve con FAR0.
FAR0    MACRO   destino
        movlp   0
        call    destino
        movlp   8
        ENDM

PSECT code
pin_write:
        movlp   8
        call    (hw_pin_write) & 0x7FF
        movlp   0
        return
pin_read:
        movlp   8
        call    (hw_pin_read) & 0x7FF
        movlp   0
        return
serial_out:
        movlp   8
        call    (hw_serial_out) & 0x7FF
        movlp   0
        return
serial_put:
        movlp   8
        call    (hw_serial_put) & 0x7FF
        movlp   0
        return
serial_get:
        movlp   8
        call    (hw_serial_get) & 0x7FF
        movlp   0
        return
data_read:
        movlp   8
        call    (hw_data_read) & 0x7FF
        movlp   0
        return
data_write:
        movlp   8
        call    (hw_data_write) & 0x7FF
        movlp   0
        return
adc_read:
        movlp   8
        call    (hw_adc_read) & 0x7FF
        movlp   0
        return
pwm_start:
        movlp   8
        call    (hw_pwm_start) & 0x7FF
        movlp   0
        return
pwm_duty:
        movlp   8
        call    (hw_pwm_duty) & 0x7FF
        movlp   0
        return
pwm_stop:
        movlp   8
        call    (hw_pwm_stop) & 0x7FF
        movlp   0
        return
set_speed:
        movlp   8
        call    (hw_set_speed) & 0x7FF
        movlp   0
        return
chip_reset:
        movlp   8
        call    (hw_chip_reset) & 0x7FF
        movlp   0
        return
pin_dir:
        movlp   8
        call    (hw_pin_dir) & 0x7FF
        movlp   0
        return
port_read:
        movlp   8
        call    (hw_port_read) & 0x7FF
        movlp   0
        return
port_write:
        movlp   8
        call    (hw_port_write) & 0x7FF
        movlp   0
        return
op_pulsout:
        movlp   8
        goto    (hw_op_pulsout) & 0x7FF
op_pulsin:
        movlp   8
        goto    (hw_op_pulsin) & 0x7FF
op_count:
        movlp   8
        goto    (hw_op_count) & 0x7FF
op_button:
        movlp   8
        goto    (hw_op_button) & 0x7FF
op_sound:
        movlp   8
        goto    (hw_op_sound) & 0x7FF
op_pullup:
        movlp   8
        goto    (hw_op_pullup) & 0x7FF
op_nap:
        PAGESEL (hw_op_nap)
        goto    (hw_op_nap) & 0x7FF
op_bod:
        PAGESEL (hw_op_bod)
        goto    (hw_op_bod) & 0x7FF
op_servo:
        movlp   8
        goto    (hw_op_servo) & 0x7FF
op_setint:
        movlp   8
        goto    (hw_op_setint) & 0x7FF
int_off:
        movlp   8
        call    (it_off) & 0x7FF
        movlp   0
        return
op_hser:
        movlp   8
        goto    (hw_op_hser) & 0x7FF
adcsetup:
        PAGESEL (an_adcsetup)
        call    (an_adcsetup) & 0x7FF
        movlp   0
        return
op_reg: PAGESEL (an_reg)
        goto    (an_reg) & 0x7FF
op_tune:
        PAGESEL (hw_op_tune)
        goto    (hw_op_tune) & 0x7FF

platform:
        movlp   8
        goto    (hw_main) & 0x7FF
