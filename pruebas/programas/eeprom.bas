pause 3000
eeprom 0,(10,20,30)
eeprom 200,("AB")
main:
read 0,b0,b1,b2
sertxd(#b0," ",#b1," ",#b2," ")
read 200,b3
sertxd(b3)
read 50,b4
sertxd(" ",#b4," ")
write 50,123
read 50,b4
sertxd(#b4," ")
let w5=5000
write 60,word w5
read 60,word w6
sertxd(#w6,13,10)
pause 1000
goto main
