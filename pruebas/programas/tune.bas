#picaxe 20m2
' Notas, octavas, duraciones y velocidades de tune, para medirlas en C.2.
low C.2
pause 1500
tune C.2,12,($00,$01,$02,$03,$04,$05,$06,$07,$08,$09,$0A,$0B,$0C,$10,$20,$30)
pause 400
tune C.2,4,($00,$40,$80,$C0)
pause 400
tune C.2,1,($40)
pause 400
tune C.2,15,($40,$40)
sertxd("fin",13,10)
