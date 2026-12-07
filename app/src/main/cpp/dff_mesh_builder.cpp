#include "dff_mesh_builder.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace florida::render {
namespace {
using Vec3 = std::array<float, 3>;
struct Transform {
    // Column-major 3x3 basis, matching the RenderWare right/up/at vectors.
    std::array<float, 9> basis{};
    Vec3 position{};
};
Vec3 add(const Vec3& a, const Vec3& b) {
    return {a[0]+b[0], a[1]+b[1], a[2]+b[2]};
}
Vec3 sub(const Vec3& a, const Vec3& b) {
    return {a[0]-b[0], a[1]-b[1], a[2]-b[2]};
}
Vec3 mul(const Vec3& a, float s) { return {a[0]*s,a[1]*s,a[2]*s}; }
Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
Vec3 normalize(const Vec3& v) {
    const float l2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
    if (!std::isfinite(l2)||l2<=1.0e-20F) return {0,0,1};
    return mul(v,1.0F/std::sqrt(l2));
}
Vec3 rotate(const Transform& t,const Vec3& v) {
    const auto& m=t.basis;
    return {m[0]*v[0]+m[3]*v[1]+m[6]*v[2],
            m[1]*v[0]+m[4]*v[1]+m[7]*v[2],
            m[2]*v[0]+m[5]*v[1]+m[8]*v[2]};
}
Vec3 point(const Transform& t,const Vec3& v) { return add(rotate(t,v),t.position); }
Transform compose(const Transform& parent,const Transform& local) {
    Transform out;
    for (int col=0;col<3;++col) {
        const Vec3 v{local.basis[col*3],local.basis[col*3+1],local.basis[col*3+2]};
        const Vec3 r=rotate(parent,v);
        for(int row=0;row<3;++row) out.basis[col*3+row]=r[row];
    }
    out.position=point(parent,local.position);
    return out;
}
Vec3 normal(const Transform& t,const Vec3& n) {
    // Inverse-transpose of the world basis; fall back to rotation for singular bases.
    const auto& m=t.basis;
    const float a=m[0],b=m[3],c=m[6],d=m[1],e=m[4],f=m[7],g=m[2],h=m[5],i=m[8];
    const float A=e*i-f*h, B=c*h-b*i, C=b*f-c*e;
    const float det=a*A+d*B+g*C;
    if (!std::isfinite(det)||std::abs(det)<1.0e-12F) return normalize(rotate(t,n));
    const float inv=1.0F/det;
    // Cofactor matrix times n is inverse-transpose times n.
    return normalize({
        (A*n[0]+(f*g-d*i)*n[1]+(d*h-e*g)*n[2])*inv,
        (B*n[0]+(a*i-c*g)*n[1]+(c*d-a*f)*n[2])*inv,
        (C*n[0]+(b*g-a*h)*n[1]+(a*e-b*d)*n[2])*inv
    });
}
bool buildWorldTransforms(const std::vector<assets::DffFrame>& frames,
                          std::vector<Transform>& world,
                          std::vector<std::string>& warnings) {
    world.resize(frames.size());
    std::vector<unsigned char> state(frames.size(),0);
    for(std::size_t root=0;root<frames.size();++root) {
        std::vector<std::size_t> chain;
        std::size_t current=root;
        while(state[current]==0) {
            state[current]=1;
            chain.push_back(current);
            const auto parent=frames[current].parent;
            if(parent<0) break;
            if(static_cast<std::size_t>(parent)>=frames.size()) {
                warnings.emplace_back("Frame has an out-of-range parent; treated as a root");
                break;
            }
            current=static_cast<std::size_t>(parent);
            if(state[current]==1) {
                warnings.emplace_back("Frame hierarchy cycle detected; cyclic parent link ignored");
                break;
            }
            if(state[current]==2) break;
        }
        while(!chain.empty()) {
            const auto index=chain.back(); chain.pop_back();
            const auto& src=frames[index];
            Transform local{src.basis,src.position};
            const auto parent=src.parent;
            if(parent>=0 && static_cast<std::size_t>(parent)<frames.size() &&
               static_cast<std::size_t>(parent)!=index && state[static_cast<std::size_t>(parent)]==2) {
                // A detected cycle is broken at the frame whose parent is still being visited.
                bool cyclic=false;
                for(const auto member:chain) if(member==static_cast<std::size_t>(parent)) cyclic=true;
                world[index]=cyclic?local:compose(world[static_cast<std::size_t>(parent)],local);
            } else world[index]=local;
            state[index]=2;
        }
    }
    return true;
}
}

