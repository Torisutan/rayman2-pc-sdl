# Vulkan 1.3 renderer driver (docs/PLAN.md "Vulkan renderer"), linked into the exe: its table is
# GLI_g_stDriverVK (src/driver/vk_drv.c, GLI/Specif/GLI_Drivers.h), chosen by ubi.ini
# (GLI_DllFile=GliVK, GLI_Dll=Vulkan). The OpenGL driver's form: its own files (src/) are the
# device layer, the rest is GliShared. Build needs: the Vulkan headers and glslc (the Vulkan SDK,
# or the system's packages); no Vulkan library is linked (SDL loads it).

set(R2_VK_SOURCES
  src/driver/vk_drv.c
  src/device/vk_dev.c
  src/render/vk_draw.c
  src/render/vk_hw.c
  src/texture/vk_tex.c)

find_path(R2_VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/Include" "$ENV{VULKAN_SDK}/include")
find_program(R2_GLSLC glslc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
if(NOT R2_VULKAN_INCLUDE_DIR OR NOT R2_GLSLC)
  message(FATAL_ERROR "R2_GLI_VK needs the Vulkan headers and glslc (Vulkan SDK, or vulkan-headers and shaderc)")
endif()

# The shaders (shaders/) compiled to SPIR-V and embedded as word arrays in a generated header,
# rebuilt when a shader file changes. Target Vulkan 1.2's SPIR-V: there discard ends the
# invocation, as in GL (a 1.3 target makes it a demote to helper, which some drivers draw)
set(R2_VK_GEN ${CMAKE_CURRENT_BINARY_DIR}/gen/GliVKvf)
set(R2_VK_SPV)
foreach(szShader GLI_TLVertex.vert GLI_TLVertex.frag GLI_HwElement.vert GLI_ToneMap.vert GLI_ToneMap.frag
                 GLI_HwElement.frag)
  set(szSpv ${R2_VK_GEN}/${szShader}.spv)
  add_custom_command(OUTPUT ${szSpv}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_VK_GEN}
    COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwLight.glsl ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_ToneMap.glsl
    COMMENT "GliVKvf: ${szShader}"
    VERBATIM)
  list(APPEND R2_VK_SPV ${szSpv})
endforeach()
# the resident elements' shader with the comparison of its lighting against the CPU's
# (GLI_HW_CHECK; chosen by the driver under R2_VK_LIGHTCHECK)
set(szSpv ${R2_VK_GEN}/GLI_HwElementCheck.vert.spv)
add_custom_command(OUTPUT ${szSpv}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_VK_GEN}
  COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O -DGLI_HW_CHECK -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.vert
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.vert ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwLight.glsl
  COMMENT "GliVKvf: GLI_HwElement.vert (check)"
  VERBATIM)
list(APPEND R2_VK_SPV ${szSpv})
# the resident elements' shader handing the fragment shader what per-pixel lighting takes
# (GLI_HW_PIXEL; the per-pixel lighting setting)
set(szSpv ${R2_VK_GEN}/GLI_HwElementPixel.vert.spv)
add_custom_command(OUTPUT ${szSpv}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_VK_GEN}
  COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O -DGLI_HW_PIXEL -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.vert
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.vert ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwLight.glsl
  COMMENT "GliVKvf: GLI_HwElement.vert (per pixel)"
  VERBATIM)
list(APPEND R2_VK_SPV ${szSpv})
# the per-pixel lighting's fragment shader with shadows by ray queries (GLI_HW_SHADOW; made
# only where the device has them)
set(szSpv ${R2_VK_GEN}/GLI_HwElementShadow.frag.spv)
add_custom_command(OUTPUT ${szSpv}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_VK_GEN}
  COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O -DGLI_HW_SHADOW -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.frag
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwElement.frag ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwLight.glsl
  COMMENT "GliVKvf: GLI_HwElement.frag (shadows)"
  VERBATIM)
