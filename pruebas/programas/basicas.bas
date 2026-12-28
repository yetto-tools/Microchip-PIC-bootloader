' high, low, toggle (leidos de vuelta con pinX.n), goto, gosub, return y stop.
' Se ejecuta una sola vez: la palabra MAL no debe salir nunca.
' Quitar el potenciometro de B.6 y no pulsar nada: las patas pasan a salida.
pause 3000
    sertxd("B.1 ")
    high B.1
    b0 = pinB.1
    sertxd(#b0)
    low B.1
    b0 = pinB.1
    sertxd(#b0)
    toggle B.1
    b0 = pinB.1
    sertxd(#b0)
    toggle B.1
    b0 = pinB.1
    sertxd(#b0)
    low B.1
    sertxd(13,10)
    sertxd("B.2 ")
    high B.2
    b0 = pinB.2
    sertxd(#b0)
    low B.2
    b0 = pinB.2
    sertxd(#b0)
    toggle B.2
    b0 = pinB.2
    sertxd(#b0)
    toggle B.2
    b0 = pinB.2
    sertxd(#b0)
    low B.2
    sertxd(13,10)
    sertxd("B.3 ")
    high B.3
    b0 = pinB.3
    sertxd(#b0)
    low B.3
    b0 = pinB.3
    sertxd(#b0)
    toggle B.3
    b0 = pinB.3
    sertxd(#b0)
    toggle B.3
    b0 = pinB.3
    sertxd(#b0)
    low B.3
    sertxd(13,10)
    sertxd("B.4 ")
    high B.4
    b0 = pinB.4
    sertxd(#b0)
    low B.4
    b0 = pinB.4
    sertxd(#b0)
    toggle B.4
    b0 = pinB.4
    sertxd(#b0)
    toggle B.4
    b0 = pinB.4
    sertxd(#b0)
    low B.4
    sertxd(13,10)
    sertxd("B.5 ")
    high B.5
    b0 = pinB.5
    sertxd(#b0)
    low B.5
    b0 = pinB.5
    sertxd(#b0)
    toggle B.5
    b0 = pinB.5
    sertxd(#b0)
    toggle B.5
    b0 = pinB.5
    sertxd(#b0)
    low B.5
    sertxd(13,10)
    sertxd("B.7 ")
    high B.7
    b0 = pinB.7
    sertxd(#b0)
    low B.7
    b0 = pinB.7
    sertxd(#b0)
    toggle B.7
    b0 = pinB.7
    sertxd(#b0)
    toggle B.7
    b0 = pinB.7
    sertxd(#b0)
    low B.7
    sertxd(13,10)
    sertxd("C.1 ")
    high C.1
    b0 = pinC.1
    sertxd(#b0)
    low C.1
    b0 = pinC.1
    sertxd(#b0)
    toggle C.1
    b0 = pinC.1
    sertxd(#b0)
    toggle C.1
    b0 = pinC.1
    sertxd(#b0)
    low C.1
    sertxd(13,10)
    sertxd("C.2 ")
    high C.2
    b0 = pinC.2
    sertxd(#b0)
    low C.2
    b0 = pinC.2
    sertxd(#b0)
    toggle C.2
    b0 = pinC.2
    sertxd(#b0)
    toggle C.2
    b0 = pinC.2
    sertxd(#b0)
    low C.2
    sertxd(13,10)
    sertxd("C.3 ")
    high C.3
    b0 = pinC.3
    sertxd(#b0)
    low C.3
    b0 = pinC.3
    sertxd(#b0)
    toggle C.3
    b0 = pinC.3
    sertxd(#b0)
    toggle C.3
    b0 = pinC.3
    sertxd(#b0)
    low C.3
    sertxd(13,10)
    sertxd("C.4 ")
    high C.4
    b0 = pinC.4
    sertxd(#b0)
    low C.4
    b0 = pinC.4
    sertxd(#b0)
    toggle C.4
    b0 = pinC.4
    sertxd(#b0)
    toggle C.4
    b0 = pinC.4
    sertxd(#b0)
    low C.4
    sertxd(13,10)
    sertxd("C.5 ")
    high C.5
    b0 = pinC.5
    sertxd(#b0)
    low C.5
    b0 = pinC.5
    sertxd(#b0)
    toggle C.5
    b0 = pinC.5
    sertxd(#b0)
    toggle C.5
    b0 = pinC.5
    sertxd(#b0)
    low C.5
    sertxd(13,10)
    sertxd("C.7 ")
    high C.7
    b0 = pinC.7
    sertxd(#b0)
    low C.7
    b0 = pinC.7
    sertxd(#b0)
    toggle C.7
    b0 = pinC.7
    sertxd(#b0)
    toggle C.7
    b0 = pinC.7
    sertxd(#b0)
    low C.7
    sertxd(13,10)
    goto adelante
    sertxd("MAL")
atras:
    sertxd("2")
    goto sigue
adelante:
    sertxd("1")
    goto atras
sigue:
    gosub uno
    gosub dos
    gosub uno
    sertxd("z",13,10)
    high B.2
    sertxd("stop",13,10)
    stop
    sertxd("MAL",13,10)
uno:
    sertxd("a")
    gosub dos
    sertxd("b")
    return
dos:
    sertxd("c")
    return
