' reset, variables de bit, negación, not, bcdtoascii, bintoascii y time.
' El contador de la EEPROM hace que solo haya dos reset.
eeprom 50,(0)
pause 3000
    read 50,b20
    inc b20
    write 50,b20
    sertxd("R",#b20," ",#b0," ",#w5," ",#pinB.2,13,10)
    if b20 < 3 then
        high B.2                    ' para ver si reset lo suelta
        b0 = 77
        w5 = 1234
        pause 500
        reset
    endif
main:
    w0 = 0
    w1 = 0
    bit0 = 1
    bit9 = 1
    bit16 = 1
    bit31 = 1
    sertxd(#w0," ",#b2," ",#b3," ")
    b1 = bit9
    sertxd(#b1,13,10)
    w1 = 5
    w0 = -w1
    b4 = 200
    b5 = -b4 + 2
    w3 = not w1
    sertxd(#w0," ",#b5," ",#w3," ")
    b6 = 234
    bcdtoascii b6,b7,b8
    sertxd(#b7," ",#b8," ")
    bintoascii b6,b7,b8,b9
    sertxd(#b7," ",#b8," ",#b9,13,10)
    time = 100
    pause 3000
    w2 = time
    sertxd(#w2," ")
    disabletime
    pause 2000
    w2 = time
    sertxd(#w2," ")
    enabletime
    pause 3000
    w2 = time
    sertxd(#w2,13,10)
    pause 1000
    goto main
