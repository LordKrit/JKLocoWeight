# seq.py name : writes MD/<name>.cfg with moves and pictures
import sys
P='/home/claude/b18/gd/MD/'
def cfg(name,steps,pre=''):
    o=['wait 10','helpusobi 1','wait 2','set fixedtime 16','set con_notifytime 0','set cg_draw2D 0','set cg_drawgun 1','set cg_thirdPersonAngle 90','set cg_thirdPersonRange 110','set cg_thirdPersonVertOffset 0','set cg_thirdPersonPitchOffset 0','give all','wait 20']+[x for x in pre.split(';') if x]
    k=0
    for c,n,ev in steps:            # command, frames, picture every ev frames (0 none)
        if c:o+=c.split(';')
        if ev:
            for i in range(0,n,ev):o+=['wait %d'%ev];k+=1
        else:o.append('wait %d'%n)
    o+=['echo == done','wait 5','quit'];open(P+name+'.cfg','w').write('\n'.join(o)+'\n');return k
