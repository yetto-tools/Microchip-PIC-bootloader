' Prueba de directivas: abrir y programar desde PE6 (el compilador solo no las expande).
' Por sertxd debe repetirse: "inicio", "destello 1", "destello 2", "incluido", "def ok".
' LED: B.2 destella 2 veces y B.3 cambia en cada vuelta.
#picaxe 20m2

#define LED B.2
#define ESPERA 250
#define MODO_PRUEBA

#macro destello(pin, n)
    high pin
    pause ESPERA
    low pin
    pause ESPERA
    sertxd("destello ", #n, 13, 10)
#endmacro

main:
    pause 2000
    sertxd("inicio", 13, 10)
    destello(LED, 1)
    destello(LED, 2)
    gosub incluida
#ifdef MODO_PRUEBA
    sertxd("def ok", 13, 10)
#else
    sertxd("def MAL", 13, 10)
#endif
    goto main

#include "directivas.basinc"
