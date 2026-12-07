#include "txd_decoder.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>

namespace florida::assets {
namespace {
constexpr std::uint32_t kStruct = 0x01U;
constexpr std::uint32_t kTextureDictionary = 0x16U;
constexpr std::uint32_t kNativeTexture = 0x15U;
constexpr std::uint32_t kDxt1 = 0x31545844U;
constexpr std::uint32_t kDxt3 = 0x33545844U;
constexpr std::uint32_t kDxt5 = 0x35545844U;
constexpr std::uint32_t kMaxDimension = 16384U;
constexpr std::uint64_t kMaxPixels = 64ULL * 1024ULL * 1024ULL;

std::uint32_t u32(const std::byte* p) {
    return std::to_integer<std::uint32_t>(p[0]) |
        (std::to_integer<std::uint32_t>(p[1]) << 8U) |
        (std::to_integer<std::uint32_t>(p[2]) << 16U) |
        (std::to_integer<std::uint32_t>(p[3]) << 24U);
}
std::uint16_t u16(const std::byte* p) {
    return static_cast<std::uint16_t>(std::to_integer<unsigned>(p[0]) |
        (std::to_integer<unsigned>(p[1]) << 8U));
}
std::string fixedString(const std::byte* p, std::size_t size) {
    std::size_t length = 0;
    while (length < size && p[length] != std::byte{0}) ++length;
    return std::string(reinterpret_cast<const char*>(p), length);
}
struct Color { int r, g, b, a; };
Color rgb565(std::uint16_t value) {
    const int r = (value >> 11U) & 31;
    const int g = (value >> 5U) & 63;
    const int b = value & 31;
    return {(r * 255 + 15) / 31, (g * 255 + 31) / 63, (b * 255 + 15) / 31, 255};
}
void writeColor(std::vector<std::byte>& out, std::uint32_t width,
                std::uint32_t height, std::uint32_t x, std::uint32_t y, Color c) {
    if (x >= width || y >= height) return;
    const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 4U;
    out[i] = static_cast<std::byte>(c.r);
    out[i + 1U] = static_cast<std::byte>(c.g);
    out[i + 2U] = static_cast<std::byte>(c.b);
    out[i + 3U] = static_cast<std::byte>(c.a);
}
void colorPalette(std::uint16_t c0, std::uint16_t c1, bool forceFour, Color* p) {
    p[0] = rgb565(c0); p[1] = rgb565(c1);
    if (c0 > c1 || forceFour) {
        p[2] = {(2*p[0].r+p[1].r)/3,(2*p[0].g+p[1].g)/3,(2*p[0].b+p[1].b)/3,255};
        p[3] = {(p[0].r+2*p[1].r)/3,(p[0].g+2*p[1].g)/3,(p[0].b+2*p[1].b)/3,255};
    } else {
        p[2] = {(p[0].r+p[1].r)/2,(p[0].g+p[1].g)/2,(p[0].b+p[1].b)/2,255};
        p[3] = {0,0,0,0};
    }
}
bool decodeDxt(const std::byte* src, std::size_t srcSize, TxdTexture& texture) {
    const std::uint32_t w = texture.width, h = texture.height;
    const std::uint32_t blocksX = (w + 3U) / 4U, blocksY = (h + 3U) / 4U;
    const std::size_t blockBytes = texture.compression == TextureCompression::Dxt1 ? 8U : 16U;
    const std::uint64_t required = static_cast<std::uint64_t>(blocksX) * blocksY * blockBytes;
    if (required > srcSize) return false;
    texture.rgba.assign(static_cast<std::size_t>(w) * h * 4U, std::byte{0});
    for (std::uint32_t by = 0; by < blocksY; ++by) for (std::uint32_t bx = 0; bx < blocksX; ++bx) {
        const auto* block = src + (static_cast<std::size_t>(by) * blocksX + bx) * blockBytes;
        const std::byte* colorBlock = block + (texture.compression == TextureCompression::Dxt1 ? 0U : 8U);
        const auto c0 = u16(colorBlock), c1 = u16(colorBlock + 2U);
        Color palette[4]; colorPalette(c0,c1,texture.compression != TextureCompression::Dxt1,palette);
        const std::uint32_t indices = u32(colorBlock + 4U);
        std::array<int,16> alpha{}; alpha.fill(255);
        if (texture.compression == TextureCompression::Dxt3) {
            for (int i=0;i<16;++i) {
                const unsigned nibble=(std::to_integer<unsigned>(block[i/2]) >> ((i&1)*4)) & 15U;
                alpha[i]=static_cast<int>(nibble*17U);
            }
        } else if (texture.compression == TextureCompression::Dxt5) {
            const int a0=std::to_integer<unsigned>(block[0]), a1=std::to_integer<unsigned>(block[1]);
            int ap[8]={a0,a1};
            if(a0>a1) for(int i=1;i<=6;++i) ap[i+1]=((7-i)*a0+i*a1)/7;
            else { for(int i=1;i<=4;++i) ap[i+1]=((5-i)*a0+i*a1)/5; ap[6]=0; ap[7]=255; }
            std::uint64_t bits=0;
            for(int i=0;i<6;++i) bits |= static_cast<std::uint64_t>(std::to_integer<unsigned>(block[2+i])) << (8*i);
            for(int i=0;i<16;++i) alpha[i]=ap[(bits>>(3*i))&7U];
        }
        for (std::uint32_t py=0;py<4U;++py) for(std::uint32_t px=0;px<4U;++px) {
            const unsigned i=py*4U+px, ci=(indices>>(2U*i))&3U;
            Color c=palette[ci]; c.a=alpha[i];
            writeColor(texture.rgba,w,h,bx*4U+px,by*4U+py,c);
        }
    }
    return true;
}
bool parseNative(const RwChunk& native, std::span<const std::byte> bytes,
                 TxdTexture& out, std::string& warning) {
    const RwChunk* st=nullptr;
    for(const auto& child:native.children) if(child.type==kStruct) { st=&child; break; }
    if(!st || st->payloadOffset>bytes.size() || st->payloadSize>bytes.size()-st->payloadOffset ||
       st->payloadSize<104U) { warning="Skipped native texture with truncated/unsupported header"; return false; }
    const auto* p=bytes.data()+st->payloadOffset;
    out.platformId=u32(p);
    out.name=fixedString(p+8U,32U); out.maskName=fixedString(p+40U,32U);
    out.rasterFormat=u32(p+72U);
    const auto d3dFormat=u32(p+76U);
    out.width=u32(p+80U); out.height=u32(p+84U); out.depth=u32(p+88U);
    out.mipLevels=u32(p+92U);
    if(out.width==0U || out.height==0U || out.width>kMaxDimension || out.height>kMaxDimension ||
       static_cast<std::uint64_t>(out.width)*out.height>kMaxPixels) {
        warning="Skipped texture with invalid or excessive dimensions"; return false;
    }
    // This layout is the common D3D9 native-texture header. Other platform IDs
    // are retained as metadata but are not interpreted as D3D9 pixel payloads.
    if(out.platformId!=9U) { warning="Native texture platform is not D3D9; raster retained as metadata only"; return true; }
    if(d3dFormat==kDxt1) out.compression=TextureCompression::Dxt1;
    else if(d3dFormat==kDxt3) out.compression=TextureCompression::Dxt3;
    else if(d3dFormat==kDxt5) out.compression=TextureCompression::Dxt5;
    else { warning="Unsupported D3D9 raster format; texture metadata retained"; return true; }
    const std::size_t pixelOffset=104U;
    if(!decodeDxt(p+pixelOffset,st->payloadSize-pixelOffset,out)) {
        warning="Compressed top mip is truncated"; out.rgba.clear(); return false;
    }
    return true;
}
}
bool TxdDecoder::decode(std::span<const std::byte> bytes, std::vector<TxdTexture>& textures,
                        TxdDecodeReport& report, std::string* error) const {
    textures.clear(); report={};
    RwChunkReader reader; std::vector<RwChunk> roots;
    if(!reader.parse(bytes,roots,error)) return false;
    const RwChunk* dictionary=nullptr;
    for(const auto& root:roots) if(root.type==kTextureDictionary) { dictionary=&root; break; }
    if(!dictionary) { if(error) *error="RenderWare texture dictionary chunk not found"; return false; }
    for(const auto& child:dictionary->children) {
        if(child.type!=kNativeTexture) continue;
        TxdTexture texture; std::string warning;
        if(parseNative(child,bytes,texture,warning)) {
            if(!texture.rgba.empty()) ++report.decodedTopMips;
            textures.push_back(std::move(texture));
        }
        if(!warning.empty()) report.warnings.push_back(std::move(warning));
    }
    report.textureCount=textures.size();
    return !textures.empty();
}
} // namespace florida::assets
