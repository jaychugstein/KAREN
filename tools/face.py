# Karen's portrait: hair, face, shoulders. eyes, brows and mouth are drawn by the app so she can move
from PIL import Image, ImageDraw
W,H=46,62
im=Image.new('1',(W,H),0); d=ImageDraw.Draw(im)
cur=lambda *p: d.line(p,fill=0)
lit=lambda *p: d.line(p,fill=1)
# neck and shoulders: black top, white skin, a string of pearls
d.polygon([(17,40),(28,40),(28,48),(36,51),(23,61),(22,61),(9,51),(17,48)],fill=1)
d.polygon([(0,61),(1,56),(4,53),(9,51),(22,61)],fill=0); lit((0,61),(1,56),(4,53),(9,51),(22,61)); 
d.polygon([(45,61),(44,56),(41,53),(36,51),(23,61)],fill=0); lit((45,61),(44,56),(41,53),(36,51),(23,61))
cur((17,42),(20,45),(25,45),(28,42))
for x,y in((14,51),(17,53),(20,55),(23,56),(26,55),(29,53),(32,51)): d.point([(x,y-1),(x-1,y),(x+1,y),(x,y+1)],fill=0)
# ears and dangly earrings
d.ellipse((8,25,13,33),fill=1); cur((10,28),(11,30)); 
d.polygon([(9,35),(11,37),(9,40),(7,37)],fill=1); d.point((9,37),fill=0)
# face
face=[(12,17),(17,14),(24,13),(30,14),(33,18),(34,27),(33,34),(29,40),(24,43),(21,43),(16,40),(12,34),(11,27)]
d.polygon(face,fill=1); cur((11,22),(11,27),(12,34),(13,36))
# the hair. short and spiky at the back (left), tall on top, and a long sharp piece at the front (right)
hair=[(10,25),(7,24),(8,21),(3,21),(6,17),(1,15),(6,12),(2,8),(8,8),(7,3),(13,5),(15,0),(20,3),(26,0),(29,2),(35,2),(39,6),(43,11),(44,18),(44,26),(42,33),(38,40),(34,43),(35,36),(35,28),(34,20),(31,17),(26,20),(20,22),(14,23),(12,27)]
d.polygon(hair,fill=1)
# line where the hair meets the face
cur((12,27),(14,24),(20,23),(26,21),(31,18)); cur((31,18),(33,21),(34,28),(34,36),(33,43))
# chunky highlights: thick dark streaks, all thrown over from the parting
def streak(p,w=2): d.line(p,fill=0,width=w)
streak([(33,5),(26,7),(19,12),(15,18)]); streak([(34,9),(28,11),(22,16),(19,20)]); streak([(27,4),(19,6),(12,12),(9,18)])
streak([(35,13),(30,14),(26,18)],1); streak([(36,8),(40,13),(41,21),(40,29),(37,37)]); streak([(37,15),(38,22),(38,30)],1)
cur((18,3),(12,8),(7,14)); cur((9,20),(12,15)); cur((11,6),(8,9))
im.save('out/base.png')
def show(im,p,k=8): im.convert('L').resize((W*k,H*k),0).save(p)
show(im,'out/base8.png')

# out for the app: bitmap and a mask (everything that belongs to her)
import collections
px=im.load(); out=[[1]*W for _ in range(H)]; q=collections.deque([(0,0),(W-1,0),(0,H-1),(W-1,H-1)])
for x,y in q: out[y][x]=0
while q:
    x,y=q.popleft()
    for a,b in((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
        if 0<=a<W and 0<=b<H and out[b][a] and not px[a,b]: out[b][a]=0; q.append((a,b))
def rows(f): return ','.join('0x%xULL'%sum((1<<x) for x in range(W) if f(x,y)) for y in range(H))
open('main/art_face.h','w').write('#pragma once\n#include <stdint.h>\n#define FACE_W %d\n#define FACE_H %d\nstatic const uint64_t FACE_ROWS[FACE_H]={%s};\nstatic const uint64_t FACE_MASK[FACE_H]={%s};\n'%(W,H,rows(lambda x,y:px[x,y]),rows(lambda x,y:out[y][x])))
