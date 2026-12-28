' Deja B.1, B.2 y B.3 encendidos. Al borrar desde PE6 deben apagarse.
main:
    high B.1
    high B.2
    high B.3
    pause 500
    goto main
