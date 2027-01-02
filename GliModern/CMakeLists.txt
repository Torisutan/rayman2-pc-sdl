# The modern renderer (docs/PLAN.md "Modern renderer"): draws the world of the engine's scene feed on
# the driver's device, in the driver's frame. 64-bit builds with the Vulkan or the Metal driver only;
# with both (macOS) it is Metal's.
set(R2_GLM_SOURCES
  src/GLM_frame.c
  src/GLM_bloom.c
  src/GLM_bounce.c
  src/GLM_glow.c
  src/GLM_fish.c
  src/GLM_grass.c
  src/GLM_motion.c
  src/GLM_pass.c
  src/GLM_pebbles.c
  src/GLM_prints.c
  src/GLM_scene.c
  src/GLM_shadow.c
  src/GLM_spray.c
  src/GLM_under.c
  src/GLM_wet.c
  src/GLM_steady.c src/GLM_enlarge.c
  src/GLM_water.c)

set(R2_GLM_SHADERS GLM_Scene.vert GLM_Scene.frag GLM_Image.vert GLM_Image.frag GLM_Shadow.vert GLM_Shadow.frag GLM_Shade.vert GLM_Shade.frag GLM_Glow.frag GLM_Tone.frag GLM_Bloom.frag GLM_Show.frag
    GLM_Still.frag GLM_Moved.vert GLM_Moved.frag GLM_Steady.frag
    GLM_Restless.vert GLM_Restless.frag GLM_Enlarge.frag GLM_Grass.vert GLM_Grass.frag GLM_Print.vert GLM_Print.frag GLM_Ripple.frag
    GLM_Pebble.vert GLM_Pebble.frag GLM_Fish.vert GLM_Fish.frag GLM_Spray.vert GLM_Spray.frag
    GLM_Drop.vert GLM_Drop.frag)
set(R2_GLM_GEN ${CMAKE_CURRENT_BINARY_DIR}/gen/GliModern)
set(R2_GLM_INCLUDES GLM_Scene.glsl GLM_Place.glsl GLM_Motion.glsl GLM_Relief.glsl GLM_Water.glsl)
list(TRANSFORM R2_GLM_INCLUDES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/shaders/)

if(R2_GLI_MTL)
  # the same shaders in Metal's language, embedded as text (GliMTLvf.dll/CMakeLists.txt). Their inputs keep
  # their names (-g): GLM_devMTL.m finds their places by them
  set(R2_GLM_TEXT)
  set(R2_GLM_NAMES)
  foreach(szShader ${R2_GLM_SHADERS})
    set(szOut ${R2_GLM_GEN}/${szShader})
    add_custom_command(OUTPUT ${szOut}.metal
      COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_GLM_GEN}
      COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -g -O -DGLM_ONE_TEXTURE -o ${szOut}.spv ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader}
      COMMAND ${R2_SPIRV_CROSS} --msl --msl-version 20100 --flip-vert-y --output ${szOut}.metal ${szOut}.spv
      DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader} ${R2_GLM_INCLUDES}
      COMMENT "GliModern: ${szShader}"
      VERBATIM)
    list(APPEND R2_GLM_TEXT ${szOut}.metal)
    string(REGEX REPLACE "^GLM_(.*)\\.vert$" "GLM_gs_a_c\\1Vertex" szName ${szShader})
    string(REGEX REPLACE "^GLM_(.*)\\.frag$" "GLM_gs_a_c\\1Fragment" szName ${szName})
    list(APPEND R2_GLM_NAMES ${szName})
  endforeach()
  set(R2_GLM_SHADER_H ${R2_GLM_GEN}/GLM_MetalShaders.h)
  set(R2_GLM_EMBED ${CMAKE_SOURCE_DIR}/GliGL3vf.dll/shaders/embed.cmake)
  add_custom_command(OUTPUT ${R2_GLM_SHADER_H}
    COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_SHADER_H}" "-DNAMES=$<JOIN:${R2_GLM_NAMES},$<SEMICOLON>>"
            "-DFILES=$<JOIN:${R2_GLM_TEXT},$<SEMICOLON>>" -P ${R2_GLM_EMBED}
    DEPENDS ${R2_GLM_TEXT} ${R2_GLM_EMBED}
    COMMENT "GliModern: shaders"
    VERBATIM)

  add_library(GliModern STATIC ${R2_GLM_SOURCES} src/GLM_devMTL.m ${R2_GLM_SHADER_H})
  # objects are retained and released by hand, as in the driver
  set_source_files_properties(src/GLM_devMTL.m PROPERTIES COMPILE_OPTIONS -fno-objc-arc)
  target_include_directories(GliModern PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include PRIVATE
    ${CMAKE_SOURCE_DIR}/GliMTLvf.dll/include
    ${CMAKE_SOURCE_DIR}/Rayman2.exe/include
    ${CMAKE_CURRENT_BINARY_DIR}/gen)
  target_link_libraries(GliModern PUBLIC GliMTLvf)
  target_compile_definitions(GliModern PRIVATE RAYMAN2_MODERN RAYMAN2_WIDE_LEVELS USE_GLI_MTL)
  return()
endif()

