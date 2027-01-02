; serrxd: el PC envia 3 bytes a 4800 por la linea de descarga.
; Termina al tercero para que el chip se pueda volver a grabar.
    pause 2000
    sertxd("listo", 13, 10)
    for b2 = 1 to 3
        serrxd b1
        sertxd("recibido ", #b1, 13, 10)
    next b2
    end
