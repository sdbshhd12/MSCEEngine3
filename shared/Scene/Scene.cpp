#include "shared/Scene/Scene.h"
#include "shared/Utils.h"

#include <algorithm>
#include <numeric>

int addNode(Scene& scene, int parent, int level){
    const int node = (int)scene.hierarchy.size();
    scene.localTransform.push_back(mat4(1.0f));
    scene.globalTransform.push_back(mat4(1.0f));
    scene.hierarchy.push_back({ .parent = parent});

    // 如果存在父节点，我们就会更新其第一个子节点的引用，并且可能还会更新另一个节点的下一个兄弟节点的引用。
    if(parent > -1){
        const int s = scene.hierarchy[parent].firstChild;
        if(s == -1){  // 如果父节点没有子节点（s == -1）
            scene.hierarchy[parent].firstChild = node;  //将新节点设为父节点的第一个子节点
            scene.hierarchy[node].lastSibling = node;  // 将新节点设为自己的最后一个兄弟节点（因为它是唯一的子节点）
        }
        else {
            int dest = scene.hierarchy[s].lastSibling;  // 获取第一个子节点的 lastSibling 引用
            if(dest <= -1){  // 如果 lastSibling 无效（<= -1），则遍历兄弟链表找到真正的最后一个兄弟节点
                for(dest = s; scene.hierarchy[dest].nextSibling!=-1; dest = scene.hierarchy[dest].nextSibling);
            }
            scene.hierarchy[dest].nextSibling = node;  // 将新节点添加到兄弟链表的末尾
            scene.hierarchy[s].lastSibling = node;  // 更新第一个子节点的 lastSibling 引用，指向新节点
        }
        scene.hierarchy[node].level = level;
        scene.hierarchy[node].nextSibling = -1;
        scene.hierarchy[node].firstChild = -1;
    }
    return node;
}

// ---- save and load ----

void saveMap(FILE* f, const std::unordered_map<uint32_t, uint32_t>& map){
    std::vector<uint32_t> ms;
    ms.reserve(map.size() * 2);
    for(const auto& m : map){
        ms.push_back(m.first);
        ms.push_back(m.second);
    }
    const uint32_t sz = static_cast<uint32_t>(ms.size());
    fwrite(&sz, sizeof(sz), 1, f);
    fwrite(ms.data(), sizeof(uint32_t), ms.size(), f);
}

void loadMap(FILE* f, std::unordered_map<uint32_t, uint32_t>& map){
    std::vector<uint32_t> ms;
    uint32_t sz = 0;    // 个数

    fread(&sz, 1, sizeof(sz), f);
    ms.resize(sz);
    fread(ms.data(), sizeof(uint32_t), sz, f);
    for(size_t i=0; i<(sz/2); ++i){
        map[ms[i*2+0]] = ms[i*2+1];
    }
}

void loadScene(const char* fileName, Scene& scene){
    FILE* f = fopen(fileName, "rb");
    uint32_t sz = 0;
    fread(&sz, sizeof(sz), 1, f);
    scene.hierarchy.resize(sz);
    scene.globalTransform.resize(sz);
    scene.localTransform.resize(sz);

    fread(scene.localTransform.data(), sizeof(glm::mat4), sz, f);
    fread(scene.globalTransform.data(), sizeof(glm::mat4), sz, f);
    fread(scene.hierarchy.data(), sizeof(Hierarchy), sz, f);

    loadMap(f, scene.materialForNode);
    loadMap(f, scene.meshForNode);

    if(!feof(f)){
        loadMap(f, scene.nameForNode);
        loadStringList(f, scene.nodeNames);
        loadStringList(f, scene.materialNames);
    }
    fclose(f);

    markAsChanged(scene, 0);
    recalculateGlobalTransforms(scene);
}

void saveScene(const char* fileName, const Scene& scene){
    FILE* f = fopen(fileName, "wb");
    const uint32_t sz = (uint32_t)scene.hierarchy.size();
    fwrite(&sz, sizeof(sz), 1, f);

    fwrite(scene.localTransform.data(), sizeof(glm::mat4), sz, f);
    fwrite(scene.globalTransform.data(), sizeof(glm::mat4), sz, f);
    fwrite(scene.hierarchy.data(), sizeof(Hierarchy), sz, f);

    saveMap(f, scene.materialForNode);
    saveMap(f, scene.meshForNode);

    if(!scene.nodeNames.empty() && !scene.nameForNode.empty()){
        saveMap(f, scene.nameForNode);
        saveStringList(f, scene.nodeNames);
        saveStringList(f, scene.materialNames);
    }
    fclose(f);
}

void markAsChanged(Scene& scene, int node){
    const int level = scene.hierarchy[node].level;
    scene.changedAtThisFrame[level].push_back(node);

    for(int s = scene.hierarchy[node].firstChild; s!=-1; s=scene.hierarchy[s].nextSibling){
        markAsChanged(scene, s);
    }
}

