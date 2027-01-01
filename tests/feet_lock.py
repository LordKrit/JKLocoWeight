# lock.py run : standing feet in our clips, from the lock itself: how far they move while held, how far the clip is off, when it lets go
import sys,math
for p in sys.argv[1:]:
    L={};n=mv=0;worst=0;far=[];let=0;jump=0;prev={}
    for l in open(p,errors='replace'):
        if not l.startswith('~c '):continue
        w=l.split();t=int(w[1]);k=int(w[2]);held=int(w[6]);off=(float(w[8]),float(w[9]));at=(float(w[13]),float(w[14]));fo=(float(w[16]),float(w[17]));o=(float(w[19]),float(w[20]))
        if k in prev and t-prev[k][0]<40:
            a=prev[k];d=(off[0]-a[2][0],off[1]-a[2][1]);jump=max(jump,math.hypot(*d))
            if held and a[1]:
                s=math.hypot(at[0]-a[3][0],at[1]-a[3][1]);n+=1;mv+=s;worst=max(worst,s);far.append(math.hypot(*off))
        prev[k]=(t,held,off,at)
    print(p,'held pairs',n,'mean slide/frame %.3f worst %.2f'%(mv/max(1,n),worst),'correction mean %.1f max %.1f'%(sum(far)/max(1,len(far)),max(far or[0])),'largest step of the correction in a frame %.2f'%jump)
