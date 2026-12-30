' input, output, reverse, pinsB/C y dirsB/C. No usa C.1 (unida al punto A).
#picaxe 20m2
    pause 3000
    let dirsB = 0
    let pinsB = 0
    b10 = dirsB
    output B.1
    b11 = dirsB
    output B.3,B.7
    b12 = dirsB
    input B.1
    b13 = dirsB
    reverse B.3
    b14 = dirsB
    reverse B.2
    b15 = dirsB
    sertxd("a ",#b10," ",#b11," ",#b12," ",#b13," ",#b14," ",#b15,13,10)

    ' high, low y toggle ponen la pata de salida
    let dirsB = 0
    low B.5
    b10 = dirsB
    high B.4
    b11 = dirsB
    toggle B.7
    b12 = dirsB
    sertxd("b ",#b10," ",#b11," ",#b12,13,10)

    ' pinsB escrito con la pata de entrada: se ve al hacerla salida?
    let dirsB = 0
    let pinsB = %00000100
    output B.2
    b10 = pinsB & %00000100
    let pinsB = 0
    b11 = pinsB & %00000100
    high B.1
    input B.1
    output B.1
    b12 = pinB.1
    sertxd("c ",#b10," ",#b11," ",#b12,13,10)

    let pinsB = 0
    let dirsB = %10101110
    let pinsB = 255
    b10 = pinsB & %10101110
    let pinsB = %00100010
    b11 = pinsB & %10101110
    b1 = 6
    let pinsB = b1
    b12 = pinsB & %10101110
    b13 = dirsB
    output b1
    b14 = dirsB
    sertxd("d ",#b10," ",#b11," ",#b12," ",#b13," ",#b14,13,10)

    let pinsC = 0
    let dirsC = %10111000
    b10 = dirsC
    let pinsC = 255
    b11 = pinsC & %10111000
    let pinsC = %00101000
    b12 = pinsC & %10111000
    let dirsC = 0
    b13 = dirsC
    let pinsC = 0
    let dirsC = 255
    b14 = dirsC
    let dirsC = 0
    sertxd("e ",#b10," ",#b11," ",#b12," ",#b13," ",#b14,13,10)
    pause 2000
    end
