import struct,sys,pathlib

def resources(file):
 b=pathlib.Path(file).read_bytes(); u16=lambda o:struct.unpack_from('<H',b,o)[0];u32=lambda o:struct.unpack_from('<I',b,o)[0]; pe=u32(0x3c); opt=pe+24; dd=opt+(112 if u16(opt)==0x20b else 96); rva=u32(dd+16); ns=u16(pe+6); sh=opt+u16(pe+20); sections=[struct.unpack_from('<IIII',b,sh+i*40+8) for i in range(ns)];
 def off(r):
  for vs,va,rs,rp in sections:
   if va<=r<va+max(vs,rs):return rp+r-va
  raise ValueError(r)
 base=off(rva)
 def walk(p,path):
  n=u16(p+12)+u16(p+14)
  for i in range(n):
   a,c=struct.unpack_from('<II',b,p+16+i*8)
   if a&0x80000000:
    q=base+(a&0x7fffffff); k=b[q+2:q+2+2*u16(q)].decode('utf-16le')
   else:k=a
   q=base+(c&0x7fffffff)
   if c&0x80000000:yield from walk(q,path+[k])
   else:
    r,s=struct.unpack_from('<II',b,q);o=off(r);yield (*path,k),b[o:o+s]
 return list(walk(base,[]))

def menu(b):
 p=0
 def w():
  nonlocal p
  x=struct.unpack_from('<H',b,p)[0];p+=2;return x
 def d():
  nonlocal p
  x=struct.unpack_from('<I',b,p)[0];p+=4;return x
 def s():
  nonlocal p
  q=p
  while w():pass
  return b[q:p-2].decode('utf-16le')
 v=w();o=w();p=4+o
 def level():
  nonlocal p
  items=[]
  while True:
   if v==0:
    f=w();pop=f&0x10;end=f&0x80;i=0 if pop else w();t=s();st=f;ty=0
   elif v==1:
    p=(p+3)&~3;ty=d();st=d();i=d();f=w();pop=f&1;end=f&0x80;t=s();p=(p+3)&~3
    if pop:d()
   else:raise ValueError(v)
   items.append(dict(id=i,text=t,flags=st,type=ty,children=level() if pop else None))
   if end:break
  return items
 return level()

def lines(items,dep=0):
 for i in items:
  yield '  '*dep+f'{i["id"]:5d} [{i["flags"]:x}/{i["type"]:x}] {i["text"]!r}'
  if i['children']:yield from lines(i['children'],dep+1)
if __name__=='__main__':
 from collections import Counter
 for f in sys.argv[1:]:
  rr=resources(f);print(f,Counter(k[0] for k,v in rr))
  for k,b in rr:
   if k[0]==4:
    print('\nMENU',k,len(b));print('\n'.join(lines(menu(b))))
