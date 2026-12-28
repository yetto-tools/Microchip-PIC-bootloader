' and, or, xor, nand, nor, xnor, andnot, ornot, **, max, min y swap.
pause 3000
main:
    w1 = $F0F0
    w2 = $0FF5
    w0 = w1 and w2
    sertxd(#w0," ")
    w0 = w1 or w2
    sertxd(#w0," ")
    w0 = w1 xor w2
    sertxd(#w0," ")
    w0 = w1 xnor w2
    sertxd(#w0," ")
    w0 = w1 andnot w2
    sertxd(#w0," ")
    w0 = w1 ornot w2
    sertxd(#w0," ")
    w0 = w1 nand w2
    sertxd(#w0," ")
    w0 = w1 nor w2
    sertxd(#w0,13,10)
    w0 = w1 ** w2
    sertxd(#w0," ")
    w0 = 65535 ** 65535
    sertxd(#w0," ")
    w0 = w1 max 1000
    sertxd(#w0," ")
    w0 = w1 min 1000
    sertxd(#w0," ")
    w0 = 5 min 10
    sertxd(#w0," ")
    w0 = 5 max 10
    sertxd(#w0," ")
    w0 = w1 and 255 or 5 xor 7 + 1      ' de izquierda a derecha
    sertxd(#w0,13,10)
    b0 = 11
    b1 = 22
    w3 = 1000
    w4 = 2000
    poke 36,77                          ' swap no debe pisar la RAM 36
    swap b0,b1
    swap w3,w4
    peek 36,b2
    sertxd(#b0," ",#b1," ",#w3," ",#w4," ",#b2,13,10)
    pause 1000
    goto main
