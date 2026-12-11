/*
 ----------------------------------------------------------------------------------------
  hw_shared.c : what the hardware branches of the renderer modules without Direct3D share
  (GliGL3vf/GLI_HwShared.h): the vertices of a resident element and the free ranges of the
  buffers that hold the elements. Device-independent: the OpenGL and Vulkan drivers compile
  the same file.
 ----------------------------------------------------------------------------------------
 */
#include "GliGL3vf/GLI_HwShared.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---- free ranges -------------------------------------------------------------------- */

long __cdecl GLI_fn_bHwInitRanges(GLI_tdstHwRanges *p_stRanges, uint64_t ulSize)
{
    p_stRanges->d_stFree = (GLI_tdstHwRange *)malloc(GLI_C_lHwMaxFreeRanges * sizeof(GLI_tdstHwRange));
    if ( p_stRanges->d_stFree == NULL )
    {
        p_stRanges->lNbFree = 0;
        return 0;
    }
    p_stRanges->lNbFree = 1;
    p_stRanges->d_stFree[0].ulOffset = 0;
    p_stRanges->d_stFree[0].ulSize = ulSize;
    return 1;
}

void __cdecl GLI_fn_vHwCloseRanges(GLI_tdstHwRanges *p_stRanges)
{
    free(p_stRanges->d_stFree);
    p_stRanges->d_stFree = NULL;
    p_stRanges->lNbFree = 0;
}

long __cdecl GLI_fn_bHwTakeRange(GLI_tdstHwRanges *p_stRanges, uint64_t ulSize, uint64_t *p_ulOffset)
{
    long lRange;

    for ( lRange = 0 ; lRange < p_stRanges->lNbFree ; lRange++ )
    {
        GLI_tdstHwRange *p_stRange = &p_stRanges->d_stFree[lRange];

        if ( p_stRange->ulSize >= ulSize )
        {
            *p_ulOffset = p_stRange->ulOffset;
            p_stRange->ulOffset += ulSize;
            p_stRange->ulSize -= ulSize;
            if ( p_stRange->ulSize == 0 )
            {
                memmove(p_stRange, p_stRange + 1, (size_t)(p_stRanges->lNbFree - lRange - 1) * sizeof(GLI_tdstHwRange));
                p_stRanges->lNbFree--;
            }
            return 1;
        }
    }
    return 0;
}

void __cdecl GLI_fn_vHwGiveRange(GLI_tdstHwRanges *p_stRanges, uint64_t ulOffset, uint64_t ulSize)
{
    GLI_tdstHwRange *d_stFree = p_stRanges->d_stFree;
    long lRange = 0;

    while ( lRange < p_stRanges->lNbFree && d_stFree[lRange].ulOffset < ulOffset )
    {
        lRange++;
    }
    if ( lRange > 0 && d_stFree[lRange - 1].ulOffset + d_stFree[lRange - 1].ulSize == ulOffset )
    {
        d_stFree[lRange - 1].ulSize += ulSize;
        if ( lRange < p_stRanges->lNbFree && ulOffset + ulSize == d_stFree[lRange].ulOffset )
        {
            d_stFree[lRange - 1].ulSize += d_stFree[lRange].ulSize;
            memmove(&d_stFree[lRange], &d_stFree[lRange + 1], (size_t)(p_stRanges->lNbFree - lRange - 1) * sizeof(GLI_tdstHwRange));
            p_stRanges->lNbFree--;
        }
        return;
    }
    if ( lRange < p_stRanges->lNbFree && ulOffset + ulSize == d_stFree[lRange].ulOffset )
    {
        d_stFree[lRange].ulOffset = ulOffset;
        d_stFree[lRange].ulSize += ulSize;
        return;
    }
    if ( p_stRanges->lNbFree == GLI_C_lHwMaxFreeRanges )
    {
        /* the list is full: the range stays unused until the chunk is freed */
        return;
    }
    memmove(&d_stFree[lRange + 1], &d_stFree[lRange], (size_t)(p_stRanges->lNbFree - lRange) * sizeof(GLI_tdstHwRange));
    d_stFree[lRange].ulOffset = ulOffset;
    d_stFree[lRange].ulSize = ulSize;
    p_stRanges->lNbFree++;
}

/* ---- vertices ---------------------------------------------------------------------- */

