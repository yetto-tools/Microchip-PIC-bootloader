    pause 3000
main:
    for b0 = 1 to 6
        toggle B.2
        sertxd("sube ",#b0,13,10)
        pause 200
    next b0
    for b1 = 10 to 1 step -1
        toggle B.3
        sertxd("baja ",#b1,13,10)
        pause 100
    next b1
    sertxd("fin ",#b0," ",#b1,13,10)
    pause 1000
    goto main
