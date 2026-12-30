' Senal de servo en B.1: anchura y periodo, y que la altera.
#picaxe 20m2
    pause 2000
    servo B.1,75
    pause 1000
    servopos B.1,150
    pause 1000
    servopos B.1,225
    pause 1000
    servopos B.1,10
    pause 500
    servopos B.1,255
    pause 500
    servopos B.1,100
    for b1 = 1 to 100          ' salida serie continua
        sertxd("xxxxxxxx")
    next b1
    pause 500
    servo B.2,200              ' un segundo servo: cambia el reparto?
    pause 1000
    servo B.0,200
    pause 1000
    setfreq m16
    pause 2000
    setfreq m32
    pause 4000
    setfreq m4
    pause 500
    low B.1                    ' detiene el servo?
    pause 1000
    sertxd("fin",13,10)