void __cdecl GLI_fn_vHwBuildVertices(const GLI_tdstHwElementDesc *p_stElement, float *d_xVertex)
{
    long lVertex, lTriangle, lCorner;
    float *d_xBitangent = (float *)calloc((size_t)p_stElement->lNbVertices * 3, sizeof(float));

    memset(d_xVertex, 0, (size_t)p_stElement->lNbVertices * GLI_C_ulHwVertexBytes);
    for ( lVertex = 0 ; lVertex < p_stElement->lNbVertices ; lVertex++ )
    {
        float *p_xVertex = &d_xVertex[lVertex * GLI_C_lHwVertexWords];
        uint32_t ulPoint = p_stElement->d_uwPoint != NULL ? p_stElement->d_uwPoint[lVertex] : 0;

        memcpy(&p_xVertex[12], &ulPoint, sizeof(ulPoint));
        p_xVertex[0] = p_stElement->d_xPosition[3 * lVertex + 0];
        p_xVertex[1] = p_stElement->d_xPosition[3 * lVertex + 1];
        p_xVertex[2] = p_stElement->d_xPosition[3 * lVertex + 2];
        if ( p_stElement->d_xNormal != NULL )
        {
            p_xVertex[3] = p_stElement->d_xNormal[3 * lVertex + 0];
            p_xVertex[4] = p_stElement->d_xNormal[3 * lVertex + 1];
            p_xVertex[5] = p_stElement->d_xNormal[3 * lVertex + 2];
        }
        p_xVertex[6] = p_stElement->d_xUV[2 * lVertex + 0];
        p_xVertex[7] = p_stElement->d_xUV[2 * lVertex + 1];
    }
    for ( lTriangle = 0 ; lTriangle < p_stElement->lNbTriangles ; lTriangle++ )
    {
        const unsigned short *p_uwIndex = &p_stElement->d_uwIndex[3 * lTriangle];
        const float *p_x0 = &d_xVertex[p_uwIndex[0] * GLI_C_lHwVertexWords];
        const float *p_x1 = &d_xVertex[p_uwIndex[1] * GLI_C_lHwVertexWords];
        const float *p_x2 = &d_xVertex[p_uwIndex[2] * GLI_C_lHwVertexWords];
        float a3_xE1[3], a3_xE2[3], a3_xT[3], a3_xB[3], a3_xN[3];
        float xDU1 = p_x1[6] - p_x0[6], xDV1 = p_x1[7] - p_x0[7];
        float xDU2 = p_x2[6] - p_x0[6], xDV2 = p_x2[7] - p_x0[7];
        float xDet = xDU1 * xDV2 - xDU2 * xDV1;
        long i;

        for ( i = 0 ; i < 3 ; i++ )
        {
            a3_xE1[i] = p_x1[i] - p_x0[i];
            a3_xE2[i] = p_x2[i] - p_x0[i];
        }
        a3_xN[0] = a3_xE1[1] * a3_xE2[2] - a3_xE1[2] * a3_xE2[1];
        a3_xN[1] = a3_xE1[2] * a3_xE2[0] - a3_xE1[0] * a3_xE2[2];
        a3_xN[2] = a3_xE1[0] * a3_xE2[1] - a3_xE1[1] * a3_xE2[0];
        for ( i = 0 ; i < 3 ; i++ )
        {
            a3_xT[i] = xDet != 0.0f ? (a3_xE1[i] * xDV2 - a3_xE2[i] * xDV1) / xDet : 0.0f;
            a3_xB[i] = xDet != 0.0f ? (a3_xE2[i] * xDU1 - a3_xE1[i] * xDU2) / xDet : 0.0f;
        }
        for ( lCorner = 0 ; lCorner < 3 ; lCorner++ )
        {
            float *p_xVertex = &d_xVertex[p_uwIndex[lCorner] * GLI_C_lHwVertexWords];

            for ( i = 0 ; i < 3 ; i++ )
            {
                if ( p_stElement->d_xNormal == NULL )
                {
                    p_xVertex[3 + i] += a3_xN[i];   /* area-weighted face normal */
                }
                p_xVertex[8 + i] += a3_xT[i];
                if ( d_xBitangent != NULL )
                {
                    d_xBitangent[3 * p_uwIndex[lCorner] + i] += a3_xB[i];
                }
            }
        }
    }
    for ( lVertex = 0 ; lVertex < p_stElement->lNbVertices ; lVertex++ )
    {
        float *p_xN = &d_xVertex[lVertex * GLI_C_lHwVertexWords + 3];
        float *p_xT = &d_xVertex[lVertex * GLI_C_lHwVertexWords + 8];
        float xLength, xDot;

        if ( p_stElement->d_xNormal == NULL )
        {
            xLength = (float)sqrt(p_xN[0] * p_xN[0] + p_xN[1] * p_xN[1] + p_xN[2] * p_xN[2]);
            if ( xLength > 0.0f )
            {
                p_xN[0] /= xLength;
                p_xN[1] /= xLength;
                p_xN[2] /= xLength;
            }
        }
        /* Gram-Schmidt against the normal; w: the UV space's handedness */
        xDot = p_xN[0] * p_xT[0] + p_xN[1] * p_xT[1] + p_xN[2] * p_xT[2];
        p_xT[0] -= p_xN[0] * xDot;
        p_xT[1] -= p_xN[1] * xDot;
        p_xT[2] -= p_xN[2] * xDot;
        xLength = (float)sqrt(p_xT[0] * p_xT[0] + p_xT[1] * p_xT[1] + p_xT[2] * p_xT[2]);
        if ( xLength > 0.0f )
        {
            p_xT[0] /= xLength;
            p_xT[1] /= xLength;
            p_xT[2] /= xLength;
        }
        p_xT[3] = 1.0f;
        if ( d_xBitangent != NULL )
        {
            const float *p_xB = &d_xBitangent[3 * lVertex];
            float a3_xC[3];

            a3_xC[0] = p_xN[1] * p_xT[2] - p_xN[2] * p_xT[1];
            a3_xC[1] = p_xN[2] * p_xT[0] - p_xN[0] * p_xT[2];
            a3_xC[2] = p_xN[0] * p_xT[1] - p_xN[1] * p_xT[0];
            if ( a3_xC[0] * p_xB[0] + a3_xC[1] * p_xB[1] + a3_xC[2] * p_xB[2] < 0.0f )
            {
                p_xT[3] = -1.0f;
            }
        }
    }
    free(d_xBitangent);
}