set(R2_GLM_SPV)
foreach(szShader ${R2_GLM_SHADERS})
  set(szSpv ${R2_GLM_GEN}/${szShader}.spv)
  add_custom_command(OUTPUT ${szSpv}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${R2_GLM_GEN}
    COMMAND ${R2_GLSLC} --target-env=vulkan1.2 -O -o ${szSpv} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${szShader} ${R2_GLM_INCLUDES}
    COMMENT "GliModern: ${szShader}"
    VERBATIM)
  list(APPEND R2_GLM_SPV ${szSpv})
endforeach()
set(R2_GLM_EMBED ${CMAKE_SOURCE_DIR}/GliVKvf.dll/shaders/embed_spv.cmake)
list(GET R2_GLM_SPV 0 1 szSceneSpv)
list(GET R2_GLM_SPV 2 3 9 10 11 15 18 23 szImageSpv)
list(GET R2_GLM_SPV 4 5 6 7 szShadowSpv)
list(GET R2_GLM_SPV 2 8 szGlowSpv)
list(GET R2_GLM_SPV 2 12 13 14 16 17 szMotionSpv)
list(GET R2_GLM_SPV 19 20 szGrassSpv)
list(GET R2_GLM_SPV 21 22 szPrintSpv)
list(GET R2_GLM_SPV 24 25 26 27 28 29 30 31 szPebbleSpv)
set(R2_GLM_SHADER_H ${R2_GLM_GEN}/GLM_Shaders.h ${R2_GLM_GEN}/GLM_PassShaders.h ${R2_GLM_GEN}/GLM_ShadowShader.h
  ${R2_GLM_GEN}/GLM_GlowShader.h ${R2_GLM_GEN}/GLM_MotionShader.h ${R2_GLM_GEN}/GLM_GrassShader.h ${R2_GLM_GEN}/GLM_PrintShader.h
  ${R2_GLM_GEN}/GLM_PebbleShader.h)
add_custom_command(OUTPUT ${R2_GLM_SHADER_H}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_Shaders.h"
          "-DNAMES=GLM_gs_a_ulSceneVertex$<SEMICOLON>GLM_gs_a_ulSceneFragment"
          "-DFILES=$<JOIN:${szSceneSpv},$<SEMICOLON>>"
          -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_PassShaders.h"
          "-DNAMES=GLM_gs_a_ulImageVertex$<SEMICOLON>GLM_gs_a_ulImageFragment$<SEMICOLON>GLM_gs_a_ulToneFragment$<SEMICOLON>GLM_gs_a_ulBloomFragment$<SEMICOLON>GLM_gs_a_ulShowFragment$<SEMICOLON>GLM_gs_a_ulSteadyFragment$<SEMICOLON>GLM_gs_a_ulEnlargeFragment$<SEMICOLON>GLM_gs_a_ulRippleFragment"
          "-DFILES=$<JOIN:${szImageSpv},$<SEMICOLON>>"
          -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_ShadowShader.h" "-DNAMES=GLM_gs_a_ulShadowVertex;GLM_gs_a_ulShadowFragment;GLM_gs_a_ulShadeVertex;GLM_gs_a_ulShadeFragment"
          "-DFILES=${szShadowSpv}" -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_GlowShader.h" "-DNAMES=GLM_gs_a_ulGlowVertex;GLM_gs_a_ulGlowFragment" "-DFILES=${szGlowSpv}" -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_MotionShader.h" "-DNAMES=GLM_gs_a_ulStillVertex;GLM_gs_a_ulStillFragment;GLM_gs_a_ulMovedVertex;GLM_gs_a_ulMovedFragment;GLM_gs_a_ulRestlessVertex;GLM_gs_a_ulRestlessFragment"
          "-DFILES=${szMotionSpv}" -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_GrassShader.h" "-DNAMES=GLM_gs_a_ulGrassVertex;GLM_gs_a_ulGrassFragment" "-DFILES=${szGrassSpv}" -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_PrintShader.h" "-DNAMES=GLM_gs_a_ulPrintVertex;GLM_gs_a_ulPrintFragment" "-DFILES=${szPrintSpv}" -P ${R2_GLM_EMBED}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GLM_GEN}/GLM_PebbleShader.h" "-DNAMES=GLM_gs_a_ulPebbleVertex;GLM_gs_a_ulPebbleFragment;GLM_gs_a_ulFishVertex;GLM_gs_a_ulFishFragment;GLM_gs_a_ulSprayVertex;GLM_gs_a_ulSprayFragment;GLM_gs_a_ulDropVertex;GLM_gs_a_ulDropFragment" "-DFILES=${szPebbleSpv}" -P ${R2_GLM_EMBED}
  DEPENDS ${R2_GLM_SPV} ${R2_GLM_EMBED}
  COMMENT "GliModern: shaders"
  VERBATIM)

add_library(GliModern STATIC ${R2_GLM_SOURCES} src/GLM_devVK.c ${R2_GLM_SHADER_H})
target_include_directories(GliModern PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include PRIVATE
  ${CMAKE_SOURCE_DIR}/GliVKvf.dll/include
  ${CMAKE_SOURCE_DIR}/Rayman2.exe/include
  ${CMAKE_CURRENT_BINARY_DIR}/gen
  ${R2_VULKAN_INCLUDE_DIR})
target_link_libraries(GliModern PUBLIC GliVKvf)
target_compile_definitions(GliModern PRIVATE RAYMAN2_MODERN RAYMAN2_WIDE_LEVELS USE_GLI_VK)
