#!/usr/bin/env python3
"""shaders.py FOLDER: runs the finished chip code of the shaders (the *.bin files build.sh makes) step by step with random
numbers, and compares the results with the maths they are meant to do. Half numbers are good for about 0.001."""
import struct, sys, numpy as np
U=lambda f,*a:struct.unpack(f,*a)
class Prog:
    def __init__(s,path):
        d=open(path,'rb').read(); s.d=d
        m,v,s.kind,size,code,n,par,pc,cc,con,strs=U('>IHHIIIIHHII',d[:36]); assert m==0x52535853 and size==len(d),(path,size,len(d))
        s.code=d[code:code+n]; st=lambda o:d[strs+o:d.index(b'\0',strs+o)].decode() if strs+o<len(d) else ''
        s.par={}
        for i in range(pc):
            nm,sem,dv,uo,uc,ix,ty,ro,co,res,var,fl,pn=U('>IIIIHHBBBBBBh',d[par+28*i:par+28*i+28]); name=st(nm)
            s.par[name]=dict(index=ix,res=res,cols=co,rows=ro,var=var,flags=fl,off=[U('>I',d[uo+4*k:uo+4*k+4])[0] for k in range(uc)] if uo else [])
        s.con={U('>I',d[con+20*i:con+20*i+4])[0]:np.array(U('>4f',d[con+20*i+4:con+20*i+20])) for i in range(cc)}
        s.flags=d[36+11] if s.kind==2 else 0
SW=lambda w,sh:[(w>>(sh+2*k))&3 for k in range(4)]
def fragment(p,attr,tex,uni):
    code=bytearray(p.code)
    for name,v in uni.items():
        q=p.par.get(name)
        if not q: raise SystemExit('no '+name)
        assert q['cols']==3 and q['rows']==0,(name,q); assert q['off'],name+' is not used'
        for o in q['off']:
            for k in range(3): w=U('>I',struct.pack('>f',v[k]))[0]; struct.pack_into('>I',code,o+4*k,(w>>16|w<<16)&0xffffffff)
    mem=np.zeros(48*16,'u1'); cc=np.zeros(4); pc=0; steps=0; reads=0
    def rd(n,h): return (mem[8*n:8*n+8].view('<f2') if h else mem[16*n:16*n+16].view('<f4')).astype('f8')
    while 1:
        w=[(x>>16|x<<16)&0xffffffff for x in U('>4I',bytes(code[pc:pc+16]))]; pc+=16; steps+=1; a,b,c,e=w
        op=a>>24&63; dst=a>>1&63; h=a>>7&1; mask=[a>>9+k&1 for k in range(4)]; used=any((x&3)==2 for x in (b,c,e)[:{1:1,0x10:1,0x11:1,0x1c:1,0x1d:1,0x26:2,0x17:1,0x39:1,0x1a:1,0x1b:1,2:2,3:2,5:2,6:2,0x38:2,8:2,9:2,10:2,11:2,12:2,13:2,14:2,15:2}.get(op,3)]); K=None
        assert not c>>31,'branch %x'%op
        test={0:lambda x:False,1:lambda x:x<0,2:lambda x:x==0,3:lambda x:x<=0,4:lambda x:x>0,5:lambda x:x!=0,6:lambda x:x>=0,7:lambda x:True}[b>>18&7]; go=[test(cc[(b>>21+2*k)&3]) for k in range(4)]
        if used: K=np.array([U('>f',struct.pack('>I',(x>>16|x<<16)&0xffffffff))[0] for x in U('>4I',bytes(code[pc:pc+16]))]); pc+=16
        def src(x,k):
            t=x&3; v=rd(x>>2&63,x>>8&1) if t==0 else attr[a>>13&15] if t==1 else K; v=np.array([v[i] for i in SW(x,9)],'f8')
            if (x>>29&1) if k==0 else (x>>18&1): v=abs(v)
            return -v if x>>17&1 else v
        s=[lambda x=x,k=k:src(x,k) for k,x in enumerate((b,c,e))]
        dot=lambda n:np.full(4,(s[0]()[:n]*s[1]()[:n]).sum())
        if op in (0,0x3d,0x3e): r=None  # The last two only wait
        elif op==1: r=s[0]()
        elif op==2: r=s[0]()*s[1]()
        elif op==3: r=s[0]()+s[1]()
        elif op==4: r=s[0]()*s[1]()+s[2]()
        elif op==5: r=dot(3)
        elif op==6: r=dot(4)
        elif op==0x38: r=dot(2)
        elif op==0x2e: r=dot(2)+s[2]()[0]
        elif op==8: r=np.minimum(s[0](),s[1]())
        elif op==9: r=np.maximum(s[0](),s[1]())
        elif 10<=op<=15: x,y=s[0](),s[1](); r={10:x<y,11:x>=y,12:x<=y,13:x>y,14:x!=y,15:x==y}[op]*1.
        elif op==0x10: r=s[0]()-np.floor(s[0]())
        elif op==0x11: r=np.floor(s[0]())
        elif op==0x17: r=tex(a>>17&15,s[0]()); reads+=1
        elif op==0x1a: r=np.full(4,1/s[0]()[0])
        elif op==0x1b: r=np.full(4,1/np.sqrt(abs(s[0]()[0])))
        elif op==0x1c: r=np.full(4,2.**s[0]()[0])
        elif op==0x1d: r=np.full(4,np.log2(max(s[0]()[0],1e-38)))
        elif op==0x26: r=np.full(4,max(s[0]()[0],0.)**s[1]()[0])
        elif op==0x1f: x=s[0](); r=x*s[1]()+(1-x)*s[2]()
        elif op==0x39: v=s[0](); r=v/np.sqrt((v[:3]**2).sum())
        elif op==0x3a: r=s[0]()/s[1]()[0]
        elif op==0x3b: r=s[0]()/np.sqrt(s[1]()[0])
        else: raise SystemExit('step %x not known'%op)
        if r is not None:
            r=r*[1,2,4,8,1,.5,.25,.125][c>>28&7]
            if a>>31: r=np.clip(r,0,1)
            if (a>>22&3)==2: r=np.clip(r,-2,2) # fixed
            if a>>8&1:
                for k in range(4):
                    if mask[k] and go[k]: cc[k]=r[k]
            if not a>>30&1:
                for k in range(4):
                    if mask[k] and go[k]:
                        if h: mem[8*dst+2*k:8*dst+2*k+2]=np.frombuffer(np.float16(r[k]).tobytes(),'u1')
                        else: mem[16*dst+4*k:16*dst+4*k+4]=np.frombuffer(np.float32(r[k]).tobytes(),'u1')
        if a&1: break
    return rd(0,p.flags&4),steps,reads
