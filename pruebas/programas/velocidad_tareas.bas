' Como velocidad.bas con una segunda tarea que no para de contar.
start0:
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
    pause 5000                          ' D: pause
    sertxd("D")
    goto main

start1:
    inc w5
    goto start1
