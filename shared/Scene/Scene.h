#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>
#include <glm/ext.hpp>

using glm::mat4;

constexpr const int MAX_NODE_LEVEL = 16;

struct Hierarchy{
    int parent = -1;
    int firstChild = -1;
    int nextSibling = -1;
    int lastSibling = -1;
    int level = 0;
};

struct Scene{
    std::vector<mat4> localTransform;
    std::vector<mat4> globalTransform;
    std::vector<Hierarchy> hierarchy;
    std::unordered_map<uint32_t, uint32_t> meshForNode;
    std::unordered_map<uint32_t, uint32_t> materialForNode;
    std::unordered_map<uint32_t, uint32_t> nameForNode;
    std::vector<std::string> nodeNames;
    std::vector<std::string> materialNames;

    std::vector<int> changedAtThisFrame[MAX_NODE_LEVEL];  // 需要重新计算其全局变换的节点列表
};

int addNode(Scene& scene, int parent, int level);
void saveScene(const char* fileName, const Scene& scene);
void loadScene(const char* fileName, Scene& scene);

bool recalculateGlobalTransforms(Scene& scene);

void markAsChanged(Scene& scene, int node);

inline std::string getNodeName(const Scene& scene, int node)
{
    int strID = scene.nameForNode.contains(node) ? scene.nameForNode.at(node) : -1;
    return (strID > -1) ? scene.nodeNames[strID] : std::string();
}

void deleteSceneNodes(Scene& scene, const std::vector<uint32_t>& nodesToDelete);

void mergeScenes(
    Scene& scene, const std::vector<Scene*>& scenes, const std::vector<glm::mat4>& rootTransforms, const std::vector<uint32_t>& meshCounts,
    bool mergeMeshes, bool mergeMaterials);