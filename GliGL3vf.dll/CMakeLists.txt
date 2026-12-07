# OpenGL 3.3 renderer driver module (docs/PLAN.md "OpenGL driver"): DLL/GliGL3vf.dll beside the
# exe, chosen by ubi.ini (GLI_DllFile=GliGL3, GLI_Dll=OpenGL3) as the retail game chooses its
# driver DLL. Its own files (src/) are the device layer; the Direct3D 6 driver's
# device-independent files are compiled in from GliDX6vf.dll/ (their device calls take the
# USE_GLI_GL branch of GliDX6vf_State.h). SDL3 must be a shared library: the exe and the
# driver use the same SDL (its window, its GL context).

set(R2_GL3_DX6 ${CMAKE_SOURCE_DIR}/GliDX6vf.dll/src)
set(R2_GL3_SOURCES
  src/driver/ogl_drv.c
  src/device/ogl_dev.c
  src/render/ogl_draw.c
  src/texture/ogl_tex.c
  # Direct3D 6 driver files without device calls of their own
  ${R2_GL3_DX6}/core/GliDX6vf_State.c
  ${R2_GL3_DX6}/core/GLI_DiagLog.c
  ${R2_GL3_DX6}/clip/GLI_DRV_vSendSingleLineToClip.c
  ${R2_GL3_DX6}/clip/GLI_DRV_vSendSpriteToClip.c
  ${R2_GL3_DX6}/clip/GLI_DRV_vSendSpriteToClipWithColors.c
  ${R2_GL3_DX6}/clip/GLI_DRV_vSendSpriteToClipWithUV.c
  ${R2_GL3_DX6}/clip/GLI_DRV_xClearViewingList.c
  ${R2_GL3_DX6}/clip/GLI_DRV_xSendListToViewport.c
  ${R2_GL3_DX6}/clip/GLI_SendSpriteTrianglesViaClip.c
  ${R2_GL3_DX6}/clip/clip_pipeline_labels.c
  ${R2_GL3_DX6}/clip/clip_send_triangles.c
  ${R2_GL3_DX6}/clip/clip_staging.c
  ${R2_GL3_DX6}/device/GLI_DRV_bPrepareForGliWindowed.c
  ${R2_GL3_DX6}/device/GLI_DRV_bWindowedModeIsOptimized.c
  ${R2_GL3_DX6}/device/GLI_DRV_vClearZBufferRegion.c
  ${R2_GL3_DX6}/device/GLI_DRV_vNonOptimizedWindowedMode.c
  ${R2_GL3_DX6}/device/GLI_DRV_vOptimizedWindowedMode.c
  ${R2_GL3_DX6}/driver/GLI_DRV_hChangeMode.c
  ${R2_GL3_DX6}/driver/GLI_DRV_lGetSizeOfTexture.c
  ${R2_GL3_DX6}/driver/GLI_DRV_lSetCommonData.c
  ${R2_GL3_DX6}/driver/GLI_DRV_lSetCommonFct.c
  ${R2_GL3_DX6}/driver/GLI_DRV_vActivateGli.c
  ${R2_GL3_DX6}/driver/GLI_DRV_vCloseDriver.c
  ${R2_GL3_DX6}/driver/GLI_DRV_vGetStats.c
  ${R2_GL3_DX6}/render/GLI_DRV_vAddBlackPolygon.c
  ${R2_GL3_DX6}/render/GLI_DRV_vComputeFogEffect.c
  ${R2_GL3_DX6}/render/GLI_DRV_vNoBlackPolygon.c
  ${R2_GL3_DX6}/render/GLI_DRV_vSetClipWindow.c
  ${R2_GL3_DX6}/render/GLI_DRV_vSetZClip.c
  ${R2_GL3_DX6}/render/GLI_DisableZWriteIfEnabled.c
  ${R2_GL3_DX6}/render/GLI_DrawBlackPolygons.c
  ${R2_GL3_DX6}/render/GLI_EnsureZFuncAlways.c
  ${R2_GL3_DX6}/render/GLI_EnsureZFuncGreaterequal.c
  ${R2_GL3_DX6}/render/GLI_EnsureZWriteEnabled.c
  ${R2_GL3_DX6}/render/GLI_SetBeginSceneOpaqueTextureState.c
  ${R2_GL3_DX6}/render/GLI_UpdateFogParameters.c
  ${R2_GL3_DX6}/texture/GLI_DRV_vDoOpaqueTextureSelection.c
  ${R2_GL3_DX6}/texture/GLI_lBitRunLength.c
  ${R2_GL3_DX6}/texture/GLI_lFindDefinedPixelFormat.c
  ${R2_GL3_DX6}/texture/GLI_lFindFirstSetBit.c
  ${R2_GL3_DX6}/texture/GLI_lGetOrAddDefinedPixelFormat.c
  ${R2_GL3_DX6}/texture/GLI_lMakeBitMask.c
  ${R2_GL3_DX6}/texture/GLI_lPixelFormatMasksMatch3.c
  ${R2_GL3_DX6}/texture/GLI_lPixelFormatMasksMatch4.c
  ${R2_GL3_DX6}/texture/GLI_ulGetTextureMemoryCost.c
  ${R2_GL3_DX6}/texture/GLI_vAnalyzeColorMask.c
  ${R2_GL3_DX6}/texture/GLI_vDerivePixelFormatRecord.c
  ${R2_GL3_DX6}/texture/GLI_vGetSelectedTextureFormat.c
  ${R2_GL3_DX6}/texture/GLI_vSelectPixelFormatForTexture.c
  ${R2_GL3_DX6}/texture/GLI_vTextureLoadError.c)

