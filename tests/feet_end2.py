# end2.py runs : the feet beside the hips every 200 ms after each stop began
import sys,importlib.util as u
s=u.spec_from_file_location('p','feet_pass.py');m=u.module_from_spec(s);s.loader.exec_module(m)
for p in sys.argv[1:]:
    F=m.read(p);print(p);last=''
    for a,f in enumerate(F):
        if f['n'][0]=='*' and 'stop' in f['n'] and f['n']!=last:
            o='  %-9s'%f['n']
            for g in F[a+24:a+110:14]:
                b=g['b'];o+=' %5.1f/%5.1f'%(b['ltalus'][1,3]-b['pelvis'][1,3],b['rtalus'][1,3]-b['pelvis'][1,3])
            print(o)
        if f['n'][0]=='*' or 'STRAFE' in f['n']:last=f['n']
