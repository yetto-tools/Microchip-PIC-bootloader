' pulsout, pauseus y sound por C.2, para medirlos con el analizador.
' Entre bloques hay pausas largas para distinguirlos.
#picaxe 20m2
    low C.2
    pause 3000
    pulsout C.2,1
    pause 20
    pulsout C.2,10
    pause 20
    pulsout C.2,100
    pause 20
    pulsout C.2,1000
    pause 100
    ' con la pata en alto, el pulso es hacia abajo
    high C.2
    pause 20
    pulsout C.2,500
    pause 20
    low C.2
    pause 100
    ' pauseus entre flancos
    high C.2
    pauseus 100
    low C.2
    pause 20
    high C.2
    pauseus 1000
    low C.2
    pause 100
    setfreq m16
    pulsout C.2,400
    pause 80
    setfreq m4
    pause 100
    sound C.2,(1,5)
    pause 100
    sound C.2,(64,5)
    pause 100
    sound C.2,(127,5)
    pause 100
    sound C.2,(128,5)
    pause 100
    sound C.2,(200,5)
    pause 100
    sound C.2,(255,5)
    pause 100
    sound C.2,(100,20)
    pause 100
    sound C.2,(0,5)
    pause 100
    sertxd("fin",13,10)
