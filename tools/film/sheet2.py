import sys;from PIL import Image,ImageDraw
# sheet2.py out key:f,f,f ...
g=lambda im:im.point([min(255,int((v/255)**.62*255)) for v in range(256)]*3);I=[]
for a in sys.argv[2:]:
    k,f=a.split(':')
    for i in f.split(','):
        try:im=g(Image.open('/tmp/ff/fr_%s_%04d.jpg'%(k,int(i))).convert('RGB')).crop((150,5,704,480)).resize((480,416));ImageDraw.Draw(im).text((8,6),k+' '+i,fill=(255,255,0));I.append(im)
        except Exception as e:print(e)
W=Image.new('RGB',(480*5,416*((len(I)+4)//5)))
for k,a in enumerate(I):W.paste(a,(k%5*480,k//5*416))
W.save(sys.argv[1])
