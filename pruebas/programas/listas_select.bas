' lookup, lookdown y select case. Cada línea se informa por sertxd.
pause 3000
main:
    b1 = 0
    b2 = 0
    for b0 = 0 to 3             ' el 3 está fuera de la lista
        lookup b0,(10,20,30),b1
        lookup b0,("ABC"),b2
        sertxd(#b1,b2," ")
    next b0
    b3 = 99
    lookdown 20,(10,20,30),b3
    sertxd(#b3," ")
    b3 = 99
    lookdown 7,(10,20,30),b3    ' no está: b3 no cambia
    sertxd(#b3," ")
    lookdown "C",("ABCC"),b3    ' repetido: gana el primero
    sertxd(#b3," ")
    lookup 1,(b0,300,5),w4
    sertxd(#w4,13,10)
    for b5 = 0 to 25
        select case b5
        case 1
            sertxd("a")
        case 2,3
            sertxd("b")
        case 5 to 9
            sertxd("c")
        case >20
            sertxd("d")
        case <=4
            sertxd("e")
        else
            sertxd(".")
        endselect
    next b5
    sertxd(13,10)
    pause 1000
    goto main
