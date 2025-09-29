#pragma once

#include <stdint.h>

#include <glm/glm.hpp>

#include "shared/Utils.h"
#include "shared/UtilsMath.h"

constexpr const uint32_t kMaxLODs = 8;

enum MaterialFlags{
    sMaterialFlags_CastShadow = 0x1,
    sMaterialFlags_ReceiveShadow = 0x2,
    sMaterialFlags_Transparent = 0x4,
};

struct Material{
    vec4 emissiveFactor = vec4(0, 0, 0, 0);
    vec4 baseColorFactor = vec4(1, 1, 1, 1);
    float roughness = 1.0f;
    float transparencyFactor = 1.0f;
    float alphaTest = 1.0f;
    float metallicFactor = 1.0f;

    // index into MeshData::textureFiles
    int baseColorTexture = -1;
    int emissiveTexture  = -1;
    int normalTexture    = -1;
    int opacityTexture   = -1;
    uint32_t flags       = sMaterialFlags_CastShadow | sMaterialFlags_ReceiveShadow;
};

struct Mesh final{
    uint32_t lodCount = 1;
    uint32_t indexOffset = 0;
    uint32_t vertexOffset = 0;

    uint32_t vertexCount = 0;    // 此网格中的总顶点数
    uint32_t materialID = 0;    // 能够引用存储在其他地方的任何材质数据

    uint32_t lodOffset[kMaxLODs + 1] = {0};    // 每个 LOD 的起始位置偏移量都存储在 lodOffset 数组中
    // 不存储每个 LOD 的索引数量，而是定义了一个辅助函数，通过使用各个偏移量来计算该数量
    uint32_t getLODIndicesCount(uint32_t lod) const {
        return lod < lodCount ? lodOffset[lod + 1] - lodOffset[lod] : 0;
    }
};

struct MeshFileHeader {
  // 完整性检验
  uint32_t magicValue = 0x12345678;
  uint32_t meshCount = 0;
  uint32_t indexDataSize = 0;
  uint32_t vertexDataSize = 0;
};

struct MeshData{
    lvk::VertexInput streams = {};
    std::vector<uint32_t> indexData;
    std::vector<uint8_t> vertexData;
    std::vector<Mesh> meshes;    // 完整网格

    std::vector<BoundingBox> boxes;

    std::vector<Material> materials;
    std::vector<std::string> textureFiles;

    MeshFileHeader getMeshFileHeader() const
    {
        return {
            .meshCount      = (uint32_t)meshes.size(),
            .indexDataSize  = (uint32_t)(indexData.size() * sizeof(uint32_t)),
            .vertexDataSize = (uint32_t)vertexData.size(),
        };
    }
};

bool isMeshDataValid(const char* fileName);
bool isMeshMaterialsValid(const char* fileName);
bool isMeshHierarchyValid(const char* fileName);
MeshFileHeader loadMeshData(const char* meshFile, MeshData& out);
void saveMeshData(const char* fileName, const MeshData& m);
void saveMeshDataMaterials(const char* fileName, const MeshData& m);
void loadMeshDataMaterials(const char* fileName, MeshData& out);

void recalculateBoundingBoxes(MeshData& m);

// use to write values into MeshData::vertexData
template <typename T> inline void put(std::vector<uint8_t>& v, const T& value)
{
  const size_t pos = v.size();
  v.resize(v.size() + sizeof(value));
  memcpy(v.data() + pos, &value, sizeof(value));
}

MeshFileHeader mergeMeshData(MeshData& m, const std::vector<MeshData*> md);

