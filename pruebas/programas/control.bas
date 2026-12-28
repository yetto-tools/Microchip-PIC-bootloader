' //, inc, dec, comparaciones, and/or, for con step, do...loop y end.
' Se ejecuta una sola vez: la palabra MAL no debe salir nunca.
pause 3000
    b0 = 17 // 5
    w1 = 50000 // 300
    sertxd(#b0," ",#w1," ")
    b0 = 255
    inc b0
    sertxd(#b0," ")
    dec b0
    sertxd(#b0," ")
    w1 = 0
    dec w1
    sertxd(#w1," ")
    inc w1
    sertxd(#w1,13,10)

    for b1 = 0 to 2                 ' comparaciones con 4, 5 y 6 contra 5
        b0 = b1 + 4
        if b0 = 5 then
            sertxd("a")
        endif
        if b0 <> 5 then
            sertxd("b")
        endif
        if b0 != 5 then
            sertxd("c")
        endif
        if b0 < 5 then
            sertxd("d")
        endif
        if b0 > 5 then
            sertxd("e")
        endif
        if b0 <= 5 then
            sertxd("f")
        endif
        if b0 >= 5 then
            sertxd("g")
        endif
        sertxd(" ")
    next b1
    w1 = 40000
    if w1 > 100 then
        sertxd("W")
    endif
    b0 = 5
    b2 = 9
    if b0 = 5 and b2 = 9 then
        sertxd("1")
    endif
    if b0 = 5 and b2 = 0 then
        sertxd("2")
    endif
    if b0 = 0 or b2 = 9 then
        sertxd("3")
    endif
    if b0 = 0 or b2 = 0 then
        sertxd("4")
    endif
    if b0 = 0 and b2 = 0 or b2 = 9 then    ' orden de evaluacion
        sertxd("5")
    endif
    if b0 = 5 or b2 = 0 and b0 = 0 then
        sertxd("6")
    endif
    sertxd(13,10)

    for b1 = 0 to 10 step 3
        sertxd(#b1,".")
    next b1
    sertxd(#b1," ")
    for b1 = 10 to 1 step -4
        sertxd(#b1,".")
    next b1
    sertxd(#b1," ")
    for b1 = 5 to 1                 ' limite menor y sin step
        sertxd(#b1,".")
    next b1
    sertxd(" ")
    b2 = 0
    for b1 = 250 to 255 step 10     ' desborda el byte
        inc b2
        if b2 = 5 then exit
    next b1
    sertxd(#b1,".",#b2,13,10)

    b0 = 0
    do while b0 < 3
        inc b0
    loop
    sertxd(#b0," ")
    do until b0 = 6
        inc b0
    loop
    sertxd(#b0," ")
    do
        inc b0
    loop while b0 < 9
    sertxd(#b0," ")
    do
        dec b0
    loop until b0 = 2
    sertxd(#b0," ")
    do while b0 > 100               ' no entra
        sertxd("MAL")
    loop
    do
        sertxd("u")                 ' entra una vez
    loop until b0 = 2
    sertxd(13,10)
    end
    sertxd("MAL",13,10)
