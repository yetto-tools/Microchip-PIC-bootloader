' table, readtable (byte, varias variables, word) y tablecopy.
table 0,("Hola")
table 100,(7,8,9)
table 255,(11,12)                   ' cruza las dos mitades de la tabla
table 300,(200)
table 511,(99)
pause 3000
main:
    for w0 = 0 to 3
        readtable w0,b2
        sertxd(b2)
    next w0
    readtable 100,b0,b1,b2
    sertxd(" ",#b0," ",#b1," ",#b2)
    readtable 255,word w1
    sertxd(" ",#w1)
    readtable 300,b0
    readtable 511,b1
    readtable 50,b2
    sertxd(" ",#b0," ",#b1," ",#b2)
    b3 = 55
    readtable 512,b3                ' fuera de la tabla
    sertxd(" ",#b3,13,10)
    tablecopy 0,4
    sertxd(b0,b1,b2,b3)
    b0 = 44
    tablecopy 510,5                 ' se corta en 511
    peek 510,b1,b2
    sertxd(" ",#b1," ",#b2," ",#b0,13,10)
    pause 1000
    goto main