bool recalculateGlobalTransforms(Scene& scene){
    bool wasUpdated = false;

    // 根节点是唯一的，因为它没有父节点，并且其全局变换与局部变换完全相同。
    if(!scene.changedAtThisFrame[0].empty()){
        const int c = scene.changedAtThisFrame[0][0];
        scene.globalTransform[c] = scene.localTransform[c];
        scene.changedAtThisFrame[0].clear();
        wasUpdated = true;
    }

    for(int i=1; i<MAX_NODE_LEVEL && !scene.changedAtThisFrame[i].empty(); ++i){
        for(int c : scene.changedAtThisFrame[i]){
            int p = scene.hierarchy[c].parent;
            scene.globalTransform[c] = scene.globalTransform[p] * scene.localTransform[c];
        }
        wasUpdated |= !scene.changedAtThisFrame[i].empty();
        scene.changedAtThisFrame[i].clear();
    }

    return wasUpdated;
}

void addUniqueIdx(std::vector<uint32_t>& v, uint32_t index) {
    if (!std::binary_search(v.begin(), v.end(), index))
        v.push_back(index);
}

static void collectNodesToDelete(const Scene& scene, int node, std::vector<uint32_t>& nodes) {
    for (int n = scene.hierarchy[node].firstChild; n != -1; n = scene.hierarchy[n].nextSibling) {
        addUniqueIdx(nodes, n);
        collectNodesToDelete(scene, n, nodes);
    }
}

int findLastNonDeletedItem(const Scene& scene, const std::vector<int>& newIndices, int node) {
    
    if (node == -1)
        return -1;
    // 如果输入内容为空，则无需进行替换操作。
    // 如果未能为该节点找到合适的替换项，我们将递归地移动到被删除节点的下一个兄弟节点。
    return (newIndices[node] == -1) ? findLastNonDeletedItem(scene, newIndices, scene.hierarchy[node].nextSibling) : newIndices[node];
}

void shiftMapIndices(std::unordered_map<uint32_t, uint32_t>& items, const std::vector<int>& newIndices) {
    std::unordered_map<uint32_t, uint32_t> newItems;
    for (const auto& m : items) {
        int newIndex = newIndices[m.first];
        if (newIndex != -1)
            newItems[newIndex] = m.second;
    }
    items = newItems;
}


void deleteSceneNodes(Scene& scene, const std::vector<uint32_t>& nodesToDelete)
{
    // 0) 将所有要删除的节点加入
    auto indicesToDelete = nodesToDelete;
    for (uint32_t i : indicesToDelete)
        collectNodesToDelete(scene, i, indicesToDelete);

    // aux array with node indices to keep track of the moved ones [moved = [](node) { return (node != nodes[node]); ]
    std::vector<int> nodes(scene.hierarchy.size());
    std::iota(nodes.begin(), nodes.end(), 0);

    // 1.a) 将所有要删除的索引移动到“节点”数组的末尾
    const size_t oldSize = nodes.size();    // 保存原始的节点数量
    eraseSelected(nodes, indicesToDelete);    // 从我们的线性索引列表中删除所有索引

    // 1.b) Make a newIndices[oldIndex] mapping table
    std::vector<int> newIndices(oldSize, -1);
    for (int i = 0; i < nodes.size(); i++)
        newIndices[nodes[i]] = i;

    // 2) Replace all non-null parent/firstChild/nextSibling pointers in all the nodes by new positions
    auto nodeMover = [&scene, &newIndices](Hierarchy& h) {
        return Hierarchy{
          .parent = (h.parent != -1) ? newIndices[h.parent] : -1,
          .firstChild = findLastNonDeletedItem(scene, newIndices, h.firstChild),
          .nextSibling = findLastNonDeletedItem(scene, newIndices, h.nextSibling),
          .lastSibling = findLastNonDeletedItem(scene, newIndices, h.lastSibling),
        };
        };
    std::transform(scene.hierarchy.begin(), scene.hierarchy.end(), scene.hierarchy.begin(), nodeMover);

    // 3) Finally throw away the hierarchy items
    eraseSelected(scene.hierarchy, indicesToDelete);

    // 4) As in mergeScenes() routine we also have to adjust all the "components" (i.e., meshes, materials, names and transformations)

    // 4a) Transformations are stored in arrays, so we just erase the items as we did with the scene.hierarchy_
    eraseSelected(scene.localTransform, indicesToDelete);
    eraseSelected(scene.globalTransform, indicesToDelete);

    // 4b) All the maps should change the key values with the newIndices[] array
    shiftMapIndices(scene.meshForNode, newIndices);
    shiftMapIndices(scene.materialForNode, newIndices);
    shiftMapIndices(scene.nameForNode, newIndices);

    // 5) scene node names list is not modified, but in principle it can be (remove all non-used items and adjust the nameForNode_ map)
    // 6) Material names list is not modified also, but if some materials fell out of use
}

