' input/output, conservan el valor escrito? Por cada pata B.1, B.2, B.3, B.5:
' tras high, high+pause, high+input+output, high+reverse+reverse, low+input+output.
#picaxe 20m2
    pause 3000
    for b20 = 1 to 5
        if b20 = 4 then skip
        high b20
        gosub leer
        b10 = b0
        pause 100
        gosub leer
        b11 = b0
        input b20
        output b20
        gosub leer
        b12 = b0
        high b20
        reverse b20
        reverse b20
        gosub leer
        b13 = b0
        high b20
        input b20
        pause 100
        output b20
        pause 100
        gosub leer
        b14 = b0
        sertxd("B.",#b20," ",#b10," ",#b11," ",#b12," ",#b13," ",#b14,13,10)
skip:
    next b20
    end
leer:
    b0 = pinsB
    for b1 = 1 to b20
        b0 = b0 / 2
    next b1
    b0 = b0 & 1
    return
