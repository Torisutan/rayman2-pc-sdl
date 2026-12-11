/*
 ----------------------------------------------------------------------------------------
  GLI_HwShared.h : what the hardware branches of the renderer modules without Direct3D share
  (hw_shared.c): the vertices of a resident element as the shaders read them, and the free
  ranges of a buffer holding many elements. Device-independent: the OpenGL and Vulkan
  drivers compile the same file, so both make the same vertices.
 ----------------------------------------------------------------------------------------
 */
#ifndef GLI_HWSHARED_H
#define GLI_HWSHARED_H

#include <stdint.h>

#include "GLI/hwdrv_st.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* a vertex of a resident element: position, normal, UV, tangent (xyz, w: handedness), and
   the object's point it was made from (32 bits), GLI_C_ulHwVertexBytes */
#define GLI_C_lHwVertexWords        13
#define GLI_C_ulHwVertexBytes       52u

/* the free ranges a buffer lists at most */
#define GLI_C_lHwMaxFreeRanges      4096

/* a free range of a buffer */
typedef struct GLI_tdstHwRange_
{
    uint64_t        ulOffset;
    uint64_t        ulSize;
} GLI_tdstHwRange;

/* the free ranges of a buffer, sorted by offset */
typedef struct GLI_tdstHwRanges_
{
    long            lNbFree;
    GLI_tdstHwRange *d_stFree;      /* GLI_C_lHwMaxFreeRanges */
} GLI_tdstHwRanges;

/* the list of a buffer of ulSize bytes, all free; 0 when out of memory */
long __cdecl GLI_fn_bHwInitRanges(GLI_tdstHwRanges *p_stRanges, uint64_t ulSize);
void __cdecl GLI_fn_vHwCloseRanges(GLI_tdstHwRanges *p_stRanges);
/* a range, first fit; 0 when there is none that large */
long __cdecl GLI_fn_bHwTakeRange(GLI_tdstHwRanges *p_stRanges, uint64_t ulSize, uint64_t *p_ulOffset);
/* a range given back, joined to its neighbours */
void __cdecl GLI_fn_vHwGiveRange(GLI_tdstHwRanges *p_stRanges, uint64_t ulOffset, uint64_t ulSize);

/* the element's vertices (GLI_C_lHwVertexWords each): normals (the object's, else the
   faces' sum), tangents from the faces' UV derivatives, orthogonal to the normal */
void __cdecl GLI_fn_vHwBuildVertices(const GLI_tdstHwElementDesc *p_stElement, float *d_xVertex);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* GLI_HWSHARED_H */
