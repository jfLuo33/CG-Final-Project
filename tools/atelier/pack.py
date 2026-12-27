"""Convert Blender Y-up OBJ through Assimp. Usage: python pack.py atelier-build assets/atelier.mesh"""
from pathlib import Path
import math, struct, sys
import assimp_py as ai

def clean_triangles(mesh):
    # Occasionally the triangulator fans a collinear set of glyph-outline
    # vertices into a zero-area triangle. Never feed those to the rasteriser.
    ids, p = mesh.indices, mesh.vertices
    for k in range(0,mesh.num_indices,3):
        i,j,h = ids[k:k+3]
        x,y,z = p[3*i:3*i+3]
        a,b,c = p[3*j]-x,p[3*j+1]-y,p[3*j+2]-z
        d,e,f = p[3*h]-x,p[3*h+1]-y,p[3*h+2]-z
        area = (b*f-c*e)**2 + (c*d-a*f)**2 + (a*e-b*d)**2
        if area > 1.e-16:
            yield i
            yield j
            yield h

def convert(path, out):
    flags = ai.Process_Triangulate | ai.Process_JoinIdenticalVertices | ai.Process_GenNormals
    scene = ai.import_file(str(path), flags)
    out.write(struct.pack('<16sI',path.stem.encode('ascii'),len(scene.meshes)))
    total = 0
    min_y, max_y = 1e3,-1e3
    for mesh in scene.meshes:
        shader, rgb = scene.materials[mesh.material_index]['NAME'].split('_')
        if len(shader)>15 or len(rgb)!=6:
            raise ValueError('Invalid material in '+path.name)
        uv = mesh.texcoords[0] if mesh.texcoords else None
        if uv is not None:
            assert mesh.num_uv_components[0] == 2
        points, normals = mesh.vertices, mesh.normals
        n = mesh.num_vertices
        assert mesh.num_indices == 3*mesh.num_faces and max(mesh.indices)<n and n>0
        indices = list(clean_triangles(mesh))
        assert indices
        out.write(struct.pack('<16sIII',shader.encode('ascii'),int(rgb,16),n,len(indices)))
        for i in range(n):
            j = i*3
            x,y,z = points[j:j+3]
            u,v,w = normals[j:j+3]
            s,t = uv[2*i:2*i+2] if uv is not None else (0.,0.)
            if not (.97 < u*u+v*v+w*w < 1.03 and abs(x)<120 and abs(z)<120 and -.5<y<28
                    and math.isfinite(s+t)):
                raise ValueError((path.name,mesh.name,i,x,y,z,u,v,w))
            min_y,max_y=min(min_y,y),max(max_y,y)
            out.write(struct.pack('<8f',x,y,z,u,v,w,s,t))
        out.write(struct.pack('<%dI'%len(indices),*indices))
        total+=len(indices)//3
    print('%-12s %7d triangles  %4d batches   %.3f .. %.3f m'%(path.stem,total,len(scene.meshes),min_y,max_y))
    return total

def pack(source, dest):
    paths=sorted(source.glob('*_near.obj'))+sorted(source.glob('*_far.obj'))
    assert paths and len(paths)<=16
    counts={}
    tmp = dest.with_suffix('.tmp')
    with open(tmp,'wb') as out:
        out.write(struct.pack('<8sI',b'SYSUOBJ1',len(paths)))
        for path in paths:
            counts[path.stem]=convert(path,out)
    for name,count in counts.items():
        if name.endswith('_far'):
            assert 0<count<counts[name[:-4]+'_near']
    tmp.replace(dest)

if __name__=='__main__':
    pack(Path(sys.argv[1]),Path(sys.argv[2]))
