' on...goto, on...gosub, branch y exit. Cada caso deja una marca por sertxd.
pause 3000
main:
    for b0 = 0 to 3                 ' el 3 está fuera de la lista
        on b0 goto cero,uno,dos
        sertxd("x")
        goto sigue1
cero:   sertxd("a")
        goto sigue1
uno:    sertxd("b")
        goto sigue1
dos:    sertxd("c")
sigue1:
    next b0
    sertxd(" ")
    for b0 = 0 to 2
        on b0 gosub subA,subB
        sertxd(".")
    next b0
    sertxd(" ")
    for b0 = 0 to 2
        branch b0,(ramaP,ramaQ)
        sertxd("-")
        goto sigue2
ramaP:  sertxd("P")
        goto sigue2
ramaQ:  sertxd("Q")
sigue2:
    next b0
    sertxd(" ")
    for b0 = 1 to 10
        if b0 = 4 then exit
        sertxd(#b0)
    next b0
    sertxd(" ",#b0," ")
    b1 = 0
    do
        inc b1
        if b1 = 5 then exit
    loop
    sertxd(#b1," ")
    for b2 = 1 to 3                 ' exit solo sale del ciclo de dentro
        for b3 = 1 to 5
            if b3 = 3 then exit
            sertxd("n")
        next b3
        sertxd("m")
    next b2
    sertxd(13,10)
    pause 1000
    goto main

subA:
    sertxd("A")
    return
subB:
    sertxd("B")
    return
