import pathlib, struct, sys, zlib
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
def chunk(t,d):
    return struct.pack(">I",len(d))+t+d+struct.pack(">I",zlib.crc32(t+d)&0xffffffff)
def icon(n,name,pane):
    data=bytearray()
    for y in range(n):
        data.append(0)
        for x in range(n):
            u=(x+.5)/n;v=(y+.5)/n
            body=((u-.49)/.29)**2+((v-.5)/.19)**2<1
            tail=.70<u<.87 and abs(v-.5)<(u-.68)*.9
            eye=(u-.33)**2+(v-.46)**2<.0015
            if body or tail: c=(255,255,255,255) if pane else (244,194,103,255)
            else: c=(0,0,0,0) if pane else (27,100,121,255)
            if eye: c=(0,0,0,0) if pane else (24,54,66,255)
            data.extend(c)
    (out/name).write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",n,n,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(data))+chunk(b"IEND",b""))
for n,name,p in [(52,"icon.png",False),(40,"icon-40.png",False),(96,"pane.png",True)]:icon(n,name,p)
