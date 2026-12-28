' Solo llena la primera mitad: se ejecuta después de table.bas. El 100 (no
' declarado) queda en 0 y la segunda mitad (300 y 511) se conserva.
table 0,(5)
pause 3000
main:
    readtable 0,b0
    readtable 100,b1
    readtable 300,b2
    readtable 511,b3
    sertxd(#b0," ",#b1," ",#b2," ",#b3,13,10)
    pause 1000
    goto main
