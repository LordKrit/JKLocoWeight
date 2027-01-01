import struct,sys,numpy as np
def load(p):
    b=open(p,'rb').read();o=0
    def i():
        nonlocal o;v=struct.unpack_from('<i',b,o)[0];o+=4;return v
    G=[];n=i();FS=53*56+8
    for _ in range(n):
        nm=b[o:o+16].split(b'\0')[0].decode();o+=16;lp=i();N=i();m=struct.unpack_from('<4i',b,o);o+=16;fw=np.frombuffer(b,'<f4',N,o);o+=4*N;sd=np.frombuffer(b,'<f4',N,o);o+=4*N;yw=np.frombuffer(b,'<f4',N,o);o+=4*N;off=o;o+=FS*N;G.append(dict(n=nm,loop=lp,N=N,m=m,fw=fw,sd=sd,yw=yw,off=off))
    T=[];k=i()
    for _ in range(k):
        a=i();c=i();q=np.frombuffer(b,'<i2',G[a]['N']*2,o).reshape(-1,2);o+=4*G[a]['N'];T.append((a,c,q))
    return G,T,b
if __name__=='__main__':
    for w in sys.argv[1:]:
        G,T,_=load('game2/%s.loco'%w);print(w)
        for g in G:
            if g['n'][:4] in('stop','hard','wsto'):a,z=g['m'][:2];print('  %-7s entry up to %d, slow at %d: %.2f s %.0f units; total %d'%(g['n'],a,z,(z-a)/30,g['fw'][z]-g['fw'][a],g['N']))
            elif g['n'] in('jump','leap','start','wstart','cdown'):print('  ',g['n'],g['m'],g['N'])
