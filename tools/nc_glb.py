"""world.glb terrain mesh -> world-space triangles (game metres: X east, Y north, Z up). glTF: int16 normalized positions * node scale + translation, glTF (x,y,z) -> game (x,-z,y)."""
import json,struct
def load(path='data/world.glb'):
    b=open(path,'rb').read();cl=struct.unpack('<I',b[12:16])[0];j=json.loads(b[20:20+cl]);off=20+cl+8
    def acc(i):
        a=j['accessors'][i];bv=j['bufferViews'][a['bufferView']];s=off+bv.get('byteOffset',0)+a.get('byteOffset',0)
        ct={5123:'H',5125:'I',5122:'h'}[a['componentType']]
        if a['type']=='VEC3':
            st=bv.get('byteStride',6);v=[];[v.extend(struct.unpack_from('<3h',b,s+k*st)) for k in range(a['count'])];return v,a   # stride 8: 2 bytes of padding per vertex
        return struct.unpack_from('<%d%s'%(a['count'],ct),b,s),a
    layers={}
    for ni,nd in enumerate(j['nodes']):
        m=j['meshes'][nd['mesh']];p=m['primitives'][0];pv,pa=acc(p['attributes']['POSITION']);iv,_=acc(p['indices'])
        sc=nd['scale'][0];tx,ty,tz=nd['translation']
        P=[]
        for k in range(0,len(pv),3):
            x,y,z=(pv[k]/32767*sc+tx,pv[k+1]/32767*sc+ty,pv[k+2]/32767*sc+tz)   # glTF space
            P.append((x,-z,y))   # game: X east, Y north, Z up
        layers[m['name']]=(P,iv)
    return layers
