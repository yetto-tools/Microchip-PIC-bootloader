' Slot 1: ver slots_datos_0.bas. El compilador rechaza «run 2».
#slot 1
#picaxe 20m2
    table 0,(22)
    eeprom 0,(99)
    pause 500
    readtable 0,b1
    read 0,b2
    sertxd("s1 ",#b0," ",#b1," ",#b2,13,10)
    inc b0
    pause 500
    run 0
