#include <lvk/LVK.h>

#include <GLFW/glfw3.h>

#include <shared/Utils.h>

#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <stb/stb_image.h>

#include <stdio.h>
#include <stdlib.h>

int main(){
    minilog::initialize(nullptr, { .threadNames = false});

    int width = -95, height = -90;
    GLFWwindow* window = lvk::initWindow("stb", width, height);
    std::unique_ptr<lvk::IContext> ctx = lvk::createVulkanContextWithSwapchain(window, width, height, {});

    
    lvk::Holder<lvk::ShaderModuleHandle> vert = loadShaderModule(ctx, "Chapter03/02_STB/src/main.vert");
    lvk::Holder<lvk::ShaderModuleHandle> frag = loadShaderModule(ctx, "Chapter03/02_STB/src/main.frag");

    lvk::Holder<lvk::RenderPipelineHandle> pipeline = ctx->createRenderPipeline({
        .topology = lvk::Topology_TriangleStrip,
        .smVert = vert,
        .smFrag = frag,
        .color = {
            {
                .format = ctx->getSwapchainFormat()
            }
        },
        .cullMode = lvk::CullMode_Back
    });
    LVK_ASSERT(pipeline.valid());

    int w, h, comp;
    const uint8_t* img = stbi_load("data/wood.jpg", &w, &h, &comp, 4);
    assert(img);

    lvk::Holder<lvk::TextureHandle> texture = ctx->createTexture({
        .type = lvk::TextureType_2D,
        .format = lvk::Format_RGBA_UN8,
        .dimensions = {(uint32_t)w, (uint32_t)h},
        .usage = lvk::TextureUsageBits_Sampled,
        .data = img,
        .debugName = "03_STB.img"
    });

    stbi_image_free((void*)img);

    while(!glfwWindowShouldClose(window)){
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if(!width || !height) continue;

        float ratio = width / (float)height;
        const glm::mat4 m = glm::rotate(glm::mat4(1.0f), (float)glfwGetTime(), glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 p = glm::ortho(-ratio, ratio, -1.f, 1.f, 1.f, -1.f);

        const struct PerFrameData{
            glm::mat4 mvp;
            uint32_t textureId;
        } pc = {
            .mvp = p * m,
            .textureId = texture.index()
        };

        lvk::ICommandBuffer& buf = ctx->acquireCommandBuffer();
        {
            buf.cmdBeginRendering(
                { // RenderPass
                    .color = {
                        {.loadOp = lvk::LoadOp_Clear, .clearColor = {1.0f, 1.0f, 1.0f, 1.0f}}
                    }
                },
                { // FrameBuffer
                    .color = {
                        {.texture = ctx->getCurrentSwapchainTexture()}
                    }
                }
            );
            buf.cmdPushDebugGroupLabel("Quad", 0xff0000ff);
            {
                buf.cmdBindRenderPipeline(pipeline);
                buf.cmdPushConstants(pc);
                buf.cmdDraw(4);
            }
            buf.cmdPopDebugGroupLabel();
            buf.cmdEndRendering();
        }
        ctx->submit(buf, ctx->getCurrentSwapchainTexture());
    }
    
    vert.reset();
    frag.reset();
    texture.reset();
    pipeline.reset();
    ctx.reset();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}