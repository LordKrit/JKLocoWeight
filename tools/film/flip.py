from strip import *
import sys
N={1:'pel',3:'lf',5:'lt',6:'la',7:'rf',9:'rt',10:'ra',11:'l1',12:'l2',13:'tho',14:'cer',15:'cra',24:'rcl',25:'rh',27:'rr',29:'rha',37:'lcl',38:'lh',40:'lr',42:'lha'}
for a in sys.argv[1:]:
    J,c,q=load(a);o=[]
    for b,n in N.items():
        d=2*np.degrees(np.arccos(np.abs((q[1:,b]*q[:-1,b]).sum(1)).clip(0,1)));k=d.argmax();o.append((d[k],n,k+1))
    o.sort(reverse=True);print(a,' '.join('%s@%d %.0f'%(n,k,v) for v,n,k in o[:5]),len(J))
