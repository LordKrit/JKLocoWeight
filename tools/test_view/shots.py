# shots.py : cfgs that take a picture every few frames in the game.   sheet(name) puts them together
import glob,os,sys
P='/home/claude/b18/gd/MD/';SH='/home/claude/b18/pfx/drive_c/users/root/Documents/My Games/MovieDuels-UD9/MD/screenshots/'
def shots(name,steps,ang,rng=95,pre='',dbg=1):
    o=['wait 10','helpusobi 1','wait 2','set fixedtime 16','set con_notifytime 0','set cg_draw2D 0','set cg_thirdPersonAngle %d'%ang,'set cg_thirdPersonRange %d'%rng,'set cg_thirdPersonVertOffset 0','set cg_thirdPersonPitchOffset 0','set cg_thirdPersonCameraDamp 1','give all','wait 20','set md_weightDebug %d'%dbg]+[x for x in pre.split(';') if x]
    k=0
    for c,n,ev in steps:
        if c:o+=c.split(';')
        if ev:
            for i in range(0,n,ev):o+=['screenshot %s_%03d'%(name,k),'wait %d'%ev];k+=1
        else:o.append('wait %d'%n)
    o+=['echo == done','wait 5','quit'];open(P+name+'.cfg','w').write('\n'.join(o)+'\n')
def sheet(name,out,cols=9,crop=(.25,.08,.75,.98),w=200,every=1):
    from PIL import Image
    fs=sorted(glob.glob(SH+name+'_*.jpg'))[::every];ims=[]
    for f in fs:
        im=Image.open(f);W,H=im.size;im=im.crop((int(W*crop[0]),int(H*crop[1]),int(W*crop[2]),int(H*crop[3])));ims.append(im.resize((w,int(w*im.size[1]/im.size[0]))))
    h=ims[0].size[1];S=Image.new('RGB',(cols*w,-(-len(ims)//cols)*h))
    for i,im in enumerate(ims):S.paste(im,((i%cols)*w,(i//cols)*h))
    S.save(out,quality=88);print(len(ims),S.size)
