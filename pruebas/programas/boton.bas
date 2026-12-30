' button sobre C.1 (punto A): el PC la pone en alto con un «break» serie.
' Lo maneja pruebas/medir_boton.ps1.
#picaxe 20m2
    disconnect
    pause 2000
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("1 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,5,3,b2,1,pulsado1
        goto sigue1
pulsado1:
        b4 = 1
sigue1:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,5,3,b2,1,suelto1
    goto fin1
suelto1:
    b4 = 1
fin1:
    sertxd("suelto ",#b4,":",#b2,13,10)
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("2 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,0,3,b2,1,pulsado2
        goto sigue2
pulsado2:
        b4 = 1
sigue2:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,0,3,b2,1,suelto2
    goto fin2
suelto2:
    b4 = 1
fin2:
    sertxd("suelto ",#b4,":",#b2,13,10)
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("3 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,255,3,b2,1,pulsado3
        goto sigue3
pulsado3:
        b4 = 1
sigue3:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,255,3,b2,1,suelto3
    goto fin3
suelto3:
    b4 = 1
fin3:
    sertxd("suelto ",#b4,":",#b2,13,10)
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("4 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,2,0,b2,1,pulsado4
        goto sigue4
pulsado4:
        b4 = 1
sigue4:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,2,0,b2,1,suelto4
    goto fin4
suelto4:
    b4 = 1
fin4:
    sertxd("suelto ",#b4,":",#b2,13,10)
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("5 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,1,1,b2,1,pulsado5
        goto sigue5
pulsado5:
        b4 = 1
sigue5:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,1,1,b2,1,suelto5
    goto fin5
suelto5:
    b4 = 1
fin5:
    sertxd("suelto ",#b4,":",#b2,13,10)
    b2 = 0
    sertxd("?",13,10)
    pause 1500
    sertxd("6 ")
    for b3 = 1 to 14
        b4 = 0
        button C.1,1,3,2,b2,0,pulsado6
        goto sigue6
pulsado6:
        b4 = 1
sigue6:
        sertxd(#b4,":",#b2," ")
    next b3
    sertxd(13,10,"!",13,10)
    pause 1000
    b4 = 0
    button C.1,1,3,2,b2,0,suelto6
    goto fin6
suelto6:
    b4 = 1
fin6:
    sertxd("suelto ",#b4,":",#b2,13,10)
    reconnect
    end
