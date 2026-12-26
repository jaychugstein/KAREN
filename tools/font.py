# the talking font: the classic 5x7 letters with the empty columns trimmed, so words are easy to read and more fit
# poom_arduboy_font5x7.c comes from the POOM firmware
import re
s=open('poom_arduboy_font5x7.c').read()
v=[int(x,16) for x in re.findall(r'0x([0-9A-F]{2})(?=,)',s.split('{',1)[1])]
v=v[:95*5]; G=[v[i*5:i*5+5] for i in range(95)]
G[ord('M')-32]=[0x7F,0x02,0x0C,0x02,0x7F]; G[ord('W')-32]=[0x3F,0x40,0x38,0x40,0x3F]; G[ord('N')-32]=[0x7F,0x04,0x08,0x10,0x7F]
G[ord('m')-32]=[0x7C,0x04,0x78,0x04,0x78]; G[ord('w')-32]=[0x3C,0x40,0x38,0x40,0x3C]; G[ord('1')-32]=[0x42,0x7F,0x40,0,0]
G[ord(',')-32]=[0x80,0x60,0,0,0]; G[ord('.')-32]=[0x40,0,0,0,0]; G[ord(':')-32]=[0x24,0,0,0,0]; G[ord("'")-32]=[0x03,0,0,0,0]; G[ord('"')-32]=[0x03,0,0x03,0,0]; G[ord('!')-32]=[0x5F,0,0,0,0]
G[ord('i')-32]=[0x44,0x7D,0x40,0,0]; G[ord('i')-32]=[0x7D,0,0,0,0]; G[ord('l')-32]=[0x7F,0,0,0,0]; G[ord('I')-32]=[0x41,0x7F,0x41,0,0]; G[ord('-')-32]=[0x08,0x08,0x08,0,0]; G[ord('j')-32]=[0x80,0x84,0x7D,0,0]
G[ord('p')-32]=[0xFC,0x44,0x44,0x38,0]; G[ord('q')-32]=[0x38,0x44,0x44,0xFC,0]; G[ord('g')-32]=[0x38,0xA4,0xA4,0xA4,0x78]; G[ord('y')-32]=[0x3C,0xA0,0xA0,0xA0,0x7C]
C=[];O=[];Wd=[]
for g in G:
    while g and not g[0]: g=g[1:]
    while g and not g[-1]: g=g[:-1]
    if not g: g=[0,0]
    O.append(len(C)); Wd.append(len(g)+1); C+=g
O.append(len(C));Wd.append(0)
open('main/font_t.h','w').write('#pragma once\n#include <stdint.h>\nstatic const uint8_t FT_COLS[]={%s};\nstatic const uint16_t FT_OFF[96]={%s};\nstatic const uint8_t FT_W[96]={%s};\n'%tuple(','.join(map(str,x)) for x in(C,O,Wd)))
