' setfreq y sertxd: cada línea sale a la velocidad de su frecuencia
' (m4 4800, m8 9600, m16 19200, m32 38400 baudios). B.1 destella una vez
' por vuelta: con la misma espera real en las cuatro frecuencias.
#picaxe 20m2

main:
    setfreq m4
    sertxd("velocidad m4", 13, 10)
    high B.1
    pause 500
    low B.1
    setfreq m8
    sertxd("velocidad m8", 13, 10)
    pause 1000
    setfreq m16
    sertxd("velocidad m16", 13, 10)
    pause 2000
    setfreq m32
    sertxd("velocidad m32", 13, 10)
    pause 4000
    goto main
