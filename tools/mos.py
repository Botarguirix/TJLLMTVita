import sys
from PIL import Image
o=sys.argv[1];c=int(sys.argv[2]);f=[Image.open(x).convert('RGB') for x in sys.argv[3:]]
w,h=(480,270) if c>1 else f[0].size
r=(len(f)+c-1)//c;m=Image.new('RGB',(w*c,h*r))
for i,x in enumerate(f): m.paste(x.resize((w,h),Image.LANCZOS),((i%c)*w,(i//c)*h))
m.save(o)
