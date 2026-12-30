' pulsin y count en C.1 (unida al punto A: el PC genera los pulsos) y button.
' Lo maneja pruebas/medir_entrada.ps1: a cada «?» envía algo.
#picaxe 20m2
    disconnect
    pause 2000
    sertxd("?1",13,10)
    pulsin C.1,1,w1          ' un byte 00 a 4800: alto 1875 us
    sertxd("1 ",#w1,13,10)
    pause 500
    sertxd("?2",13,10)
    pulsin C.1,1,w1          ' un byte FF: alto 208 us
    sertxd("2 ",#w1,13,10)
    pause 500
    sertxd("?3",13,10)
    pulsin C.1,0,w1          ' dos 00 seguidos: bajo 208 us
    sertxd("3 ",#w1,13,10)
    pause 500
    sertxd("?4",13,10)
    pulsin C.1,1,w1          ' un 00 a 600 baudios: alto 15000 us
    sertxd("4 ",#w1,13,10)
    pause 500
    w1 = 99
    sertxd("5",13,10)
    pulsin C.1,1,w1          ' nada: cuanto tarda y que deja
    sertxd("5 ",#w1,13,10)
    sertxd("?6",13,10)
    count C.1,2000,w2        ' 10 bytes sueltos
    sertxd("6 ",#w2,13,10)
    pause 500
    w2 = 99
    count C.1,100,w2
    sertxd("7 ",#w2,13,10)

    ' button sobre B.3, que es salida: la pata hace de pulsador
    high B.3
    b2 = 0
    sertxd("8 ")
    for b3 = 1 to 30
        b4 = 0
        button B.3,1,5,3,b2,1,pulsado8
        goto sigue8
pulsado8:    b4 = 1
sigue8:    sertxd(#b4)
    next b3
    sertxd(" ",#b2,13,10)
    low B.3
    button B.3,1,5,3,b2,1,pulsado9
    b4 = 0
    goto sigue9
pulsado9: b4 = 1
sigue9: sertxd("9 ",#b4," ",#b2,13,10)
    high B.3
    b2 = 0
    sertxd("A ")
    for b3 = 1 to 12
        b4 = 0
        button B.3,1,0,3,b2,1,pulsadoA
        goto sigueA
pulsadoA:    b4 = 1
sigueA:    sertxd(#b4)
    next b3
    sertxd(" ",#b2,13,10)
    b2 = 0
    sertxd("B ")
    for b3 = 1 to 12
        b4 = 0
        button B.3,1,255,3,b2,1,pulsadoB
        goto sigueB
pulsadoB:    b4 = 1
sigueB:    sertxd(#b4)
    next b3
    sertxd(" ",#b2,13,10)
    b2 = 0
    sertxd("C ")
    for b3 = 1 to 12
        b4 = 0
        button B.3,1,2,0,b2,1,pulsadoC
        goto sigueC
pulsadoC:    b4 = 1
sigueC:    sertxd(#b4)
    next b3
    sertxd(" ",#b2,13,10)
    b2 = 0
    sertxd("D ")
    for b3 = 1 to 8
        b4 = 0
        button B.3,0,3,2,b2,0,pulsadoD     ' activo en bajo y salta si NO esta pulsado
        goto sigueD
pulsadoD:    b4 = 1
sigueD:    sertxd(#b4)
    next b3
    sertxd(" ",#b2,13,10)
    low B.3
    reconnect
    end