# The shaders (shaders/, without #version: shared by the GL drivers) as string literals in a
# generated header, rebuilt when a shader file changes
set(R2_GL3_SHADERS
  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_TLVertex.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/shaders/GLI_TLVertex.frag)
set(R2_GL3_SHADER_H ${CMAKE_CURRENT_BINARY_DIR}/gen/GliGL3vf/GLI_Shaders.h)
add_custom_command(OUTPUT ${R2_GL3_SHADER_H}
  COMMAND ${CMAKE_COMMAND} "-DOUT=${R2_GL3_SHADER_H}"
          "-DNAMES=gs_szTLVertexShader$<SEMICOLON>gs_szTLFragmentShader"
          "-DFILES=$<JOIN:${R2_GL3_SHADERS},$<SEMICOLON>>"
          -P ${CMAKE_CURRENT_SOURCE_DIR}/shaders/embed.cmake
  DEPENDS ${R2_GL3_SHADERS} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/embed.cmake
  COMMENT "GliGL3vf: shaders"
  VERBATIM)

add_library(GliGL3vf SHARED ${R2_GL3_SOURCES} ${R2_GL3_SHADER_H})
# DLL/ beside the exe (a shared library is a LIBRARY output on Linux, a RUNTIME one on Windows);
# no "lib" prefix: the engine loads it by its driver name (GliGL3vf.so, GLI/GLI_linkdrv.c)
set_target_properties(GliGL3vf PROPERTIES
  PREFIX ""
  MSVC_RUNTIME_LIBRARY MultiThreadedDLL
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/$<CONFIG>/DLL
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/$<CONFIG>/DLL)
target_include_directories(GliGL3vf PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_BINARY_DIR}/gen
  ${CMAKE_SOURCE_DIR}/GliDX6vf.dll/include
  ${CMAKE_SOURCE_DIR}/Rayman2.exe/include)
target_compile_definitions(GliGL3vf PRIVATE USE_GLI_GL USE_SDL inline=__inline)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  # WIDE_POINTERS: group macro of the 64-bit targets (docs/PLAN.md "Platform macros")
  target_compile_definitions(GliGL3vf PRIVATE WIDE_POINTERS)
endif()
if(WIN32)
  target_compile_definitions(GliGL3vf PRIVATE WIN32 _CRT_SECURE_NO_WARNINGS)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    # WIN64: the Windows x64 target macro beside WIN32 (docs/PLAN.md "Platform macros")
    target_compile_definitions(GliGL3vf PRIVATE WIN64)
  endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_compile_definitions(GliGL3vf PRIVATE LINUX)
  # the target's C runtime names and Windows paths the prefix maps (LDR/Specif/u_script.h,
  # u_files.h): the module's own copy
  target_sources(GliGL3vf PRIVATE ${CMAKE_SOURCE_DIR}/Rayman2.exe/src/LDR/Specif/U_script.c
    ${CMAKE_SOURCE_DIR}/Rayman2.exe/src/LDR/Specif/U_files.c)
endif()
# the parent's compiler forms and target prefix (CMakeLists.txt)
target_compile_options(GliGL3vf PRIVATE $<$<NOT:$<CONFIG:Debug>>:${R2_OPT_FLAGS}> ${R2_LAX_FLAGS}
  ${R2_TARGET_PREFIX})
target_link_libraries(GliGL3vf PRIVATE SDL3::SDL3-shared)
if(R2_PERFORMANCE)
  # draws kept back per frame, one buffer store per flush, cached GL states (src/render/ogl_draw.c),
  # adaptive synchro (src/device/ogl_dev.c)
  target_compile_definitions(GliGL3vf PRIVATE RAYMAN2_PERFORMANCE)
endif()
if(R2_PROFILER)
  # the PRF chronos of the device layer (Rayman2.exe/include/PRF.h), to the exe's profiler client
  target_sources(GliGL3vf PRIVATE ${CMAKE_SOURCE_DIR}/Rayman2.exe/src/PRF/Profile.c)
  target_compile_definitions(GliGL3vf PRIVATE USE_PROFILER)
  target_link_libraries(GliGL3vf PRIVATE TracyClient)
endif()
