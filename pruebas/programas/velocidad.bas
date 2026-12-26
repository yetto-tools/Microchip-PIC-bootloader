' Cuánto tarda cada tipo de orden. medir.ps1 cronometra el tiempo entre letras.
    pause 2000
main:
    sertxd("A")
    for w0 = 1 to 10000                 ' B: ciclo vacío
    next w0
    sertxd("B")
    for w0 = 1 to 3000                  ' C: cálculo
        w1 = w0 * 3 / 2 + w1
    next w0
    sertxd("C")
    for w0 = 1 to 3000                  ' D: salidas
        toggle B.2
    next w0
    sertxd("D")
    for w0 = 1 to 3000                  ' E: if y gosub
        if w0 > 5000 then
            inc w2
        endif
        gosub nada
    next w0
    sertxd("E")
    pause 5000                          ' F: pause
    sertxd("F")
    goto main
nada:
    return
