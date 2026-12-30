' inc, dec, swap, negativos, not, bit0..bit31, bintoascii y bcdtoascii.
#picaxe 20m2
    pause 500
main:
    b0 = 255
    inc b0
    b1 = 0
    dec b1
    w2 = 65535
    inc w2
    w3 = 0
    dec w3
    sertxd(#b0," ",#b1," ",#w2," ",#w3,13,10)
    w0 = 0
    bit0 = 1
    bit7 = 1
    bit15 = 1
    b4 = 0
    sertxd(#w0," ",#b4," ",#bit7," ",#bit8,13,10)
    w6 = 1234
    bintoascii w6,b5,b6,b7,b8,b9
    sertxd(b5,b6,b7,b8,b9," ")
    b14 = $59
    bcdtoascii b14,b5,b6
    sertxd(b5,b6,13,10)
    w1 = not 1
    w2 = -5 + 8
    b6 = 7
    b7 = 9
    swap b6,b7
    sertxd(#w1," ",#w2," ",#b6," ",#b7,13,10)
    pause 1000
    goto main
