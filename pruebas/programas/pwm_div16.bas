' PWM con pwmdiv16, periodo 255: 4096 us a 4 MHz (244 Hz).
' En alto: B.1 (pata 17) 940 us, C.2 (pata 8) 800, C.3 (pata 7) 2000, C.5 (pata 5) 3200.
    pwmout pwmdiv16,B.1,255,235
    pwmout pwmdiv16,C.2,255,200
    pwmout pwmdiv16,C.3,255,500
    pwmout pwmdiv16,C.5,255,800
main:
    pause 1000
    goto main
