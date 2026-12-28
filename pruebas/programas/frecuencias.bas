' setfreq y time: cuántos pasos da time durante una pause en cada frecuencia.
' Según el manual: "m4 4", "m8 2", "m16 4", "m32 8".
#picaxe 20m2

main:
    pause 3000

    setfreq m4
    gosub sincroniza
    pause 4500
    w2 = time - w1
    sertxd("m4 ", #w2, 13, 10)

    setfreq m8
    gosub sincroniza
    pause 10000
    w2 = time - w1
    setfreq m4
    sertxd("m8 ", #w2, 13, 10)

    setfreq m16
    gosub sincroniza
    pause 18000
    w2 = time - w1
    setfreq m4
    sertxd("m16 ", #w2, 13, 10)

    setfreq m32
    gosub sincroniza
    pause 34000
    w2 = time - w1
    setfreq m4
    sertxd("m32 ", #w2, 13, 10)
    goto main

' Espera a que time cambie, para medir siempre desde el mismo punto.
sincroniza:
    w1 = time
cambia:
    if time = w1 then goto cambia
    w1 = time
    return
