#include "model_asset_loader.h"

#include <algorithm>
#include <utility>

namespace florida::assets {

bool ModelAssetLoader::load(const ModelAssetPair& files,const ArchiveStore& archives,
    LoadedModel& output,ModelLoadReport& report,std::string* error) const {
    output={};report={};
    if(!files.hasGeometry) {
        if(error)*error="Model has no resolved DFF archive entry";
        return false;
    }
    const auto dffBytes=archives.read(files.geometry);
    if(dffBytes.empty()) {
        if(error)*error="Resolved DFF entry is unavailable or empty";
        return false;
    }
    DffDecoder dffDecoder;
    if(!dffDecoder.decode(dffBytes,output.frames,output.geometries,
        output.atomics,output.dffReport,error)) return false;
    report.geometryDecoded=true;
    report.warnings.insert(report.warnings.end(),
        output.dffReport.warnings.begin(),output.dffReport.warnings.end());

    if(files.hasTextureDictionary) {
        const auto txdBytes=archives.read(files.textureDictionary);
        if(!txdBytes.empty()) {
            TxdDecoder txdDecoder;
            std::string txdError;
            if(txdDecoder.decode(txdBytes,output.textures,output.txdReport,&txdError)) {
                report.texturesDecoded=output.txdReport.decodedTopMips>0;
                report.warnings.insert(report.warnings.end(),
                    output.txdReport.warnings.begin(),output.txdReport.warnings.end());
            } else report.warnings.push_back("TXD decode unavailable: "+txdError);
        } else report.warnings.emplace_back("Resolved TXD entry is unavailable or empty");
    } else report.warnings.emplace_back("Model has no resolved TXD dictionary");

    MaterialResolver resolver;
    for(const auto& geometry:output.geometries) {
        std::vector<ResolvedMaterial> resolved;
        MaterialResolveReport materialReport;
        std::string materialError;
        if(!resolver.resolve(geometry,output.textures,resolved,materialReport,&materialError)) {
            if(error)*error=materialError;
            output={};report={};
            return false;
        }
        const auto expected=std::max<std::size_t>(1U,std::max<std::size_t>(geometry.materialCount,geometry.materials.size()));
        resolved.resize(expected);
        output.materials.insert(output.materials.end(),resolved.begin(),resolved.end());
        output.materialReport.materialCount+=materialReport.materialCount;
        output.materialReport.textureMatches+=materialReport.textureMatches;
        output.materialReport.maskMatches+=materialReport.maskMatches;
        output.materialReport.missingTextures+=materialReport.missingTextures;
        report.warnings.insert(report.warnings.end(),
            materialReport.warnings.begin(),materialReport.warnings.end());
    }

    render::DffMeshBuilder builder;
    if(!builder.build(output.frames,output.geometries,output.atomics,
        output.vertices,output.indices,output.ranges,output.meshReport,error)) {
        output={};report={};
        return false;
    }
    report.meshBuilt=!output.indices.empty();
    report.warnings.insert(report.warnings.end(),
        output.meshReport.warnings.begin(),output.meshReport.warnings.end());
    if(!report.meshBuilt)
        report.warnings.emplace_back("DFF decoded, but produced no drawable triangle indices");
    return true;
}

} // namespace florida::assets
