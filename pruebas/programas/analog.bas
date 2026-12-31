#picaxe 20m2
' Grupo analógico sin componentes: referencia interna, DAC, calibadc y adcsetup.
pause 1000
fvrsetup FVR2048
pause 10
calibadc b1
calibadc10 w2
sertxd("fvr2048 ",#b1," ",#w2,13,10)
fvrsetup FVR1024
pause 10
calibadc b1
calibadc10 w2
sertxd("fvr1024 ",#b1," ",#w2,13,10)
fvrsetup FVR4096
pause 10
calibadc b1
calibadc10 w2
sertxd("fvr4096 ",#b1," ",#w2,13,10)
fvrsetup off
dacsetup $80
for b3 = 0 to 30 step 10
  daclevel b3
  readdac b1
  readdac10 w2
  sertxd("dac ",#b3," ",#b1," ",#w2,13,10)
next b3
dacsetup 0
readdac b1
sertxd("dac off ",#b1,13,10)
dirsB = 255
dirsC = %00000101
pinsB = 255
pinsC = %00000101
pause 5
b1 = pinsB
b2 = pinsC
sertxd("pines ",#b1," ",#b2,13,10)
w3 = 1
for b3 = 0 to 15
  adcsetup = w3
  pause 2
  b1 = pinsB
  b2 = pinsC
  sertxd("adc ",#b3," ",#b1," ",#b2,13,10)
  w3 = w3 * 2
next b3
adcsetup = 0
b1 = pinsB
b2 = pinsC
sertxd("adc0 ",#b1," ",#b2,13,10)
readadc B.2,b4
dirsB = 255
b1 = pinsB
sertxd("tras readadc ",#b1,13,10)