list(APPEND R2_VK_SPV ${szSpv})
# the drawn actors' shadow map, where the shadows are not ray traced: its depth-only vertex
# shader, and the elements' shaders that read it (GLI_HW_SHADOW_MAP, GLI_HwShadow.glsl); the
# moving lights' cubes: their pass (GLI_HW_POINT_MAP), read per pixel (GLI_HW_POINT_SHADOW); the
# bloom's pass and the tone map that adds it (GLI_BLOOM)
foreach(szMap "GLI_HwShadow.vert|GLI_HwShadow.vert|"
              "GLI_HwElementMap.vert|GLI_HwElement.vert|-DGLI_HW_SHADOW_MAP"
              "GLI_HwElementPixelMap.vert|GLI_HwElement.vert|-DGLI_HW_PIXEL;-DGLI_HW_SHADOW_MAP"
              "GLI_TLVertexMap.frag|GLI_TLVertex.frag|-DGLI_HW_SHADOW_MAP"
              "GLI_HwElementMap.frag|GLI_HwElement.frag|-DGLI_HW_SHADOW_MAP;-DGLI_HW_POINT_SHADOW"
              "GLI_HwShadow.frag|GLI_HwShadow.frag|"
              "GLI_HwShadowPoint.vert|GLI_HwShadow.vert|-DGLI_HW_POINT_MAP"
              "GLI_HwShadowPoint.frag|GLI_HwShadow.frag|-DGLI_HW_POINT_MAP"
              "GLI_Bloom.frag|GLI_Bloom.frag|"
              "GLI_ToneMapBloom.frag|GLI_ToneMap.frag|-DGLI_BLOOM")
  string(REPLACE "|" ";" lMap "${szMap}")
  list(GET lMap 0 szOut)
  list(GET lMap 1 szShader)
  list(LENGTH lMap lLength)
  set(lDefines)
  if(lLength GREATER 2)
    list(SUBLIST lMap 2 -1 lDefines)
  endif()
  set(szSpv ${R2_VK_GEN}/${szOut}.spv)
  add_custom_command(OUTPUT ${szSpv}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_VK_GEN}
    COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O ${lDefines} -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwLight.glsl ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_ToneMap.glsl
            ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_HwShadow.glsl
    COMMENT "GliVKvf: ${szShader} (${szOut})"
    VERBATIM)
  list(APPEND R2_VK_SPV ${szSpv})
endforeach()
set(R2_VK_SHADER_H ${R2_VK_GEN}/GLI_Shaders.h)
add_custom_command(OUTPUT ${R2_VK_SHADER_H}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_VK_SHADER_H}"
          "-DNAMES=gs_a_ulTLVertexShader$<SEMICOLON>gs_a_ulTLFragmentShader$<SEMICOLON>gs_a_ulHwElementShader$<SEMICOLON>gs_a_ulToneMapVertexShader$<SEMICOLON>gs_a_ulToneMapFragmentShader$<SEMICOLON>gs_a_ulHwFragmentShader$<SEMICOLON>gs_a_ulHwElementCheckShader$<SEMICOLON>gs_a_ulHwElementPixelShader$<SEMICOLON>gs_a_ulHwShadowFragmentShader$<SEMICOLON>gs_a_ulShadowMapShader$<SEMICOLON>gs_a_ulHwElementMapShader$<SEMICOLON>gs_a_ulHwElementPixelMapShader$<SEMICOLON>gs_a_ulTLMapFragmentShader$<SEMICOLON>gs_a_ulHwMapFragmentShader$<SEMICOLON>gs_a_ulShadowMapFragmentShader$<SEMICOLON>gs_a_ulPointShadowShader$<SEMICOLON>gs_a_ulPointShadowFragmentShader$<SEMICOLON>gs_a_ulBloomFragmentShader$<SEMICOLON>gs_a_ulToneMapBloomFragmentShader"
          "-DFILES=$<JOIN:${R2_VK_SPV},$<SEMICOLON>>"
          -P ${CMAKE_CURRENT_SOURCE_DIR}/shaders/embed_spv.cmake
  DEPENDS ${R2_VK_SPV} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/embed_spv.cmake
  COMMENT "GliVKvf: shaders"
  VERBATIM)

add_library(GliVKvf STATIC ${R2_VK_SOURCES} ${R2_VK_SHADER_H})
target_include_directories(GliVKvf PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_SOURCE_DIR}/Rayman2.exe/include
  ${CMAKE_CURRENT_BINARY_DIR}/gen
  ${R2_VULKAN_INCLUDE_DIR})
target_link_libraries(GliVKvf PUBLIC GliShared)
