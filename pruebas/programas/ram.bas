pause 3000
poke 100,11,22,33
peek 100,b1,b2,b3
sertxd(#b1," ",#b2," ",#b3," ")
poke 300,44
peek 300,b4
sertxd(#b4," ")
let w3=5000
poke 400,word w3
peek 400,word w4
sertxd(#w4," ")
bptr=200
@bptrinc=1
@bptrinc=2
@bptr=3
peek 200,b1,b2,b3
sertxd(#b1,#b2,#b3," ",#bptr," ")
bptr=200
sertxd(#@bptrinc,#@bptrinc,#@bptr," ")
let b10=@bptrdec
sertxd(#b10," ",#bptr," ")
bptr=202
inc @bptr
let b10=@bptr+5
sertxd(#b10," ")
let b0=77
peek 0,b1
poke 5,66
sertxd(#b1," ",#b5," ")
bptr=511
inc bptr
sertxd(#bptr," ")
poke 512,88
peek 0,b1
sertxd(#b1,13,10)
