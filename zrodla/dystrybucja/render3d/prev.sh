/home/user/bl/bin/python - "$@" <<'P'
import sys
from PIL import Image
im=[Image.open(f'/home/user/g/out/{n}.png').convert('RGBA') for n in sys.argv[1:]]
c=Image.new('RGB',(sum(i.width+5 for i in im),max(i.height for i in im)),(24,26,34)); x=0
for i in im: c.paste(i,(x,0),i); x+=i.width+5
c.save('/home/user/g/out/p.png')
P
