"""Tiles every texture of a folder 3 x 3 (to check seams and repetition) and also shrinks it (seen from far).
Usage: python tools/textures/tile_preview.py <textures folder> <preview folder>. Prints name, size, mode, mean colour."""
import sys,os
from PIL import Image
d=sys.argv[1]; o=sys.argv[2]; os.makedirs(o,exist_ok=True)
for f in sorted(os.listdir(d)):
    if f.endswith('_N.png'): continue
    im=Image.open(os.path.join(d,f)); w,h=im.size
    t=Image.new(im.mode,(w*3,h*3))
    for i in range(3):
        for j in range(3): t.paste(im,(i*w,j*h))
    if im.mode=='RGBA':
        bg=Image.new('RGBA',t.size,(77,77,82,255)); bg.alpha_composite(t); t=bg.convert('RGB')
    t.resize((768, 768*t.size[1]//t.size[0]),Image.LANCZOS).save(os.path.join(o,f.replace('.png','_3x3.png')))
    t.resize((96, 96*t.size[1]//t.size[0]),Image.LANCZOS).save(os.path.join(o,f.replace('.png','_far.png')))
    m=[round(v) for v in __import__('numpy').asarray(im.convert('RGB')).reshape(-1,3).mean(0)]
    print(f,im.size,im.mode,m)
