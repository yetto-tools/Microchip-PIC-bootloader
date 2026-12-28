' Sin table: se ejecuta después de table.bas para ver si la tabla se conserva.
pause 3000
main:
    readtable 0,b0
    readtable 100,b1
    readtable 300,b2
    readtable 511,b3
    sertxd(#b0," ",#b1," ",#b2," ",#b3,13,10)
    pause 1000
    goto main
