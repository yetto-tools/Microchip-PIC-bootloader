' setint sobre C.1 (punto A): el PC la sube con un «break» serie 1 s despues
' de la linea A. Lo maneja pruebas/medir_setint.ps1.
#picaxe 20m2
    disconnect
    pause 2000
    setint %00000010,%00000010
    sertxd("A",13,10)
    pause 3000                  ' la pata sube a mitad de la pausa
    sertxd("B ",#b1,13,10)
    pause 500                   ' sigue alta: repite sola?
    sertxd("C ",#b1,13,10)
    setint %00000010,%00000010  ' ya se cumple: salta enseguida?
    sertxd("D ",#b1,13,10)
    b3 = 1
    setint %00000010,%00000010  ' la rutina se rearma con la pata alta
    sertxd("E ",#b1,13,10)
    b3 = 0
    setint not %00000010,%00000010
    sertxd("F",13,10)
    pause 3000                  ' el PC baja la pata al ver F
    sertxd("G ",#b1,13,10)
    reconnect
    end

interrupt:
    inc b1
    sertxd("i",#b1,13,10)
    if b3 = 1 and b1 < 6 then
        setint %00000010,%00000010
    endif
    sertxd("r",13,10)
    return
