' Potenciómetro en B.6 (pata 12), LED con 330 Ω en B.1 (pata 17).
' El potenciómetro controla el brillo. Por sertxd: lectura de 10 y de 8 bits.
    pwmout B.1,255,0
main:
    readadc10 B.6,w1
    readadc B.6,b0
    pwmduty B.1,w1
    sertxd(#w1," ",#b0,13,10)
    pause 500
    goto main
