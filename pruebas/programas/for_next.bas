main:
    for b0 = 1 to 6
        toggle B.2
        pause 200
    next b0
    for b1 = 10 to 1 step -1
        toggle B.3
        pause 100
    next b1
    pause 1000
    goto main
