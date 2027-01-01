import sys
from edit import *
R={'m':[('RUN START','m_run',(30,55,68,80,95)),('RUN STOP','m_run',(126,142,158,170,215)),('SPRINT STOP','m_sprint',(30,45,55,68,120)),('WALK STOP','m_walk',(95,115,140,170,205)),('PIVOT','m_pivot',(35,52,66,78,104))],
'p':[('RUN START','p_run',(20,60,75,90,105)),('RUN STOP','p_run',(170,184,200,212,255)),('SPRINT STOP','p_sprint',(70,90,108,122,215)),('WALK STOP','p_walk',(95,115,140,170,225)),('PIVOT','p_pivot',(35,55,70,86,104))]}
N={'RUN START':'leans first, then the feet catch up','RUN STOP':'foot lands in front, weight sits back','SPRINT STOP':'turns side on, hips drop, low skid','WALK STOP':'last step, second foot closes','PIVOT':'plants, turns, pushes off'}
cw,ch,hd=400,330,44
for c,nm in (('m','Maul'),('p','Plagueis')):
    S=Image.new('RGB',(cw*5,(ch+hd)*5+60),(18,20,26));d=ImageDraw.Draw(S);d.text((16,10),'Darth '+nm+': visual cues',font=Fo(32),fill=(255,255,255));d.text((640,20),'yellow line = body mass    blue / orange = left / right foot on the floor',font=FM,fill=(190,196,208))
    for r,(t,k,fs) in enumerate(R[c]):
        y=60+r*(ch+hd);d.text((16,y+8),t,font=Fo(24),fill=GRN);d.text((230,y+12),N[t],font=FM,fill=(210,214,222))
        for i,f in enumerate(fs):
            a=big(k,f);cues(ImageDraw.Draw(a),k,f);a=a.crop((258,50,1022,680)).resize((cw-4,ch-4),Image.LANCZOS);S.paste(a,(i*cw+2,y+hd))
            d.text((i*cw+12,y+hd+ch-34),'%.2f s'%((f-fs[0])/60),font=FM,fill=(255,255,255))
    S.save('/mnt/user-data/outputs/locomotion/Visual cues %s.jpg'%nm,quality=92)
