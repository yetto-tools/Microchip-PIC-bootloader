' serin a 2400 baudios (N2400_4) en C.1: tres bytes tras "A" y un número tras "B".
' Respuesta del 20M2 original (29-12-2026), con los envíos a 2400 y sertxd a 4800:
'   A123 -> crudo 49 50 51 (una de dos veces; la otra, bytes corruptos)
'   B45<CR> -> numero 45        B306<CR>, byte a byte -> numero 306
'   Bx12y -> numero 12          A789, byte a byte -> crudo 55 56 57
'   AZ45 seguido -> crudo 43 83 243 (corrupto, las dos veces)
#picaxe 20m2
main:
    pause 3000
    disconnect
    sertxd("listo",13,10)
espera:
    serin [3000,nada],C.1,N2400_4,("A"),b0,b1,b2
    b4 = 0
    pause 500
    sertxd("crudo ",#b0," ",#b1," ",#b2,13,10)
numero:
    w5 = 7777
    serin [5000,nada],C.1,N2400_4,("B"),#w5
    b4 = 0
    pause 500
    sertxd("numero ",#w5,13,10)
    goto espera
nada:
    inc b4
    if b4 < 30 then goto espera
    reconnect
    end
