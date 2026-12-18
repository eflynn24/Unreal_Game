"""Original tileable aged brick PBR maps. No external texture license required."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
root=Path(__file__).resolve().parents[1];out=root/'Saved/WorldSource';rng=np.random.default_rng(4421);size=1024
base=Image.new('RGB',(size,size),(113,110,98));height=Image.new('L',(size,size),95);d=ImageDraw.Draw(base);h=ImageDraw.Draw(height)
for row in range(8):
 for column in range(-1,5):
  x=column*256+(row%2)*128;y=row*128;variation=int(rng.integers(-17,18));color=tuple(int(np.clip(c+variation,0,255)) for c in (121,73,51));d.rounded_rectangle((x+5,y+5,x+251,y+123),radius=3,fill=color);h.rounded_rectangle((x+5,y+5,x+251,y+123),radius=3,fill=155)
a=np.asarray(base).astype(float);noise=rng.normal(0,4,(size,size,1));a=np.clip(a+noise,0,255).astype('uint8');Image.fromarray(a).save(out/'AgedBrick.png')
v=np.asarray(height.filter(ImageFilter.GaussianBlur(2))).astype(float)/255;dy,dx=np.gradient(v);n=np.stack((-dx*4,dy*4,np.ones_like(v)),axis=-1);n/=np.linalg.norm(n,axis=-1,keepdims=True);Image.fromarray(np.uint8((n*.5+.5)*255)).save(out/'AgedBrickNormal.png')
