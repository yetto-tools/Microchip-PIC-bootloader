' Puerto serie por hardware en bucle: C.0 (hserout) unida a B.6 (hserin).
#picaxe 20m2
    pause 3000
    b1 = 7
    hserin b1                   ' sin hsersetup
    sertxd("a ",#b1,13,10)
    hsersetup B9600_4,%000
    pause 100
    b1 = 7
    hserin b1                   ' nada recibido: se conserva?
    w2 = 999
    hserin w2
    sertxd("b ",#b1," ",#w2,13,10)
    hserout 0,("A")
    pause 20
    hserin b1
    b2 = 7
    hserin b2
    sertxd("c ",#b1," ",#b2,13,10)
    hserout 0,("BC")
    pause 20
    w2 = 999
    hserin w2                   ' una palabra con dos bytes esperando
    b1 = 7
    hserin b1
    sertxd("d ",#w2," ",#b1,13,10)
    hserout 0,("D")
    pause 20
    w2 = 999
    hserin w2                   ' una palabra con un solo byte
    sertxd("e ",#w2,13,10)
    hserout 0,("EFGHIJ")        ' mas de lo que cabe
    pause 20
    b1 = 0
    b2 = 0
    b3 = 0
    b4 = 0
    hserin b1
    hserin b2
    hserin b3
    hserin b4
    sertxd("f ",#b1," ",#b2," ",#b3," ",#b4,13,10)
    hserout 0,("K")
    pause 20
    b1 = 0
    hserin b1                   ' sigue recibiendo tras desbordarse?
    sertxd("g ",#b1,13,10)
    w1 = 1234
    hserout 0,(#w1)
    pause 20
    b1 = 0
    b2 = 0
    hserin b1
    hserin b2
    sertxd("h ",#b1," ",#b2,13,10)
    hserin b1
    hserin b1
    hsersetup B9600_4,%010      ' salida invertida: el propio receptor no la entiende
    pause 100
    hserin b1
    b1 = 7
    hserout 0,("L")
    pause 20
    hserin b1
    sertxd("i ",#b1,13,10)
    hsersetup off
    b1 = 7
    hserout 0,("M")
    pause 20
    hserin b1
    sertxd("j ",#b1,13,10)
