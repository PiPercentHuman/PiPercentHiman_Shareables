import struct,sys
d=open(sys.argv[1],'rb').read()
magic,n=struct.unpack_from('<4sI',d,0)
print(magic,n)
ops={1:'MOV',2:'LDI',3:'LDU',0x10:'ADD',0x11:'SUB',0x12:'MUL',0x13:'DIV',0x14:'MIN',0x15:'MAX',0x16:'MAD',0x17:'SLT',0x20:'SIN',0x21:'FLR',0x22:'FRC',0x23:'ABS',0x24:'SQRT',0x30:'KILL',0x31:'OUT',0x3f:'END'}
for i in range(n):
    name,off,size,extra=struct.unpack_from('<16sIII',d,8+i*28)
    name=name.rstrip(b'\0').decode()
    print(name,off,size,extra)
    blob=d[off:off+size]
    if name.startswith('sh_'):
        w=struct.unpack('<%dI'%(size//4),blob)
        j=0
        while j<len(w):
            x=w[j];op=x&0xff;dd=(x>>8)&0xff;a=(x>>16)&0xff;b=x>>24
            if op==2:
                print('  LDI r%d, %r'%(dd,struct.unpack('<f',struct.pack('<I',w[j+1]))[0]));j+=2;continue
            print('  %s d=%d a=%d b=%d'%(ops.get(op,'??%02x'%op),dd,a,b));j+=1
    else:
        print(blob[:16].hex())
