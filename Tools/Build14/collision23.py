"""Approximate static collision proxies from original rendered object meshes."""
import math, struct
import numpy as np

class CollisionExport:
    def __init__(self): self.boxes=[]; self.counts={}
    def add(self, ref, parts, m, tree=False):
        name=ref.lower()
        if tree:
            if any(s in name for s in ('bush','shrub','sedge','grass')): return
            # Trunk only; foliage is non-solid. Scale from original transform.
            x,y,z=map(float,m[3]); scale=max(.15,min(4.,float(np.linalg.norm(m[0]))))
            self.boxes.append((x,z,y-.2,y+3*scale,.23*scale,.23*scale,1.,0.));kind='tree'
        else:
            if not parts: return
            v=np.concatenate([v[:,:3] for v,_,_ in parts]); p=v@m[:3]+m[3]
            if not np.isfinite(p).all(): return
            y0,y1=float(p[:,1].min()),float(p[:,1].max())
            if y1-y0<.35:return
            a=m[0,[0,2]].astype(float);l=np.linalg.norm(a)
            if l<1e-5:a=np.array([1.,0.])
            else:a/=l
            b=np.array([-a[1],a[0]]);q=p[:,[0,2]];u=q@a;w=q@b
            hu=(u.max()-u.min())*.5;hv=(w.max()-w.min())*.5
            if max(hu,hv)<.3:return
            if max(hu,hv)>100:
                self.counts['skipped_large']=self.counts.get('skipped_large',0)+1;return
            c=a*(u.max()+u.min())*.5+b*(w.max()+w.min())*.5
            self.boxes.append((float(c[0]),float(c[1]),y0,y1,max(.09,float(hu)),max(.09,float(hv)),float(a[0]),float(a[1])))
            kind='model'
        self.counts[kind]=self.counts.get(kind,0)+1
        return len(self.boxes)-1
    def write(self,path):
        if len(self.boxes)>20000: raise ValueError('collision count exceeds limit')
        path.write_bytes(struct.pack('>4sI',b'HCL1',len(self.boxes))+b''.join(struct.pack('>8f',*b) for b in self.boxes))
        return {'boxes':len(self.boxes),'bytes':8+32*len(self.boxes),'types':self.counts,'mode':'per-instance oriented bounds; approximate trunk only; no destruction'}
