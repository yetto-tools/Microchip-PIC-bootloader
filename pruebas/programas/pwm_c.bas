' PWM en C.2 (pata 8), C.3 (pata 7) y C.5 (pata 5), periodo 255 (256 us a 4 MHz).
' Cada pata con un ciclo distinto: en alto 50, 125 y 200 us.
    pwmout C.2,255,200
    pwmout C.3,255,500
    pwmout C.5,255,800
main:
    pause 1000
    goto main
