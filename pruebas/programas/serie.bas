' serin y serout. Cableado: C.1 (pata 9) a la salida del 74HC04 que va a la
' pata 2 (pata 2 del 74HC04), y el canal pic_to_pc del analizador en C.2 (pata 8).
' El PC envía "A", un byte y un número, p. ej. "AZ123" y un retorno.
' Sin datos durante 3 s, el programa dice "nada"; tras 10 minutos así, termina.
' La 22 kΩ de Serial In sigue en serie con el punto A: disconnect evita que el
' 20M2 tome los datos como una descarga. Para regrabar, hacerlo en los primeros
' 3 s tras alimentar, o esperar al final (reconnect).
#picaxe 20m2

main:
    pause 3000
    disconnect
    serout C.2,N4800_4,("hola",13,10)
    sertxd("listo",13,10)
espera:
    serin [3000,nada],C.1,N4800_4,("A"),b0,#w1
    b2 = 0
    sertxd("leido ",b0," ",#w1,13,10)
    serout C.2,N4800_4,(b0," ",#w1,13,10)
    goto espera
nada:
    sertxd("nada",13,10)
    inc b2
    if b2 < 200 then goto espera
    reconnect
    end             ' en silencio, para poder regrabar el 20M2 sin bloqueos
