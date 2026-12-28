' Pulsador a 0V en C.6 (pata 4) con 10 kΩ a V+. Sin pulsar: B.3 encendido.
' Pulsado: B.2 encendido. Por sertxd salen las pulsaciones contadas.
    b1 = 0
main:
    if pinC.6 = 0 then
        high B.2
        low B.3
        if b1 = 0 then
            inc b0
            sertxd("pulsado ",#b0,13,10)
            b1 = 1
        endif
    else
        low B.2
        high B.3
        b1 = 0
    endif
    pause 20
    goto main
