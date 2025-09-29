cmake_minimum_required(VERSION 3.19)

project(MSCGEngine3 CXX C)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(COOKBOOK_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(COOKBOOK_DEPS_CACHE_FILE "${COOKBOOK_ROOT_DIR}/deps/.bootstrap.json")

if($ENV{CLION_IDE})
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${COOKBOOK_ROOT_DIR})
endif()

add_custom_target(Dependencies DEPENDS ${COOKBOOK_DEPS_CACHE_FILE})
set_property(TARGET Dependencies PROPERTY FOLDER "third-party")
if(NOT EXISTS ${COOKBOOK_DEPS_CACHE_FILE})
  message(FATAL_ERROR "Cannot bootstrap dependencies.")
endif()

# cmake-format: off
add_subdirectory(deps/src/lightweightvk/third-party/deps/src/ldrutils)
set(KTX_FEATURE_DOC            OFF CACHE BOOL "")
set(KTX_FEATURE_GL_UPLOAD      OFF CACHE BOOL "")
set(KTX_FEATURE_JNI            OFF CACHE BOOL "")
set(KTX_FEATURE_KTX1            ON CACHE BOOL "")
set(KTX_FEATURE_KTX2            ON CACHE BOOL "")
set(KTX_FEATURE_LOADTEST_APPS  OFF CACHE BOOL "")
set(KTX_FEATURE_STATIC_LIBRARY  ON CACHE BOOL "")
set(KTX_FEATURE_TESTS          OFF CACHE BOOL "")
set(KTX_FEATURE_TOOLS          OFF CACHE BOOL "")
set(KTX_FEATURE_VK_UPLOAD      OFF CACHE BOOL "")
add_subdirectory(deps/src/lightweightvk/third-party/deps/src/ktx-software)

set(LVK_WITH_SAMPLES   OFF CACHE BOOL "")
set(LVK_WITH_TRACY     ON  CACHE BOOL "")
set(LVK_WITH_TRACY_GPU ON  CACHE BOOL "")
add_subdirectory(deps/src/lightweightvk)

# 设置ktx相关库的文件夹，只对存在的targets进行设置
if(TARGET ktx)
  lvk_set_folder(ktx "third-party/ktx-software")
endif()
if(TARGET ktx_read)
  lvk_set_folder(ktx_read "third-party/ktx-software")
endif()
if(TARGET obj_basisu_cbind)
  lvk_set_folder(obj_basisu_cbind "third-party/ktx-software")
endif()
if(TARGET objUtil)
  lvk_set_folder(objUtil "third-party/ktx-software")
endif()
if(TARGET astcenc-avx2-static)
  lvk_set_folder(astcenc-avx2-static "third-party/ktx-software")
endif()
# cmake-format: on

set(ASSIMP_NO_EXPORT ON CACHE BOOL "")
set(ASSIMP_BUILD_DRACO OFF CACHE BOOL "")
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "")
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "")
set(ASSIMP_INSTALL_PDB OFF CACHE BOOL "")
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "")
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "")
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "")
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "")

add_subdirectory(deps/src/assimp)
if(APPLE)
  target_compile_options(assimp PRIVATE -Wno-deprecated-declarations)
endif()

set(MESHOPT_BUILD_DEMO OFF CACHE BOOL "")
set(MESHOPT_BUILD_TOOLS OFF CACHE BOOL "")
set(MESHOPT_BUILD_SHARED_LIBS OFF CACHE BOOL "")
add_subdirectory(deps/src/lightweightvk/third-party/deps/src/meshoptimizer)

if(WIN32)
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()

add_definitions(-DGLM_ENABLE_EXPERIMENTAL)

include_directories(.)
include_directories(deps/src)
include_directories(deps/src/lightweightvk/third-party/deps/src/taskflow)
include_directories(deps/src/lightweightvk/third-party/deps/src/glm)
include_directories(deps/src/lightweightvk/third-party/deps/src/imgui)

add_subdirectory(deps/cmake/ImGuizmo)

set_property(TARGET assimp          PROPERTY FOLDER "third-party")
if(TARGET LUtils)
  set_property(TARGET LUtils          PROPERTY FOLDER "third-party")
endif()
set_property(TARGET meshoptimizer   PROPERTY FOLDER "third-party")
if(WIN32)
  if(TARGET zlibstatic)
    set_property(TARGET zlibstatic  PROPERTY FOLDER "third-party")
  endif()
  if(TARGET UpdateAssimpLibsDebugSymbolsAndDLLs)
    set_property(TARGET UpdateAssimpLibsDebugSymbolsAndDLLs PROPERTY FOLDER "third-party")
  endif()
endif()
set_property(TARGET uninstall       PROPERTY FOLDER "third-party")

# shared utils code
add_subdirectory(shared)
add_subdirectory(data)

add_dependencies(SharedUtils Dependencies)

# disable warnings in third-party code
if(MSVC)
	target_compile_options(assimp PRIVATE /wd4267)
	target_compile_options(SPIRV  PRIVATE /wd4267)
endif()

# add_subdirectory(Chapter02/02_HelloTriangle)
# add_subdirectory(Chapter02/03_GLM)

# add_subdirectory(Chapter03/01_Assimp)
# add_subdirectory(Chapter03/02_STB)
# add_subdirectory(Chapter04/01_ImGui)
# add_subdirectory(Chapter04/02_TracyProfiler)
# add_subdirectory(Chapter04/03_FPS)
# add_subdirectory(Chapter04/04_CubeMap)
# add_subdirectory(Chapter04/05_Camera)
add_subdirectory(Chapter04/06_DemoApp)

# add_subdirectory(Chapter05/01_MeshOptimizer)
# add_subdirectory(Chapter05/02_VertexPulling)
# add_subdirectory(Chapter05/03_MillionCubes)
add_subdirectory(Chapter05/04_InstancedMeshes)
add_subdirectory(Chapter05/07_MeshRenderer)
add_subdirectory(Chapter05/08_ComputeTexture)

# add_subdirectory(Chapter06/01_Unlit)
# add_subdirectory(Chapter06/02_BRDF_LUT)
# add_subdirectory(Chapter06/03_FilterEnvmap)
add_subdirectory(Chapter06/04_MetallicRoughness)

# add_subdirectory(Chapter08/01_DescriptorIndexing)
# add_subdirectory(Chapter08/02_SceneGraph)
# add_subdirectory(Chapter08/03_LargeScene)


# add_subdirectory(Chapter09/01_AnimationPlayer)
# add_subdirectory(Chapter09/02_Skinning)
# add_subdirectory(Chapter09/03_Morph)
# add_subdirectory(Chapter09/04_Blending)


# add_subdirectory(Chapter10/01_Offscreen)
# add_subdirectory(Chapter10/02_ShadowMapping)

add_subdirectory(Chapter11/01_CullingCPU)