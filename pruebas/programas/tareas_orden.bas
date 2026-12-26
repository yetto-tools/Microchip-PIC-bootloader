' Cómo se reparten las tareas: cada una escribe seguido, sin pausas entre letras.
start0:
    pause 2000
    sertxd("0")
    sertxd("1")
    sertxd("2")
    sertxd("3")
    sertxd("4")
    sertxd("5")
    pause 1000
    sertxd(13,10)
    pause 4000
    goto start0

start1:
    pause 2000
    sertxd("a")
    inc b1
    sertxd("b")
    inc b1
    inc b1
    sertxd("c")
    inc b1
    inc b1
    inc b1
    sertxd("d")
    sertxd("e")
    sertxd("f")
    pause 5000
    goto start1
