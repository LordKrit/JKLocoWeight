from mkscr import *
import sys
M=[('obiwan_ep3','default',['obi_st','obi_st2','obi_run'],1,None),('anakin','default',['ani_st','ani_st2','ani_run'],1,None),('yoda','default',['yoda_st','yoda_stick','yoda_run'],.45,None),('PL_PalpatineSidious','closed',['pal_st','pal_idle','pal_run'],1,None),('palpatine','sith_hood2',['pal_st2','pal_st3','pal_run'],1,None),('vader_ep2','default',['vad_st','vad_st2','vad_run'],1.08,None),('macewindu','default',['mace_st','mace_st2','mace_run'],1,None)]
s=Scene('lineup',(1600,500),sets=['rmd_film 0','rmd_characterLight 2','rmd_exposure 1.1','rmd_motionBlur 0','rmd_lensBlur 0','rmd_grain 0','rmd_reflections 0'])
for m in M:s.o.append('g2 %s %s 0 0 24 0 0'%(m[0],m[1]))
for k in range(3):
    for i in range(12):
        for j,m in enumerate(M):
            c='st2/'+m[2][k]+'.clip';r=root(c)[0];s.o.append('p %d %.2f %.2f %.2f -90 %d %.3f'%(j,(j-3)*62,-480,24*m[3],OFF[c][0]+min(i,OFF[c][1]-1),m[3]))
        s.cam((0,-820,40),(0,-480,30),66);s.frame()
    s.frame('line%d.ppm'%k)
s.save()
