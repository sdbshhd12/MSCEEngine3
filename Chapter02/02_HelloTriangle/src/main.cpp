#include <lvk/LVK.h>
#include <GLFW/glfw3.h>

#include <shared/Utils.h>

int main(){
    minilog::initialize(nullptr, { .threadNames = false });

    int width = -95;
    int height = -90;

    GLFWwindow* window = lvk::initWindow("Simple example", width, height);
    {
        std::unique_ptr<lvk::IContext> ctx = lvk::createVulkanContextWithSwapchain(window, width, height, {});

        lvk::Holder<lvk::ShaderModuleHandle> vertShader = loadShaderModule(ctx, "Chapter02/02_HelloTriangle/src/main.vert");
        lvk::Holder<lvk::ShaderModuleHandle> fragShader = loadShaderModule(ctx, "Chapter02/02_HelloTriangle/src/main.frag");

        lvk::Holder<lvk::RenderPipelineHandle> rpTriangle = ctx->createRenderPipeline({
            .smVert = vertShader,
            .smFrag = fragShader,
            .color = {{.format = ctx->getSwapchainFormat()}}
        });

        while(!glfwWindowShouldClose(window)){
            glfwPollEvents();
            glfwGetFramebufferSize(window, &width, &height);
            if(!width || !height){
                continue;
            }
            lvk::ICommandBuffer& buf = ctx->acquireCommandBuffer();

            buf.cmdBeginRendering(
                { // renderPass
                    .color = {
                        {
                            .loadOp = lvk::LoadOp_Clear, 
                            .clearColor = {1.0f, 1.0f, 1.0f, 1.0f}
                        }
                    }
                }, 
                { // FrameBuffer
                    .color = {
                        {.texture = ctx->getCurrentSwapchainTexture()}
                    }
                });
            buf.cmdBindRenderPipeline(rpTriangle);
            buf.cmdPushDebugGroupLabel("RenderTriangle", 0xff0000ff);
            buf.cmdDraw(3);
            buf.cmdPopDebugGroupLabel();
            buf.cmdEndRendering();

            ctx->submit(buf, ctx->getCurrentSwapchainTexture());
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}