' Muestras de random para deducir su regla: semillas de un solo bit,
' algunas sueltas, una secuencia y la versión de un byte.
pause 3000
main:
    w1 = 1
    for b6 = 0 to 15
        w0 = w1
        random w0
        sertxd(#w0," ")
        w1 = w1 * 2
    next b6
    sertxd(13,10)
    w0 = 0
    random w0
    sertxd(#w0," ")
    w0 = 3
    random w0
    sertxd(#w0," ")
    w0 = 12345
    random w0
    sertxd(#w0," ")
    w0 = 65535
    random w0
    sertxd(#w0,13,10)
    w0 = 0
    for b6 = 1 to 12
        random w0
        sertxd(#w0," ")
    next b6
    sertxd(13,10)
    b4 = 1
    b5 = 0
    random b4
    sertxd(#b4," ",#b5," ")
    b4 = 200
    random b4
    sertxd(#b4," ")
    random b4
    sertxd(#b4,13,10)
    pause 1000
    goto main
