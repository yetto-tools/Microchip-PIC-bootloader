' serin a 2400 baudios (N2400_4) en C.1: tres bytes tras "A" y un número tras "B".
' Contesta por serout en C.2, también a 2400. Se ejecuta con probar_serin_2400.py.
#picaxe 20m2

main:
    pause 3000
    disconnect
espera:
    serin [3000,nada],C.1,N2400_4,("A"),b0,b1,b2
    b4 = 0
    pause 100
    serout C.2,N2400_4,("crudo ",#b0," ",#b1," ",#b2,";")
numero:
    w5 = 7777
    serin [5000,nada],C.1,N2400_4,("B"),#w5
    b4 = 0
    pause 100
    serout C.2,N2400_4,("numero ",#w5,";")
    goto espera
nada:
    inc b4
    if b4 < 40 then goto espera
    reconnect
    end