def vertex(p,inp,uni):
    C={k:v.copy() for k,v in p.con.items()}
    for name,v in uni.items():
        q=p.par.get(name); assert q and q['res']==1,(name,q); C.setdefault(q['index'],np.zeros(4))[:]=v
    T=np.zeros((64,4)); O={}; pc=0
    while 1:
        a,b,c,d=U('>4I',p.code[pc:pc+16]); pc+=16
        assert (a>>10&7)==7 and not d>>1&1 and not a>>27&1,'condition or index'
        def src(k):
            w=((b&255)<<9|c>>23, c>>6&0x1ffff, (c&63)<<11|d>>21)[k]; t=w&3; v=T[w>>2&63] if t==1 else inp[b>>8&15] if t==2 else C[b>>12&1023]
            v=np.array([v[w>>s_&3] for s_ in (14,12,10,8)]); v=abs(v) if a>>21+k&1 else v; return -v if w>>16&1 else v
        ve,sc=b>>22&31,b>>27; R=S=None
        if ve: R={1:lambda:src(0),2:lambda:src(0)*src(1),3:lambda:src(0)+src(2),4:lambda:src(0)*src(1)+src(2),5:lambda:np.full(4,(src(0)[:3]*src(1)[:3]).sum()),6:lambda:np.full(4,(src(0)[:3]*src(1)[:3]).sum()+src(1)[3]),7:lambda:np.full(4,(src(0)*src(1)).sum()),9:lambda:np.minimum(src(0),src(1)),10:lambda:np.maximum(src(0),src(1)),11:lambda:(src(0)<src(1))*1.,12:lambda:(src(0)>=src(1))*1.}[ve]()
        if sc: S={1:lambda:src(2),2:lambda:np.full(4,1/src(2)[0]),4:lambda:np.full(4,1/np.sqrt(abs(src(2)[0]))),13:lambda:np.full(4,np.log2(max(abs(src(2)[0]),1e-38))),14:lambda:np.full(4,2.**src(2)[0])}[sc]()
        out,dst=a>>30&1,d>>2&31
        for r,to,sh,mine in ((R,a>>15&63,13,out),(S,d>>7&63,17,not out)):
            if r is None: continue
            if a>>26&1: r=np.clip(r,0,1)
            m=[d>>(sh+3-k)&1 for k in range(4)]
            for k in range(4):
                if m[k]:
                    if to!=63: T[to][k]=r[k]
                    if mine and dst!=31: O.setdefault(dst,np.zeros(4))[k]=r[k]
        if d&1: break
    return O,pc//16
