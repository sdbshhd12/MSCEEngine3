#include <lvk/LVK.h>

#include <GLFW/glfw3.h>

#include <shared/Utils.h>

#include <ktx.h>
#include <ktx-software/lib/gl_format.h>
#include <ktx-software/lib/vk_format.h>
#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include <stdio.h>
#include <stdlib.h>
#include <iostream>

#include <vector>

const uint32_t kBrdfW = 256;
const uint32_t kBrdfH = 256;
const uint32_t kNumSamples = 1024;
const uint32_t kBufferSize = 4u * sizeof(uint16_t) * kBrdfH * kBrdfW;    // store RGBA float16 in the buffer

void calculateLUT(const std::unique_ptr<lvk::IContext>& ctx, void* output, uint32_t size){
    // Pipeline
    lvk::Holder<lvk::ShaderModuleHandle> comp = loadShaderModule(ctx, "Chapter06/02_BRDF_LUT/src/main.comp");
    lvk::Holder<lvk::ComputePipelineHandle> compPipeline = ctx->createComputePipeline({
        .smComp = comp,
        .specInfo = {
            .entries = {{.constantId = 0, .size = sizeof(kNumSamples)}},
            .data = &kNumSamples,
            .dataSize = sizeof(kNumSamples)
        }
    });

    lvk::Holder<lvk::BufferHandle> dstBuffer = ctx->createBuffer({
        .usage = lvk::BufferUsageBits_Storage,
        .storage = lvk::StorageType_HostVisible,
        .size = size,
        .debugName = "Compute : BRDF LUT"
    });

    lvk::ICommandBuffer& buf = ctx->acquireCommandBuffer();
    {
        buf.cmdBindComputePipeline(compPipeline);
        struct PushConstant{
            uint32_t w;
            uint32_t h;
            uint64_t addr;
        } pc {
            .w = kBrdfW,
            .h = kBrdfH,
            .addr = ctx->gpuAddress(dstBuffer)
        };
        buf.cmdPushConstants(pc);
        buf.cmdDispatchThreadGroups({kBrdfW / 16, kBrdfH / 16, 1});
    }
    ctx->wait(ctx->submit(buf));

    memcpy(output, ctx->getMappedPtr(dstBuffer), kBufferSize);
}

int main(){
    minilog::initialize(nullptr, { .threadNames=false});
    std::unique_ptr<lvk::IContext> ctx = lvk::createVulkanContextWithSwapchain(nullptr, 0, 0, {});

    ktxTextureCreateInfo textureCI = {
        .glInternalformat = GL_RGBA16F,
        .vkFormat = VK_FORMAT_R16G16B16A16_SFLOAT,
        .baseWidth = kBrdfW,
        .baseHeight = kBrdfH,
        .baseDepth = 1,
        .numDimensions = 2,
        .numLevels = 1,
        .numLayers = 1,
        .numFaces = 1,
        .generateMipmaps = KTX_FALSE
    };
    ktxTexture1* lutTexture = nullptr;
    (void)LVK_VERIFY(ktxTexture1_Create(&textureCI, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &lutTexture) == KTX_SUCCESS);

    std::cout << "calculate BRDF LUT Texture." << std::endl;
    calculateLUT(ctx, lutTexture->pData, kBufferSize);
    std::cout<< "saving Texture." << std::endl;
    ktxTexture_WriteToNamedFile(ktxTexture(lutTexture), "data/brdfLUT.ktx");
    ktxTexture_Destroy(ktxTexture(lutTexture));

    return 0;
}