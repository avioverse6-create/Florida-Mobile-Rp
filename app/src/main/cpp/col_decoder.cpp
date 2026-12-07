#include "col_decoder.h"

#include <cmath>
#include <cstring>
#include <limits>

namespace florida::assets {
namespace {
std::uint32_t read32(const std::byte* p) {
    return std::to_integer<std::uint32_t>(p[0]) |
        (std::to_integer<std::uint32_t>(p[1]) << 8U) |
        (std::to_integer<std::uint32_t>(p[2]) << 16U) |
        (std::to_integer<std::uint32_t>(p[3]) << 24U);
}
std::uint16_t read16(const std::byte* p) {
    return static_cast<std::uint16_t>(std::to_integer<unsigned>(p[0]) |
        (std::to_integer<unsigned>(p[1]) << 8U));
}
float readFloat(const std::byte* p) {
    const auto bits = read32(p);
    float v = 0.0F;
    std::memcpy(&v, &bits, sizeof(v));
    return v;
}
bool readVec3(const std::byte* p, std::array<float,3>& v) {
    for (std::size_t i=0;i<3;++i) {
        v[i]=readFloat(p+i*4U);
        if (!std::isfinite(v[i])) return false;
    }
    return true;
}
bool inRange(std::size_t offset, std::size_t amount, std::size_t total) {
    return offset<=total && amount<=total-offset;
}
}
bool ColDecoder::decode(std::span<const std::byte> bytes, std::vector<ColModel>& models,
                        ColDecodeReport& report, std::string* error) const {
    models.clear(); report={};
    auto fail=[&](const char* msg){ if(error)*error=msg; return false; };
    std::size_t cursor=0;
    while(cursor<bytes.size()) {
        if(!inRange(cursor, 32U, bytes.size())) return fail("COL model header is truncated");
        const auto* h=bytes.data()+cursor;
        std::size_t nameLength=0;
        while(nameLength<22U && h[nameLength]!=std::byte{0}) ++nameLength;
        ColModel model;
        model.name.assign(reinterpret_cast<const char*>(h),nameLength);
        const std::uint16_t modelId=read16(h+22U);
        (void)modelId;
        const std::uint32_t dataSize=read32(h+24U);
        model.version=read32(h+28U);
        const std::size_t dataStart=cursor+32U;
        if(!inRange(dataStart,dataSize,bytes.size())) return fail("COL model data exceeds file bounds");
        const auto* p=bytes.data()+dataStart;
        const std::size_t end=dataStart+dataSize;
        if(dataSize<40U) return fail("COL model payload is shorter than its bounds header");
        if(!readVec3(p,model.boundsMinimum) || !readVec3(p+12U,model.boundsMaximum))
            return fail("COL model bounds contain non-finite coordinates");
        const std::uint16_t sphereCount=read16(p+24U);
        const std::uint16_t boxCount=read16(p+26U);
        const std::uint16_t faceCount=read16(p+28U);
        const std::uint16_t lineCount=read16(p+30U);
        const std::uint32_t flags=read32(p+32U);
        (void)lineCount;
        std::size_t pos=40U;
        const std::uint64_t sphereBytes=static_cast<std::uint64_t>(sphereCount)*20U;
        const std::uint64_t boxBytes=static_cast<std::uint64_t>(boxCount)*28U;
        if(sphereBytes+boxBytes>dataSize-pos) return fail("COL primitive arrays exceed payload bounds");
        model.spheres.reserve(sphereCount);
        for(std::uint32_t i=0;i<sphereCount;++i,pos+=20U) {
            ColSphere s;
            if(!readVec3(p+pos,s.center)) return fail("COL sphere has invalid center");
            s.radius=readFloat(p+pos+12U);
            if(!std::isfinite(s.radius)||s.radius<0.0F) return fail("COL sphere radius is invalid");
            s.surface=std::to_integer<std::uint8_t>(p[pos+16U]);
            model.spheres.push_back(s);
        }
        model.boxes.reserve(boxCount);
        for(std::uint32_t i=0;i<boxCount;++i,pos+=28U) {
            ColBox b;
            if(!readVec3(p+pos,b.minimum)||!readVec3(p+pos+12U,b.maximum))
                return fail("COL box has invalid coordinates");
            b.surface=std::to_integer<std::uint8_t>(p[pos+24U]);
            model.boxes.push_back(b);
        }
        const bool hasVertices=(flags&1U)!=0U;
        const bool hasFaceGroups=(flags&2U)!=0U;
        if(hasVertices) {
            if(pos>end-dataStart || static_cast<std::uint64_t>(faceCount)*12U>dataSize-pos)
                return fail("COL face groups exceed payload bounds");
            // COL2/3 store the vertex count immediately after primitive arrays.
            if(!inRange(dataStart+pos,4U,end)) return fail("COL vertex count is truncated");
            const std::uint32_t vertexCount=read32(p+pos); pos+=4U;
            if(vertexCount>2'000'000U || static_cast<std::uint64_t>(vertexCount)*6U>dataSize-pos)
                return fail("COL vertex array exceeds safe bounds");
            model.vertices.reserve(vertexCount);
            for(std::uint32_t i=0;i<vertexCount;++i,pos+=6U) {
                std::array<float,3> v{};
                for(std::size_t axis=0;axis<3;++axis) {
                    const auto raw=static_cast<std::int16_t>(read16(p+pos+axis*2U));
                    v[axis]=static_cast<float>(raw)/128.0F;
                }
                model.vertices.push_back(v);
            }
            if(hasFaceGroups) {
                if(static_cast<std::uint64_t>(faceCount)*8U>dataSize-pos)
                    return fail("COL triangle array exceeds payload bounds");
                model.triangles.reserve(faceCount);
                for(std::uint32_t i=0;i<faceCount;++i,pos+=8U) {
                    ColTriangle t;
                    t.a=read16(p+pos); t.b=read16(p+pos+2U);
                    t.c=read16(p+pos+4U);
                    t.surface=std::to_integer<std::uint8_t>(p[pos+6U]);
                    if(t.a>=vertexCount||t.b>=vertexCount||t.c>=vertexCount)
                        return fail("COL triangle references a missing vertex");
                    model.triangles.push_back(t);
                }
            }
        }
        if(pos>dataSize) return fail("COL parser advanced beyond model payload");
        models.push_back(std::move(model));
        cursor=end;
        if(models.size()>100000U) return fail("COL archive contains too many models");
    }
    report.models=models.size();
    for(const auto& model:models) {
        report.vertices+=model.vertices.size();
        report.triangles+=model.triangles.size();
    }
    return !models.empty();
}
} // namespace florida::assets
