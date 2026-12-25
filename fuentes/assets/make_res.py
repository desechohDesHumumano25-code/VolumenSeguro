import struct as s
from pathlib import Path
ico=Path("assets/VolumenSeguro.ico").read_bytes()
_,kind,n=s.unpack_from("<HHH",ico)
assert kind==1
def entry(t,i,d,lang=0):
    return s.pack("<IIHHHHIHHII",len(d),32,65535,t,65535,i,0,0x1030 if t else 0,lang,0,0)+d+b"\0"*((-len(d))%4)
group=ico[:6]
output=entry(0,0,b"")
for i in range(n):
    a=6+i*16
    size,offset=s.unpack_from("<II",ico,a+8)
    group+=ico[a:a+12]+s.pack("<H",i+1)
    output+=entry(3,i+1,ico[offset:offset+size])
Path("VolumenSeguro.res").write_bytes(output+entry(14,101,group))
