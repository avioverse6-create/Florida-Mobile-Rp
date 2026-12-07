#include "world_scene_renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace florida::render {
namespace {
using Mat4=std::array<float,16>;
constexpr float kPi=3.14159265358979323846F;

Mat4 identity() {
    return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
}

Mat4 multiply(const Mat4& a,const Mat4& b) {
    Mat4 out{};
    for(int col=0;col<4;++col)
        for(int row=0;row<4;++row)
            for(int k=0;k<4;++k)
                out[static_cast<std::size_t>(col*4+row)]+=
                    a[static_cast<std::size_t>(k*4+row)]*
                    b[static_cast<std::size_t>(col*4+k)];
    return out;
}

Mat4 perspective(float fov,float aspect,float nearPlane,float farPlane) {
    Mat4 out{};
    const float f=1.0F/std::tan(fov*0.5F);
    out[0]=f/aspect;
    out[5]=f;
    out[10]=(farPlane+nearPlane)/(nearPlane-farPlane);
    out[11]=-1.0F;
    out[14]=(2.0F*farPlane*nearPlane)/(nearPlane-farPlane);
    return out;
}

std::array<float,3> normalize(std::array<float,3> v) {
    const float length=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if(length<1.0e-6F)return {0,1,0};
    return {v[0]/length,v[1]/length,v[2]/length};
}
std::array<float,3> cross(const std::array<float,3>& a,
                          const std::array<float,3>& b) {
    return {a[1]*b[2]-a[2]*b[1],
            a[2]*b[0]-a[0]*b[2],
            a[0]*b[1]-a[1]*b[0]};
}
float dot(const std::array<float,3>& a,const std::array<float,3>& b) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

Mat4 lookAt(const std::array<float,3>& eye,const std::array<float,3>& target) {
    const auto forward=normalize({target[0]-eye[0],target[1]-eye[1],target[2]-eye[2]});
    const auto side=normalize(cross(forward,{0,0,1}));
    const auto up=cross(side,forward);
    Mat4 out=identity();
    out[0]=side[0];out[4]=side[1];out[8]=side[2];
    out[1]=up[0];out[5]=up[1];out[9]=up[2];
    out[2]=-forward[0];out[6]=-forward[1];out[10]=-forward[2];
    out[12]=-dot(side,eye);out[13]=-dot(up,eye);out[14]=dot(forward,eye);
    return out;
}

Mat4 placementMatrix(const world::ObjectPlacement& p) {
    float x=p.rotationX,y=p.rotationY,z=p.rotationZ,w=p.rotationW;
    const float length=std::sqrt(x*x+y*y+z*z+w*w);
    if(length<1.0e-6F){x=y=z=0.0F;w=1.0F;}
    else{x/=length;y/=length;z/=length;w/=length;}
    Mat4 out=identity();
    out[0]=1.0F-2.0F*(y*y+z*z);
    out[1]=2.0F*(x*y+z*w);
    out[2]=2.0F*(x*z-y*w);
    out[4]=2.0F*(x*y-z*w);
    out[5]=1.0F-2.0F*(x*x+z*z);
    out[6]=2.0F*(y*z+x*w);
    out[8]=2.0F*(x*z+y*w);
    out[9]=2.0F*(y*z-x*w);
    out[10]=1.0F-2.0F*(x*x+y*y);
    out[12]=p.x;out[13]=p.y;out[14]=p.z;
    return out;
}
}

SceneRenderStats WorldSceneRenderer::render(
    const world::WorldDatabase& database,const world::WorldStreamer& streamer,
    const world::WorldAssetResolver& assetResolver,
    assets::ModelCache& cpuCache,GlesModelCache& gpuCache,
    const florida::CameraState& camera,const florida::PlayerState& player,
    int viewportWidth,int viewportHeight,std::size_t uploadBudget,
    std::size_t placementBudget) {
    SceneRenderStats stats;
    if(viewportWidth<=0||viewportHeight<=0)return stats;
    stats.queuedModels=assetResolver.requestVisibleModels(
        streamer,camera.x,camera.y,cpuCache,6000.0F,placementBudget);
    stats.gpuUploads=gpuCache.processUploads(cpuCache,uploadBudget);

    const float aspect=static_cast<float>(viewportWidth)/static_cast<float>(viewportHeight);
    const Mat4 projection=perspective(60.0F*kPi/180.0F,aspect,0.15F,6500.0F);
    const std::array<float,3> eye{camera.x,camera.y,camera.z};
    const std::array<float,3> target{player.x,player.y,player.z+1.0F};
    const Mat4 view=lookAt(eye,target);
    const Mat4 viewProjection=multiply(projection,view);

    const auto visible=streamer.visiblePlacements(camera.x,camera.y,6000.0F,placementBudget);
    const auto& placements=database.placements();
    for(const auto index:visible) {
        if(index>=placements.size())continue;
        const auto& placement=placements[index];
        if(placement.modelId<0||!placement.interior.empty())continue;
        const float dx=placement.x-player.x,dy=placement.y-player.y;
        const float distanceSquared=dx*dx+dy*dy;
        if(placement.isLod&&placement.lodParentIndex>=0&&
           static_cast<std::size_t>(placement.lodParentIndex)<placements.size()) {
            const auto& parent=placements[static_cast<std::size_t>(placement.lodParentIndex)];
            const auto* definition=database.findModel(parent.modelId);
            const float switchDistance=definition&&definition->drawDistance>0
                ?std::clamp(static_cast<float>(definition->drawDistance),90.0F,6000.0F):2500.0F;
            if(distanceSquared<switchDistance*switchDistance)continue;
        }
        if(placement.lodPlacementIndex>=0) {
            const auto* definition=database.findModel(placement.modelId);
            const float switchDistance=definition&&definition->drawDistance>0
                ?std::clamp(static_cast<float>(definition->drawDistance),90.0F,6000.0F):2500.0F;
            if(distanceSquared>=switchDistance*switchDistance)continue;
        }
        const Mat4 mvp=multiply(viewProjection,placementMatrix(placement));
        ++stats.visiblePlacements;
        if(gpuCache.draw(static_cast<std::uint64_t>(placement.modelId),mvp))
            ++stats.submittedPlacements;
    }
    return stats;
}

} // namespace florida::render
