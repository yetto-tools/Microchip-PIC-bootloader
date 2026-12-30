' Por qué el 20M2 lee 0 en B.1 donde el PIC lee 1. Cada caso repite una parte de
' pines.bas, lee la pata enseguida y 50 ms después. La sonda del analizador en
' B.1 dice además si la pata está de verdad en alto.
#picaxe 20m2
    pause 2000
    ' 1: high, input, output sin nada antes
    let dirsB = 0
    let pinsB = 0
    high B.1
    input B.1
    output B.1
    b1 = pinB.1
    pause 50
    b2 = pinB.1
    sertxd("1 ",#b1," ",#b2,13,10)
    pause 200
    ' 2: la seccion c de pines.bas entera
    let dirsB = 0
    let pinsB = %00000100
    output B.2
    let pinsB = 0
    high B.1
    input B.1
    output B.1
    b1 = pinB.1
    pause 50
    b2 = pinB.1
    sertxd("2 ",#b1," ",#b2,13,10)
    pause 200
    ' 3: como el 2, sin las ordenes sobre B.2
    let dirsB = 0
    let pinsB = 0
    high B.1
    input B.1
    output B.1
    b1 = pinB.1
    pause 50
    b2 = pinB.1
    sertxd("3 ",#b1," ",#b2,13,10)
    low B.1
    pause 200
    ' 4: seccion d: pinsB dos veces seguidas
    let pinsB = 0
    let dirsB = %10101110
    let pinsB = 255
    b1 = pinB.1
    let pinsB = %00100010
    b2 = pinB.1
    pause 50
    b3 = pinB.1
    sertxd("4 ",#b1," ",#b2," ",#b3,13,10)
    pause 200
    ' 5: solo B.1 en dirsB
    let pinsB = 0
    let dirsB = %00000010
    let pinsB = %00000010
    b1 = pinB.1
    pause 50
    b2 = pinB.1
    sertxd("5 ",#b1," ",#b2,13,10)
    pause 200
    ' 6: 5 veces high y leer, para ver si la lectura varia
    let dirsB = 0
    sertxd("6 ")
    for b3 = 1 to 5
        low B.1
        high B.1
        b1 = pinB.1
        sertxd(#b1)
        pause 20
    next b3
    sertxd(13,10,"fin",13,10)
