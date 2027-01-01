"""Writes files as C arrays. Usage: embed.py OUT.cc FILE..."""
import sys,os,re
with open(sys.argv[1],'w') as w:
    for f in sys.argv[2:]:
        d=open(f,'rb').read(); n='res_'+re.sub(r'\W','_',os.path.basename(f))
        w.write(f'extern const unsigned int {n}_size = {len(d)};\nextern const unsigned char {n}[] = {{\n')
        for i in range(0,len(d),32): w.write(','.join(map(str,d[i:i+32]))+',\n')
        w.write('};\n')