// Shift all hierarchy components in the nodes
void shiftNodes(Scene& scene, int startOffset, int nodeCount, int shiftAmount)
{
    auto shiftNode = [shiftAmount](Hierarchy& node) {
        if (node.parent > -1)
            node.parent += shiftAmount;
        if (node.firstChild > -1)
            node.firstChild += shiftAmount;
        if (node.nextSibling > -1)
            node.nextSibling += shiftAmount;
        if (node.lastSibling > -1)
            node.lastSibling += shiftAmount;
        // node->level does not require to be shifted
        };

    // If there are too many nodes, we can use std::execution::par with std::transform:
    //	 std::transform(scene.hierarchy_.begin() + startOffset,
    //                  scene.hierarchy_.begin() + nodeCount,
    //                  scene.hierarchy_.begin() + startOffset,
    //                  shiftNode);
    //	 for (auto i = scene.hierarchy_.begin() + startOffset ; i != scene.hierarchy_.begin() + nodeCount ; i++)
    //		 shiftNode(*i);

    for (int i = 0; i < nodeCount; i++)
        shiftNode(scene.hierarchy[i + startOffset]);
}

using ItemMap = std::unordered_map<uint32_t, uint32_t>;

// Add the items from otherMap shifting indices and values along the way
void mergeMaps(ItemMap& m, const ItemMap& otherMap, int indexOffset, int itemOffset)
{
    for (const auto& i : otherMap)
        m[i.first + indexOffset] = i.second + itemOffset;
}


void mergeScenes(
    Scene& scene, const std::vector<Scene*>& scenes, const std::vector<glm::mat4>& rootTransforms, const std::vector<uint32_t>& meshCounts,
    bool mergeMeshes, bool mergeMaterials)
{
    // 创建一个新的根节点
    scene.hierarchy = {
      {
       .parent = -1,
       .firstChild = 1,
       .nextSibling = -1,
       .lastSibling = -1,
       .level = 0,
       }
    };
    scene.nameForNode[0] = 0;
    scene.nodeNames = { "NewRoot" };
    scene.localTransform.push_back(glm::mat4(1.f));
    scene.globalTransform.push_back(glm::mat4(1.f));

    if (scenes.empty())
        return;

    // 在遍历场景的过程中，我们会合并并移动所有的数组和映射。
    // 以下这些变量用于记录输出场景中的项目数量：
    int offs = 1;
    int meshOffs = 0;
    int nameOffs = (int)scene.nodeNames.size();
    int materialOfs = 0;
    auto meshCount = meshCounts.begin();

    if (!mergeMaterials)
        scene.materialNames = scenes[0]->materialNames;

    // FIXME: too much logic (for all the components in a scene, though mesh data and materials go separately - they're dedicated data lists)
    for (const Scene* s : scenes) {
        mergeVectors(scene.localTransform, s->localTransform);
        mergeVectors(scene.globalTransform, s->globalTransform);

        mergeVectors(scene.hierarchy, s->hierarchy);

        mergeVectors(scene.nodeNames, s->nodeNames);
        if (mergeMaterials)
            mergeVectors(scene.materialNames, s->materialNames);

        const int nodeCount = (int)s->hierarchy.size();

        shiftNodes(scene, offs, nodeCount, offs);

        mergeMaps(scene.meshForNode, s->meshForNode, offs, mergeMeshes ? meshOffs : 0);
        mergeMaps(scene.materialForNode, s->materialForNode, offs, mergeMaterials ? materialOfs : 0);
        mergeMaps(scene.nameForNode, s->nameForNode, offs, nameOffs);

        offs += nodeCount;

        materialOfs += (int)s->materialNames.size();
        nameOffs += (int)s->nodeNames.size();

        if (mergeMeshes) {
            meshOffs += *meshCount;
            meshCount++;
        }
    }

    // fixing 'nextSibling' fields in the old roots (zero-index in all the scenes)
    offs = 1;
    int idx = 0;
    for (const Scene* s : scenes) {
        const int nodeCount = (int)s->hierarchy.size();
        const bool isLast = (idx == scenes.size() - 1);
        // calculate new next sibling for the old scene roots
        const int next = isLast ? -1 : offs + nodeCount;

        scene.hierarchy[offs].nextSibling = next;
        // attach to new root
        scene.hierarchy[offs].parent = 0;

        // transform old root nodes, if the transforms are given
        if (!rootTransforms.empty())
            scene.localTransform[offs] = rootTransforms[idx] * scene.localTransform[offs];

        offs += nodeCount;
        idx++;
    }

    // now, shift levels of all nodes below the root
    for (auto i = scene.hierarchy.begin() + 1; i != scene.hierarchy.end(); i++)
        i->level++;
}