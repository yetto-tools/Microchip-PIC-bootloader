    pause 3000
main:
    for b0 = 1 to 6
        if b0 <= 3 then
            sertxd("then ",#b0,13,10)
            high B.2
            pause 250
            low B.2
        else
            sertxd("else ",#b0,13,10)
            high B.3
            pause 250
            low B.3
        endif
        pause 250
    next b0
    sertxd("fin",13,10)
    pause 1500
    goto main