def main(folder):
    g=np.random.default_rng(5); dot=lambda a,b:float((np.asarray(a)[:3]*np.asarray(b)[:3]).sum()); sat=lambda x:min(1,max(0,x)); bad=0
    six=('plain','edged','map','near','nearedged','nearlayered','portrait'); shaded=tuple(n+'-'+w for w in('shade','lamp','both','rich','whole') for n in six)+tuple(n+'-'+w for w in('thin','boththin','richthin','wholethin') for n in six[:3])
    F={n:Prog('%s/%s-fragment.bin'%(folder,n)) for n in six+shaded+('dome','cloud','cast','small','soft','lens','crease','lay','move','ui','glow')}; V={n:Prog('%s/%s-vertex.bin'%(folder,n)) for n in ('map','near','map-shade','near-shade','map-lamp','near-lamp','map-both','near-both','dome','cloud','cast','post','move','ui','glow')}
    worst={}
    for turn in range(400):
        A={4+k:g.uniform(-1,1,4) for k in range(8)}; at=A[4]=g.uniform(0,1,4); lit=A[5]=g.uniform(0,1,4); how=A[6]=np.array([g.uniform(0,1),g.uniform(0,1),g.uniform(0,2),g.uniform(-1,1)]); mist=A[7]=np.append(g.uniform(0,.5,3),g.uniform(-.5,1.5)); lit[3]*=g.uniform(0,4)
        how[1] = turn % 2  # The second pair is either a mask or the second surface.
        U3={k:g.uniform(.2,1.5,3) for k in ('sunlight','below','rise')}; GL=g.uniform(.2,1.5,3); bright=g.uniform(0,1,4)
        shadow=g.uniform(0,1,4)
        for n,p in F.items():
            q={v['index']:k for k,v in p.par.items() if v['res']==2}
            if n in('cast','small','soft','lens','crease','lay','move'): # What is done to a finished picture: any smooth picture will do, looked up where it should be.
                step=g.uniform(-.01,.01,4); step[2]=g.uniform(0,1); way=g.uniform(-.05,.05,4); B={4:np.append(at[:2],step[:2]),5:step,6:way}; wave={k:(g.uniform(0,1,4),g.uniform(-9,9,(4,2))) for k in ('base','second','mask')}
                pic=lambda k,uv:wave[k][0]*(.6+.4*np.sin(wave[k][1]@np.asarray(uv)[:2])); out,steps,reads=fragment(p,B,lambda u,c:pic(q[u],c),{}); P=lambda k,x,y:pic(k,at[:2]+step[:2]*np.array([x,y]))
                if n=='cast': want=P('base',0,0)
                elif n=='lay': want=sum(P('base',x,y) for x in (-1,1) for y in (-1,1))/4
                elif n=='crease': # A floor and a wall that meet, seen from somewhere: one over the distance is the larger one of two planes.
                    at[:2]=g.uniform(.2,.8,2); step=B[5]=np.array([g.uniform(.4,.6),g.uniform(.7,1.),g.uniform(0,1),1/42]); base_=g.uniform(.05,.5); k1,k2=g.uniform(-.5,.5,(2,2)); here=lambda uv:max(.004,base_+max(k1@(uv-at[:2]),k2@(uv-at[:2])+g0))
                    g0=g.uniform(-.01,.01)
                    def deep(u,c):
                        d=(10-here(np.asarray(c)[:2]))/9.99983333; z=int(round(d*16777215)); return np.array([z>>8&255,z&255,0,z>>16&255])/255.
                    out,steps,reads=fragment(p,{4:np.append(at[:2],0*at[:2]),5:step},deep,{}); h0=here(at[:2]); r_=np.minimum(step[:2]*h0*.36,[.025,.0444444]); tot=0
                    for w_ in((1,.12),(.38,.62),(-.28,.96),(-.52,.3)):
                        pair=[(here(at[:2]+sg*r_*np.array(w_))-h0)/h0**2 for sg in (1,-1)]
                        weight=sat(2-3*max(map(abs,pair)))
                        tot+=sat(sum(pair)*weight*3.6-.07)/4
                    want=np.append(1-np.array([.78,.72,.62])*tot*sat((h0-step[3])*30)*step[2],1.)
                elif n=='small': c4=[P('base',x,y) for x in(-1,1) for y in(-1,1)]; want=np.append(sum(c[:3]*c[3] for c in c4)/4,sum(c[3] for c in c4)/4)
                elif n=='soft': want=P('base',0,0)*.227+(P('base',1.3846,1.3846)+P('base',-1.3846,-1.3846))*.3162+(P('base',3.2308,3.2308)+P('base',-3.2308,-3.2308))*.0703
                elif n=='move':
                    t,b=P('base',0,0),P('mask',0,0); f=sat(t[3]*1.02-.02)*step[2]; k=sat(3.3333*f); w=b[:3]/max(b[3],.02)
                    m=sum(pic('second',at[:2]+way[:2]*v+step[:2]*np.array([x,y])*k) for v,x,y in((-.5,-.5,-1.5),(-.3,1.5,-.5),(-.1,0,0),(.1,0,0),(.3,.5,1.5),(.5,-1.5,.5)))[:3]/6; want=np.append(m+(w-m)*sat(1.4286*f-.4286),1.)
                else:
                    t,b=P('base',0,0),P('mask',0,0); m=sum(P('second',x,y) for x,y in((-.5,-1.5),(1.5,-.5),(.5,1.5),(-1.5,.5)))*.2+t*.2; f=sat(t[3]*1.02-.02)*step[2]; w=b[:3]/max(b[3],.02); c=t[:3]+(m[:3]-t[:3])*sat(3.3333*f); want=np.append(c+(w-c)*sat(1.4286*f-.4286),1.)
                off=abs(out-want).max()/max(1,abs(want).max()); worst[n]=max(worst.get(n,(0,))[0],off),steps,reads; continue
            if n in('ui','glow'):
                X=g.uniform(0,1,4)
                def one(u,c): assert q[u]=='base' and abs(c[:2]-at[:2]).max()<1e-3; return X
                out,steps,reads=fragment(p,A,one,{}); want=X*lit if n=='ui' else np.append(lit[:3]*(X[:3]+.35),X[3]); off=abs(out-want).max()/max(1,abs(want).max()); worst[n]=max(worst.get(n,(0,))[0],off),steps,reads; continue
            if n=='dome':
                way,sun=A[5],A[6]/np.linalg.norm(A[6][:3]); B={**A,6:sun,7:np.append(A[7][:3],g.uniform(1,256))}
                if turn%2: B[5]=way=sun*3+g.uniform(-.2,.2,4)
                out,steps,reads=fragment(p,B,None,{}); want=np.append(A[4][:3]+B[7][:3]*sat(dot(way,sun)/np.linalg.norm(way[:3]))**B[7][3],1.); off=abs(out-want).max(); worst[n]=max(worst.get(n,(0,))[0],off),steps,reads; continue
            if n=='cloud':
                X={k:g.uniform(0,1,4) for k in ('base','bump')}; B={**A,6:g.uniform(0,1,4)}
                def look(u,c): k=q[u]; assert abs(c[:2]-(at[:2] if k=='base' else at[2:4])).max()<1e-3; return X[k]
                out,steps,reads=fragment(p,B,look,{}); N=X['bump'][:2]-.5+(X['base'][:2]-.5)*B[6][3]; want=np.append(B[6][:3]+lit[:3]*sat((N@A[7][:2])*1.6+.55),X['base'][3]*lit[3]); off=abs(out-want).max(); worst[n]=max(worst.get(n,(0,))[0],off),steps,reads; continue
            X={k:g.uniform(0,1,4) for k in ('base','second','mask','bump','bump2','shine')}; seen=[]
            # Where the shadow is looked up: in and out of the near square, and beyond the wide one.
            kind,_,suf=n.partition('-'); rich=suf in('rich','whole','richthin','wholethin'); shade=suf in('shade','both','thin','boththin') or rich; thin='thin' in suf; lampy=suf in('lamp','both','boththin','whole','wholethin'); near=kind.startswith('near') or kind=='portrait'; C=dict(A); s=1.; glim=0.
            if shade: spot=np.array([.25,.5,0])+np.array([.25,.5,0])*g.uniform(-1,1,3)*(1. if turn%3 else 9.); spot[2]=g.uniform(0,1); pair=g.uniform(0,1,2); C[11 if near else 9]=np.append(spot,0); s=(shadow[:2].mean() if thin else shadow.mean())*(pair.mean() if rich and not thin else 1); sunny=C[8]=C[8] if near else np.append(g.uniform(0,1,3),0)
            if lampy:
                hang=np.array([g.uniform(-.2,1.2),g.integers(-1,5)+g.uniform(.01,.99),g.uniform(0,1)]); share=np.clip(1-abs((hang[1]%1)*3-np.arange(4)),0,1); glim=float(bright@share)
                if near: C[8]=np.append(C[8][:3],hang[0]); C[9]=np.append(C[9][:3],hang[1]); C[10]=np.append(C[10][:3],hang[2])
                else: C[10]=np.append(hang,0); C[11]=np.append(g.uniform(0,1,3),0)
            def tex(u,c):
                k=q[u]; seen.append(k)
                if k=='bright': assert abs(c[:2]-[(sat(hang[0])+np.floor(hang[1]))/4,hang[2]]).max()<1e-3,('lamps looked up in the wrong place',c,hang); return bright
                if rich and k in('cast','folk'):
                    i=seen.count(k)-1; p2=spot[:2]-[.25,.5]; far=max(abs(p2[0])*4,abs(p2[1])*2); mid=np.array([.5+p2[0]*2/9,.5+p2[1]/3]); wide=np.array([max(5/6+p2[0]*2/27,.667),.5+p2[1]/9])
                    uv=.5+p2*[4,2] if k=='folk' else wide if far>2.9 else mid if thin or far>=.97 else np.array([1/6+p2[0]*2/3,.5+p2[1]])
                    offs=((-.0006,-.0003),(.0006,.0003)) if k=='folk' else ((-.00013,-.0004),(.00013,.0004)) if thin else ((-.00024,-.00024),(.00008,-.00072),(.00024,.00024),(-.00008,.00072))
                    assert abs(c[2]-spot[2])<1e-3 and min(abs(c[:2]-uv-np.array(o)).max() for o in offs)<4e-5,('fine shadow in the wrong place',k,c,uv,far); return np.full(4,pair[i] if k=='folk' else shadow[i])
                if k=='cast' and thin:
                    i=seen.count('cast')-1; uv=np.array([max(.75+(spot[0]-.25)/8,.5005),.5+(spot[1]-.5)/8]); assert abs(c[2]-spot[2])<1e-3 and min(abs(c[:2]-uv-np.array(o)).max() for o in((-.0002,-.0004),(.0002,.0004)))<3e-5,('thin shadow in the wrong place',c,uv); return np.full(4,shadow[i])
                if k=='cast':
                    i=seen.count('cast')-1; uv=spot[:2].copy()
                    if max(abs(uv[0]-.25)*4,abs(uv[1]-.5)*2)>.97: uv=np.array([max(.75+(uv[0]-.25)/8,.5005),.5+(uv[1]-.5)/8])
                    assert abs(c[2]-spot[2])<1e-3 and min(abs(c[:2]-uv-np.array(o)).max() for o in((-.00036,-.00024),(.00012,-.00072),(.00036,.00024),(-.00012,.00072)))<3e-5,('shadow looked up in the wrong place',c,uv); return np.full(4,shadow[i])
                want=at[2:4] if k=='mask' or (k in ('second','bump2') and not how[1]) else C[4][:2]; assert abs(c[:2]-want).max()<1e-3,('looks up in the wrong place',n,k,c,at); return X[k]
            if kind=='portrait':
                C[6]=how.copy(); C[6][1]=-(turn%3)
                if turn%12==1:  # Put the light on the iris. Random directions rarely hit the narrow highlight.
                    X['shine'][[0,2]]=[1,0]
                    X['bump'][:2]=.5
                    C[10]=C[10].copy(); C[10][:3]=[0,0,1]
                    C[4]=at.copy(); C[4][:2]=[.44,.30]
            out,steps,reads=fragment(p,C,tex,{**U3,**({'glowing':GL} if lampy else {})} if near else {})
            t=X['base'].copy(); m=X['mask'][0]; edge=1.
            if kind in('map','nearlayered'): edge=1+(m-1)*how[1]; part=how[0]*edge; t[:3]=t[:3]+(X['second'][:3]-t[:3])*part
            if kind in('edged','nearedged'): edge=m
            if not near: t[:3]=t[:3]*(lit[:3]+(sunny[:3]*s if shade else 0)+(C[11][:3]*glim if lampy else 0))/lit[:3]
            if near:
                b=X['bump'][:2].copy()
                if kind=='nearlayered': b+=(X['bump2'][:2]-b)*part
                b=(b-.5)*how[2]; N=[b[0],b[1],1-b[0]**2-b[1]**2]
                if kind=='portrait' and C[6][1]<0: N[2]=np.sqrt(max(.0001,N[2]))
                skin=kind=='portrait' and C[6][1]==-1
                hair=kind=='portrait' and C[6][1]==-2
                sun=sat(dot(N,C[8])+(.06 if skin else 0))*(.46 if skin else .74 if hair else 1)
                op=dot(N,A[9])*.5+.5; L=U3['below']+U3['rise']*op+U3['sunlight']*s*sun+GL*glim*(.56+.44*op); t[:3]=t[:3]*L
                if kind in ('near','portrait'):
                    h=C[10][:3]/np.linalg.norm(C[10][:3]); a=sat(dot(N,h)/np.linalg.norm(N)); shine=X['shine'][0]; gloss=a**16
                    if C[6][1]<0:
                        soft=.20*a**8 if skin else .48*a**4*(1-h[1]**2)**8
                        eye=sat(shine-X["shine"][2]) if skin else 0
                        gloss=soft*(1-eye)
                        t[:3]+=U3["sunlight"]*s*eye*.58*X["shine"][1]*a**160
                        if skin:
                            spot=C[4][:2]-[.44,.30]-.18*h[:2]
                            t[:3]+=.2176*sat(1-130*(spot@spot))*eye*L
                    t[:3]+=U3['sunlight']*s*shine*gloss
            want=np.append(t[:3]*lit[:3]+mist[:3],sat(t[3]*lit[3]*edge+how[3])*max(mist[3],.02)); off=abs(out-want).max()/max(1,abs(want).max()); worst[n]=max(worst.get(n,(0,))[0],off),steps,reads
        # corners
        p_=g.uniform(-1,1,4); n_=g.uniform(0,1,4); c_=g.uniform(0,1,4); a_=g.uniform(-3,3,4); b_=g.uniform(0,1,4); N=n_[:3]*2-1
        un={k:g.uniform(-1,1,4) for k in ('r0','r1','r2','r3','sun','up','tint','sky','glow','sunlight','below','rise','eye','size','west','east','drift','cut','l0','l1','l2','step','g0','g1','g2','lamp')}; un['kind']=np.array([1,1,.01,0]); un['r3']=np.array([1,1,1,20*g.uniform(.2,5)]); un['eye']=un['eye']*20; un['lamp'][3]=g.uniform(-.5,6)
        o=np.append(p_[:3],1); pos=np.array([un['r%d'%k]@o for k in range(4)]); un['haze']=np.array([g.uniform(0,3),g.uniform(.01,.2),g.uniform(.25,2),g.uniform(.3,1)]); sh=un['haze'][3]*max(sat((pos[3]-un['haze'][0])*un['haze'][1]),1e-5)**un['haze'][2]; end=sat(pos[3]*.01)**8; edge=un['west']+(un['east']-un['west'])*sat(pos[0]/max(pos[3],1)*.5+.5)
        for n,p in V.items():
            un['kind'][0]=turn%2 if n.startswith('near') else 1
            names=[k for k in un if k in p.par and p.par[k]['res']==1]; O,steps=vertex(p,{0:p_,2:n_,3:c_,8:a_,9:b_},{k:un[k] for k in names})
            W={0:pos,7:a_}
            suf=n.partition('-')[2]; shade=suf in('shade','both'); lampy=suf in('lamp','both'); Q=np.append(pos[[0,1,3]]*(1-.7/max(pos[3],1.4)),1); hang=[un['g%d'%k]@Q for k in range(3)]; where=[un['l%d'%k]@o for k in range(3)]
            if n.startswith('map'):
                D=un['sunlight'][:3]*max(0,dot(N,un['sun'])); L=un['below'][:3]+un['rise'][:3]*(.5+.5*dot(N,un['up']))+(0 if shade else D); W[8]=np.append((c_[:3]*un['tint'][:3]*L+un['glow'][:3])*(1-sh)*(1-end),c_[3]*un['tint'][3]*un['cut'][0]); W[9]=[n_[3],1,0,un['cut'][1]]; W[10]=np.append(un['sky'][:3]*sh*(1-end)+edge[:3]*end,pos[3]*un['cut'][2]+un['cut'][3])
                if shade: W[11]=c_[:3]*un['tint'][:3]*D*(1-sh)*(1-end); W[12]=where
                if lampy: W[13]=hang; W[14]=c_[:3]*un['tint'][:3]*un['lamp'][:3]*(1-sh)*(1-end)*(.78+.22*dot(N,un['up']))*sat(un['lamp'][3]-pos[3]*.05)
            elif n=='cast': W={0:where+[1],7:a_}
            elif n=='post': W={0:[p_[0],p_[1],0,1],7:[p_[0]*.5+.5,.5-.5*p_[1],un['step'][0],un['step'][1]],8:un['step']}
            elif n=='move': W={0:[p_[0],p_[1],p_[2],1],7:[p_[0]*.5+.5,.5-.5*p_[1],un['step'][0],un['step'][1]],8:un['step'],9:a_}
            elif n=='ui': W={0:o,7:a_,8:c_}
            elif n=='glow': o2=np.append(p_[:3]+N*un['glow'][3],1); v=un['eye'][:3]-p_[:3]; e=1-abs(dot(N,v/np.linalg.norm(v))); W={0:[un['r%d'%k]@o2 for k in range(4)],7:a_,8:np.append(un['glow'][:3]*(un['kind'][0]+un['kind'][1]*e*e),1)}
            elif n=='dome': W={0:pos,7:c_,8:o[:3],9:un['sun'],10:un['glow']}
            elif n=='cloud': v=b_*2-1; u=np.cross(v[:3],N); W={0:pos,7:a_+un['drift'],8:np.append(un['tint'][:3],un['tint'][3]*c_[3]),9:un['glow'],10:[dot(u,un['sun']),dot(v,un['sun'])]}
            else:
                v=b_*2-1; u=np.cross(v[:3],N)*v[3]; e=un['eye'][:3]-p_[:3]*un['size'][:3]; h=e/np.linalg.norm(e)+un['sun'][:3]
                W[8]=np.append(c_[:3]*un['tint'][:3]*(1-sh),c_[3]*un['tint'][3]*un['cut'][0]); W[9]=[n_[3]*un['kind'][0],1,2*(sat((90-pos[3])/37.5) if turn%2 else sat((30-pos[3])*.08)),un['cut'][1]]; W[10]=np.append(un['sky'][:3]*sh,pos[3]*un['cut'][2]+un['cut'][3])
                if shade: W[14]=where
                for k,z in ((11,un['sun']),(12,un['up']),(13,h)): W[k]=[dot(u,z),dot(v,z),dot(N,z)]+([hang[k-11]] if lampy else [])
            off=max(abs(O[k][:len(w)]-np.array(w)).max()/max(1,abs(np.array(w)).max()) for k,w in W.items()); worst[n+' corners']=max(worst.get(n+' corners',(0,))[0],off),steps,''
    for k,(w,s,r) in worst.items(): print('%-22s %2d steps %s  furthest off %.5f %s'%(k,s,'%s reads'%r if r!='' else '       ',w,'' if w<.02 else '  <<<< WRONG')); bad+=w>=.02
    return int(bad)
if __name__=='__main__': sys.exit(main(sys.argv[1]))
