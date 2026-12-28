' PWM con pwmdiv4, periodo 255: 1024 us a 4 MHz (977 Hz).
' En alto: B.1 (pata 17) 235 us, C.2 (pata 8) 200, C.3 (pata 7) 500, C.5 (pata 5) 800.
    pwmout pwmdiv4,B.1,255,235
    pwmout pwmdiv4,C.2,255,200
    pwmout pwmdiv4,C.3,255,500
    pwmout pwmdiv4,C.5,255,800
main:
    pause 1000
    goto main
