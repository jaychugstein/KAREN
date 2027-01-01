# Puts everything Karen can say into main/lines.h. Run it from the project's folder: python3 tools/mklines.py
# lines.txt: her lines, sorted by what makes her say them. sagas.txt: her novel. words.txt: what she looks for in a Wi-Fi name
# In a line: {N} the house, {M} the other house, {F} her nickname for whoever lives there, {A} a gadget, {B} a make, {K} and {J} numbers,
# {I} a year or a length of time, {R} what she has heard in there, {V} a price
# A ~ at the start of a line means it's a cheeky one, and she gives you a wink when she's said it
order=[];cat={}
for l in open('tools/lines.txt').read().split('\n'):
    if l.startswith('#'): c=l[1:].lower(); assert c not in cat,c; order.append(c); cat[c]=[]
    elif l.strip(): cat[c].append(l.strip())
wink={(c,i) for c in order for i,l in enumerate(cat[c]) if l.startswith('~')}
for c in order: cat[c]=[l[1:].strip() if l.startswith('~') else l for l in cat[c]]
sag=[];cond=[]
for l in open('tools/sagas.txt').read().split('\n'):
    if l.startswith('@'): t,a,b=l[1:].split('|'); sag.append((t,a,b,[]))
    elif l.strip(): sag[-1][3].append(l.strip())
conds=sorted({x for s in sag for x in s[1:3]}|{'ANY'})
allt=[l for c in order for l in cat[c]]+[l for s in sag for l in s[3]]
bad=[l for l in allt if any(ord(ch)>126 or ord(ch)<32 for ch in l)]; assert not bad,bad
q=lambda s:'"'+s.replace('\\','\\\\').replace('"','\\"').replace('??','?\\?')+'"'
o='// made by tools/mklines.py\n#pragma once\n#include <stdint.h>\nenum{%s,CATS};\n'%','.join('C_'+c.upper() for c in order)
st=0;cs=[]
for c in order: cs.append(st); st+=len(cat[c])
o+='#define LINES %d\nstatic const uint16_t CAT0[CATS+1]={%s};\nstatic const char *const LINE[LINES]={\n%s\n};\n'%(st,','.join(map(str,cs+[st])),',\n'.join(q(l) for c in order for l in cat[c]))
o+='static const uint8_t WINK[LINES]={%s};\n'%','.join('1' if (c,i) in wink else '0' for c in order for i in range(len(cat[c])))
import re
hu=re.compile(r'\b(doug|richard|kyle|husbands?|married|divorces?|my ex)\b',re.I)
o+='static const uint8_t HUSB[LINES]={%s};      // the line brings up one of her husbands\n'%','.join('1' if hu.search(l) else '0' for c in order for l in cat[c])
o+='enum{%s};\n#define BEATS 5\ntypedef struct{const char *title;uint8_t a,b;const char *beat[BEATS];}saga_t;\n#define SAGAS %d\nstatic const saga_t SAGA[SAGAS]={\n'%(','.join('R_'+c for c in conds),len(sag))
for t,a,b,x in sag: assert len(x)==5,t; o+='{%s,R_%s,R_%s,{%s}},\n'%(q(t),a,b,','.join(q(i) for i in x))
o+='};\n'
KW=[];ks=[]
for l in open('tools/words.txt').read().split('\n'):
    if l: a,b=l.split(' ',1); KW.append(a.lower()); ks.append(b)
o+='#define WORDS %d\nstatic const struct{uint8_t cat;const char *w;}WORD[WORDS]={\n%s\n};\n'%(len(KW),',\n'.join('{C_K_%s,%s}'%(c.upper(),q(k)) for c,k in zip(KW,ks)))
open('main/lines.h','w').write(o); print(st,'lines')
