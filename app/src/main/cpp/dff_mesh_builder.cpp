#include "dff_mesh_builder.h"

#include <cmath>
#include <limits>

namespace florida::render {
namespace {

using Vec3 = std::array<float, 3>;

Vec3 add(const Vec3& a, const Vec3& b) {
    return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
}
Vec3 sub(const Vec3& a, const Vec3& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
Vec3 mul(const Vec3& a, float s) {
    return {a[0] * s, a[1] * s, a[2] * s};
}
Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]};
}
Vec3 normalize(const Vec3& v) {
    const float lengthSquared = v[0]*v[0] + v[1]*v[1] + v[2]*v[2];
    if (!std::isfinite(lengthSquared) || lengthSquared <= 1.0e-20F)
        return {0.0F, 0.0F, 1.0F};
    const float inv = 1.0F / std::sqrt(lengthSquared);
    return mul(v, inv);
}

// RenderWare frame basis is stored as right, up, at vectors followed by position.
Vec3 transformPoint(const assets::DffFrame& frame, const Vec3& p) {
    const auto& b = frame.basis;
    return {
        b[0]*p[0] + b[3]*p[1] + b[6]*p[2] + frame.position[0],
        b[1]*p[0] + b[4]*p[1] + b[7]*p[2] + frame.position[1],
        b[2]*p[0] + b[5]*p[1] + b[8]*p[2] + frame.position[2]
    };
}
Vec3 transformNormal(const assets::DffFrame& frame, const Vec3& n) {
    const auto& b = frame.basis;
    return normalize({
        b[0]*n[0] + b[3]*n[1] + b[6]*n[2],
        b[1]*n[0] + b[4]*n[1] + b[7]*n[2],
        b[2]*n[0] + b[5]*n[1] + b[8]*n[2]
    });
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
    vertices.clear();
    indices.clear();
    ranges.clear();
    report = {};
    report.sourceAtomics = atomics.size();

    for (const auto& atomic : atomics) {
        if (atomic.frameIndex < 0 ||
            static_cast<std::size_t>(atomic.frameIndex) >= frames.size() ||
            atomic.geometryIndex < 0 ||
            static_cast<std::size_t>(atomic.geometryIndex) >= geometries.size()) {
            report.warnings.emplace_back("Skipped atomic with invalid frame/geometry reference");
            continue;
        }
        const auto& frame = frames[static_cast<std::size_t>(atomic.frameIndex)];
        const auto& geometry = geometries[static_cast<std::size_t>(atomic.geometryIndex)];
        if (geometry.vertices.empty() || geometry.triangles.empty()) {
            report.warnings.emplace_back("Skipped empty geometry");
            continue;
        }
        if (vertices.size() > std::numeric_limits<std::uint32_t>::max() -
                                  geometry.vertices.size()) {
            if (error) *error = "Combined mesh exceeds 32-bit index range";
            return false;
        }

        const std::size_t baseVertex = vertices.size();
        const std::size_t firstIndex = indices.size();
        vertices.reserve(vertices.size() + geometry.vertices.size());
        for (const auto& source : geometry.vertices) {
            MeshVertex vertex;
            vertex.position = transformPoint(frame, source.position);
            vertex.uv = source.uv;
            if (source.hasNormal) {
                vertex.normal = transformNormal(frame, source.normal);
            } else {
                vertex.normal = {0.0F, 0.0F, 0.0F};
            }
            vertices.push_back(vertex);
        }

        for (const auto& triangle : geometry.triangles) {
            if (triangle.v1 >= geometry.vertices.size() ||
                triangle.v2 >= geometry.vertices.size() ||
                triangle.v3 >= geometry.vertices.size()) {
                if (error) *error = "Geometry contains an out-of-range triangle index";
                return false;
            }
            indices.push_back(static_cast<std::uint32_t>(baseVertex + triangle.v1));
            indices.push_back(static_cast<std::uint32_t>(baseVertex + triangle.v2));
            indices.push_back(static_cast<std::uint32_t>(baseVertex + triangle.v3));

            if (!geometry.vertices[triangle.v1].hasNormal ||
                !geometry.vertices[triangle.v2].hasNormal ||
                !geometry.vertices[triangle.v3].hasNormal) {
                const Vec3 a = vertices[baseVertex + triangle.v1].position;
                const Vec3 b = vertices[baseVertex + triangle.v2].position;
                const Vec3 c = vertices[baseVertex + triangle.v3].position;
                const Vec3 faceNormal = cross(sub(b, a), sub(c, a));
                for (const auto local : {triangle.v1, triangle.v2, triangle.v3}) {
                    if (geometry.vertices[local].hasNormal) continue;
                    auto& normal = vertices[baseVertex + local].normal;
                    normal = add(normal, faceNormal);
                }
            }
        }

        for (std::size_t i = baseVertex; i < vertices.size(); ++i) {
            const auto& original = geometry.vertices[i - baseVertex];
            if (!original.hasNormal) {
                vertices[i].normal = normalize(vertices[i].normal);
                ++report.generatedNormals;
            }
        }
        ranges.push_back({firstIndex, indices.size() - firstIndex,
                          atomic.frameIndex, atomic.geometryIndex});
        ++report.builtMeshes;
    }

    report.vertices = vertices.size();
    report.indices = indices.size();
    return true;
}

} // namespace florida::render
