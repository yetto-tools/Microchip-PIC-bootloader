' Como analogicas.bas pero sin pausa: el brillo sigue al potenciometro al instante.
    pwmout B.1,255,0
main:
    readadc10 B.6,w1
    pwmduty B.1,w1
    goto main
