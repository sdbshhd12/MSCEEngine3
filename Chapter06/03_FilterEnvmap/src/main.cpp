#include <lvk/LVK.h>

#include <imgui/imgui.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include "shared/UtilsCubemap.h"

#include "stb_image.h"
#include "stb_image_resize2.h"

#include <shared/Utils.h>

#include <ktx.h>
#include <ktx-software/lib/vk_format.h>
#include <ktx-software/lib/gl_format.h>

#include <vector>

enum Distribution {
	Distribution_Lambertian = 0,
	Distribution_GGX = 1,
	Distribution_Charlie = 2,
};


void prefilterCubemap(const std::unique_ptr<lvk::IContext>& ctx, 
	ktxTexture1* cube, const char* envPrefilteredCubemap, lvk::TextureHandle envMapCube, Distribution distribution,
	uint32_t sampler, uint32_t sampleCount) 
{
	lvk::Holder<lvk::TextureHandle> prefilterMapCube = ctx->createTexture({
		.type = lvk::TextureType_Cube,
		.format = lvk::Format_RGBA_F32,
		.dimensions = {cube->baseWidth, cube->baseHeight, 1},
		.usage = lvk::TextureUsageBits_Sampled | lvk::TextureUsageBits_Attachment,
		.debugName = envPrefilteredCubemap
	}, envPrefilteredCubemap);

	lvk::Holder<lvk::ShaderModuleHandle> vert = loadShaderModule(ctx, "Chapter06/03_FilterEnvmap/src/main.vert");
	lvk::Holder<lvk::ShaderModuleHandle> frag = loadShaderModule(ctx, "Chapter06/03_FilterEnvmap/src/main.frag");
	lvk::Holder<lvk::RenderPipelineHandle> pipelineSolid = ctx->createRenderPipeline({
		.smVert = vert,
		.smFrag = frag,
		.color = { { .format = ctx->getFormat(prefilterMapCube)}},
		.cullMode = lvk::CullMode_Back
	});

	auto envDim = ctx->getDimensions(envMapCube);
	lvk::ICommandBuffer& buf = ctx->acquireCommandBuffer();
	for (uint32_t mip = 0; mip < cube->numLevels; ++mip) {
		for (uint32_t face = 0; face < 6; ++face) {
			buf.cmdBeginRendering(
				{ .color = {  
					{	.loadOp = lvk::LoadOp_Clear,
						.layer = (uint8_t)face,
						.level = (uint8_t)mip,
					 	.clearColor = {1.f, 1.f, 1.f, 1.f }} 
					} },
				{ .color = { {.texture = prefilterMapCube}}}
			);
			buf.cmdPushDebugGroupLabel("PrefilterMap", 0xff0000ff);
			buf.cmdBindRenderPipeline(pipelineSolid);
			buf.cmdBindDepthState({});
			struct PerFrameData {
				uint32_t face;
				float roughness;
				uint32_t sampleCount;
				uint32_t width;
				uint32_t height;
				uint32_t envMap;
				uint32_t distribution;
				uint32_t sampler;
			} perFrameData = {
				.face = face,
				.roughness = (float)(mip) / (float)(cube->numLevels - 1),
				.sampleCount = sampleCount,
				.width = envDim.width,
				.height = envDim.height,
				.envMap = envMapCube.index(),
				.distribution = uint32_t(distribution),
				.sampler = sampler
			};
			buf.cmdPushConstants(perFrameData);
			buf.cmdDraw(3);
			buf.cmdPopDebugGroupLabel();
			buf.cmdEndRendering();
		}
	}
	ctx->submit(buf);
	
	uint32_t prevWidth = cube->baseWidth;
	uint32_t prevHeight = cube->baseHeight;
	for (uint32_t mip = 0; mip < cube->numLevels; ++mip) {
		const uint32_t width = mip == 0 ? prevWidth : (prevWidth > 1) ? prevWidth >> 1 : 1;
		const uint32_t height = mip == 0 ? prevHeight : (prevHeight > 1) ? prevHeight >> 1 : 1;
		for (uint32_t face = 0; face < 6; ++face) {
			size_t offset = 0;
			ktxTexture_GetImageOffset(ktxTexture(cube), mip, 0, face, &offset);
			ctx->download(prefilterMapCube, 
				{
					.dimensions = {(uint32_t)width, (uint32_t)height, 1},
					.layer = face,
					.numLayers = 1,
					.mipLevel = mip,
					.numMipLevels = 1
				},
				cube->pData + offset);
		}
		prevWidth = width;
		prevHeight = height;
	}
	ktxTexture_WriteToNamedFile(ktxTexture(cube), envPrefilteredCubemap);
	prefilterMapCube.reset();
}


