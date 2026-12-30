' Con slots_datos_1.bas: qué comparten los dos slots. Grabar primero este.
#picaxe 20m2
    table 0,(11)
    eeprom 0,(77)
    pause 2000
    readtable 0,b1
    read 0,b2
    sertxd("s0 ",#b0," ",#b1," ",#b2,13,10)
    inc b0
    pause 500
    run 1