bool DffMeshBuilder::build(
    const std::vector<assets::DffFrame>& frames,
    const std::vector<assets::DffGeometry>& geometries,
    const std::vector<assets::DffAtomic>& atomics,
    std::vector<MeshVertex>& vertices,
    std::vector<std::uint32_t>& indices,
    std::vector<MeshRange>& ranges,
    MeshBuildReport& report,
    std::string* error) const {
    vertices.clear(); indices.clear(); ranges.clear(); report={};
    report.sourceAtomics=atomics.size();
    std::vector<Transform> worldFrames;
    buildWorldTransforms(frames,worldFrames,report.warnings);
    std::vector<std::uint32_t> materialOffsets(geometries.size(),0U);
    std::uint64_t nextMaterial=0;
    for(std::size_t i=0;i<geometries.size();++i) {
        if(nextMaterial>std::numeric_limits<std::uint32_t>::max()) {
            if(error)*error="Combined material table exceeds 32-bit index range";
            return false;
        }
        materialOffsets[i]=static_cast<std::uint32_t>(nextMaterial);
        nextMaterial+=std::max<std::size_t>(1U,std::max<std::size_t>(geometries[i].materialCount,geometries[i].materials.size()));
    }
    if(nextMaterial>static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max())+1ULL) {
        if(error)*error="Combined material table exceeds 32-bit index range";
        return false;
    }

    for(const auto& atomic:atomics) {
        if(atomic.frameIndex<0||static_cast<std::size_t>(atomic.frameIndex)>=frames.size()||
           atomic.geometryIndex<0||static_cast<std::size_t>(atomic.geometryIndex)>=geometries.size()) {
            report.warnings.emplace_back("Skipped atomic with invalid frame/geometry reference"); continue;
        }
        const auto frameIndex=static_cast<std::size_t>(atomic.frameIndex);
        const auto& transform=worldFrames[frameIndex];
        const auto& geometry=geometries[static_cast<std::size_t>(atomic.geometryIndex)];
        if(geometry.vertices.empty()||geometry.triangles.empty()) {
            report.warnings.emplace_back("Skipped empty geometry"); continue;
        }
        if(vertices.size()>std::numeric_limits<std::uint32_t>::max()-geometry.vertices.size()) {
            if(error)*error="Combined mesh exceeds 32-bit index range"; return false;
        }
        const std::size_t base=vertices.size();
        vertices.reserve(vertices.size()+geometry.vertices.size());
        for(const auto& src:geometry.vertices) {
            MeshVertex v;
            v.position=point(transform,src.position); v.uv=src.uv;
            v.normal=src.hasNormal?normal(transform,src.normal):Vec3{0,0,0};
            vertices.push_back(v);
        }

        // Stable material grouping keeps each draw range contiguous while retaining triangle order within a material.
        std::vector<std::vector<const assets::DffGeometry::Triangle*>> groups(
            std::max<std::size_t>(1,std::max<std::size_t>(geometry.materialCount,geometry.materials.size())));
        for(const auto& tri:geometry.triangles) {
            if(tri.v1>=geometry.vertices.size()||tri.v2>=geometry.vertices.size()||
               tri.v3>=geometry.vertices.size()) {
                if(error)*error="Geometry contains an out-of-range triangle index"; return false;
            }
            std::size_t material=tri.material;
            if(material>=groups.size()) {
                report.warnings.emplace_back("Triangle material index is out of range; using material zero");
                material=0;
            }
            groups[material].push_back(&tri);
        }
        for(std::size_t material=0;material<groups.size();++material) {
            if(groups[material].empty()) continue;
            const std::size_t first=indices.size();
            for(const auto* tri:groups[material]) {
                const std::uint16_t ids[3]={tri->v1,tri->v2,tri->v3};
                for(const auto id:ids) indices.push_back(static_cast<std::uint32_t>(base+id));
                if(!geometry.vertices[tri->v1].hasNormal||
                   !geometry.vertices[tri->v2].hasNormal||
                   !geometry.vertices[tri->v3].hasNormal) {
                    const Vec3 a=vertices[base+tri->v1].position;
                    const Vec3 b=vertices[base+tri->v2].position;
                    const Vec3 c=vertices[base+tri->v3].position;
                    const Vec3 face=cross(sub(b,a),sub(c,a));
                    for(const auto id:ids) if(!geometry.vertices[id].hasNormal)
                        vertices[base+id].normal=add(vertices[base+id].normal,face);
                }
            }
            ranges.push_back({first,indices.size()-first,atomic.frameIndex,
                              atomic.geometryIndex,materialOffsets[static_cast<std::size_t>(atomic.geometryIndex)]+static_cast<std::uint32_t>(material)});
            ++report.materialRanges;
        }
        for(std::size_t v=0;v<geometry.vertices.size();++v) if(!geometry.vertices[v].hasNormal) {
            vertices[base+v].normal=normalize(vertices[base+v].normal);
            ++report.generatedNormals;
        }
        ++report.builtMeshes;
    }
    report.vertices=vertices.size(); report.indices=indices.size();
    return true;
}
} // namespace florida::render
