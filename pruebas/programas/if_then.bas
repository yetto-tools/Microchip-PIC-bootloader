main:
    for b0 = 1 to 6
        if b0 <= 3 then
            high B.2
            pause 250
            low B.2
        else
            high B.3
            pause 250
            low B.3
        endif
        pause 250
    next b0
    pause 1500
    goto main
