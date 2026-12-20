#include "GLI/Proj.h"
#include "GLI/Camera.h"
#include "MTH/MTH_fopt.h"
#include "GLI/GLI_BigGlobals.h"

#include "GLD/GLD_Pub.h"
#include "GLI/Vpt3D.h"

void __cdecl GLI_xSerialProjectionNoTrans  (	struct GLI_tdstCamera_ *p_stCam ,
								long lNbOfVertex ,
								struct GLI_tdstAligned3DVector_ *p_stSource ,
								struct GLI_tdstAligned2DVector_ *p_stDest )
{
    GLI_tdstAligned2DVector *p_stLast;
    MTH_tdxReal              xClip;
    MTH_tdxReal              xInter;
    MTH_tdxReal              xInv;

    p_stLast = p_stDest + lNbOfVertex;
    xClip = 8000.0f;
    for (; p_stDest < p_stLast; p_stDest++, p_stSource++)
    {
        if (MTH_M_lInterpretFloatAsLong(p_stSource->xZ) < MTH_M_lInterpretFloatAsLong(p_stCam->xNear))
        {
            MTH_M_ulInterpretFloatAsLong(p_stDest->xOoZ) |= 0x80000000;
            MTH_M_ulInterpretFloatAsLong(p_stDest->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stSource->xX) & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
            MTH_M_ulInterpretFloatAsLong(p_stDest->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stSource->xY) & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
        }
        else
        {
            xInv = MTH_fn_fInverseOpt(p_stSource->xZ);
            p_stDest->xOoZ = xInv;
            xInter = p_stCam->xScreen * xInv;
            p_stDest->xOoZ = xInv * 0.25f;
            p_stDest->xX = p_stCam->stScale.xX * xInter * p_stSource->xX;
            p_stDest->xY = p_stSource->xY * p_stCam->stScale.xY * xInter;
        }
    }
}

void __cdecl GLI_xSerialProjection ( struct GLI_tdstCamera_ *p_stCam ,
                        long lNbOfVertex ,
                        struct GLI_tdstAligned3DVector_  *p_stSource ,
                        struct GLI_tdstAligned2DVector_  *p_stDest )
{
    GLI_tdstAligned2DVector *p_stLast;
    MTH_tdxReal              xClip;
    MTH_tdxReal              xInter;
    MTH_tdxReal              xInv;
    long                     lIndex;

    p_stLast = p_stDest + lNbOfVertex;
    xClip = 8000.0f;
    switch (p_stCam->lCameraMode)
    {
    case GLI_C_lPersCamWithDistorsion:
    case GLI_C_lPersCamWithoutDistorsion:
        for (; p_stDest < p_stLast; p_stDest++, p_stSource++)
        {
            if (MTH_M_lInterpretFloatAsLong(p_stSource->xZ) < MTH_M_lInterpretFloatAsLong(p_stCam->xNear))
            {
                MTH_M_ulInterpretFloatAsLong(p_stDest->xOoZ) |= 0x80000000;
                MTH_M_ulInterpretFloatAsLong(p_stDest->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stSource->xX) & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
                MTH_M_ulInterpretFloatAsLong(p_stDest->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stSource->xY) & 0x80000000) | MTH_M_ulInterpretFloatAsLong(xClip);
            }
            else
            {
                xInv = MTH_fn_fInverseOpt(p_stSource->xZ);
                p_stDest->xOoZ = xInv;
                xInter = p_stCam->xScreen * xInv;
                p_stDest->xOoZ = xInv * 0.25f;
                p_stDest->xX = p_stSource->xX * p_stCam->stScale.xX * xInter + p_stCam->stTrans.xX;
                p_stDest->xY = p_stCam->stScale.xY * p_stSource->xY * xInter + p_stCam->stTrans.xY;
            }
        }
        break;
    case GLI_C_lIsoCamWithDistorsion:
    case GLI_C_lIsoCamWithoutDistorsion:
        for (lIndex = 0; lIndex < lNbOfVertex; lIndex++)
        {
            if (p_stSource[lIndex].xZ < p_stCam->xNear)
                continue;
            p_stDest[lIndex].xOoZ = 1.0f;
            p_stDest[lIndex].xX = p_stCam->stScale.xX * p_stSource[lIndex].xX + p_stCam->stTrans.xX;
            p_stDest[lIndex].xY = p_stCam->stScale.xY * p_stSource[lIndex].xY + p_stCam->stTrans.xY;
        }
        break;
    }
}

void __cdecl GLI_xSerialDotProductAligned(long lNbOfValues, GLI_tdstAligned3DVector *p_stSrc,
                                                 float *p_xDst, float *p_xVec)
{
    float *p_xEnd = p_xDst + lNbOfValues;
    if (p_xDst < p_xEnd) {
        do {
            *p_xDst++ = p_stSrc->xY * p_xVec[1] + p_stSrc->xX * p_xVec[0] + p_stSrc->xZ * p_xVec[2];
            p_stSrc++;
        } while (p_xDst < p_xEnd);
    }
}

void GLI_xSerialLinearOp ( long lNbOfVertex , MTH3D_tdstVector *p_stSource , GLI_tdstAligned3DVector *p_stDest , POS_tdstCompletePosition *p_stMatrix )
{
    MTH3D_tdstMatrix stMat;
    MTH3D_tdstVector stT;
    GLI_tdstAligned3DVector *p_stLast;

    /* 0x42CA5D */
    POS_fn_vGetTransformMatrix(p_stMatrix, &stMat.stCol_0, &stMat.stCol_1, &stMat.stCol_2);
    MTH3D_M_vTranspMatrix(&stMat, &stMat);
    POS_fn_vGetTranslationVector(p_stMatrix, &stT);

    p_stLast = p_stDest + lNbOfVertex;
    for ( ; p_stDest < p_stLast ; p_stDest++ )
    {

        p_stDest->xX = p_stSource->xY * stMat.stCol_0.xY + p_stSource->xX * stMat.stCol_0.xX + p_stSource->xZ * stMat.stCol_0.xZ + stT.xX;
        p_stDest->xY = p_stSource->xY * stMat.stCol_1.xY + p_stSource->xX * stMat.stCol_1.xX + p_stSource->xZ * stMat.stCol_1.xZ + stT.xY;
        p_stDest->xZ = p_stSource->xY * stMat.stCol_2.xY + p_stSource->xX * stMat.stCol_2.xX + p_stSource->xZ * stMat.stCol_2.xZ + stT.xZ;
        p_stSource++;
    }
}

void __cdecl GLI_xNewSerialLinearProjOpZClip(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar5;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    float             xFar;

    /* 0x42CB3A */
    fScaleX = p_stGlobals->p_stCurrentCamera->stScale.xX * p_stGlobals->p_stCurrentCamera->xScreen;
    /* 0x42CB5A */
    xFar    = 8000.0f;
    fScaleY = p_stGlobals->p_stCurrentCamera->stScale.xY * p_stGlobals->p_stCurrentCamera->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar3 = stK.xY; fVar2 = stK.xX; fVar5 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar5;
    stK.xY = stJ.xZ; stI.xZ = fVar2; stJ.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    if (p_stPoint < p_stLast) {
        p_stScreen = p_stGlobals->GLI_ScreenPoint;
        do {

            p_stPoint->xX = p_stSrc->xY * stI.xY + p_stSrc->xX * stI.xX + p_stSrc->xZ * stI.xZ + stT.xX;
            p_stPoint->xY = p_stSrc->xY * stJ.xY + p_stSrc->xX * stJ.xX + p_stSrc->xZ * stJ.xZ + stT.xY;
            p_stPoint->xZ = p_stSrc->xY * stK.xY + p_stSrc->xX * stK.xX + p_stSrc->xZ * stK.xZ + stT.xZ;

            if (*(int *)&p_stPoint->xZ < *(int *)&p_stGlobals->p_stCurrentCamera->xNear) {
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xOoZ) |= 0x80000000UL;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xX) & 0x80000000UL) | MTH_M_ulInterpretFloatAsLong(xFar);
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xY) & 0x80000000UL) | MTH_M_ulInterpretFloatAsLong(xFar);
            } else {

                fVar5 = MTH_fn_fInverseOpt(p_stPoint->xZ);
                p_stScreen->xX = fVar5 * fScaleX * p_stPoint->xX + p_stGlobals->p_stCurrentCamera->stTrans.xX;
                p_stScreen->xY = fVar5 * fScaleY * p_stPoint->xY + p_stGlobals->p_stCurrentCamera->stTrans.xY;
                p_stScreen->xOoZ = fVar5 * 0.25f;
            }
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}
#include "GLI/watrplan.h"

void __cdecl GLI_PC_fn_vTransformObjectVerticesSinusClipped(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar4;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    float             fZ;
    float             fRecip;
    float             xFar;

    fScaleX = p_stGlobals->p_stCurrentCamera->stScale.xX * p_stGlobals->p_stCurrentCamera->xScreen;

    xFar    = 8000.0f;
    fScaleY = p_stGlobals->p_stCurrentCamera->stScale.xY * p_stGlobals->p_stCurrentCamera->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar4 = stK.xY; fVar3 = stK.xX; fVar2 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar2;
    stK.xY = stJ.xZ; stJ.xZ = fVar4; stI.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    if (p_stPoint < p_stLast) {
        p_stScreen = p_stGlobals->GLI_ScreenPoint;
        do {
            p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
            p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
            p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
            GLI_vSinusEffetOn3DVertex(&p_stPoint->xX);

            if (*(int *)&p_stPoint->xZ < *(int *)&p_stGlobals->p_stCurrentCamera->xNear) {
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xOoZ) |= 0x80000000UL;
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xX) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xX) & 0x80000000UL) | MTH_M_ulInterpretFloatAsLong(xFar);
                MTH_M_ulInterpretFloatAsLong(p_stScreen->xY) = (~MTH_M_ulInterpretFloatAsLong(p_stPoint->xY) & 0x80000000UL) | MTH_M_ulInterpretFloatAsLong(xFar);
            } else {
                fZ = p_stPoint->xZ;

                fRecip = MTH_fn_fInverseOpt(fZ);
                p_stScreen->xX = fRecip * fScaleX * p_stPoint->xX + p_stGlobals->p_stCurrentCamera->stTrans.xX;
                p_stScreen->xY = fRecip * fScaleY * p_stPoint->xY + p_stGlobals->p_stCurrentCamera->stTrans.xY;
                p_stScreen->xOoZ = fRecip * 0.25f;
            }
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}

void __cdecl GLI_xNewSerialLinearProjOpNoZClip(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar5;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;

    fScaleX = p_stGlobals->p_stCurrentCamera->stScale.xX * p_stGlobals->p_stCurrentCamera->xScreen;
    fScaleY = p_stGlobals->p_stCurrentCamera->stScale.xY * p_stGlobals->p_stCurrentCamera->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar3 = stK.xY; fVar2 = stK.xX; fVar5 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar5;
    stK.xY = stJ.xZ; stI.xZ = fVar2; stJ.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    p_stScreen = p_stGlobals->GLI_ScreenPoint;
    for (; p_stPoint < p_stLast; p_stPoint++, p_stScreen++) {
        p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
        p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
        p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
        /* 0x42CFA2 */
        fVar5 = MTH_fn_fInverseOpt(p_stPoint->xZ);
        p_stScreen->xX = p_stPoint->xX * fVar5 * fScaleX + p_stGlobals->p_stCurrentCamera->stTrans.xX;
        p_stScreen->xY = fVar5 * fScaleY * p_stPoint->xY + p_stGlobals->p_stCurrentCamera->stTrans.xY;
        p_stScreen->xOoZ = fVar5 * 0.25f;
        p_stSrc++;
    }
}

void __cdecl GLI_PC_fn_vTransformObjectVerticesSinus(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals)
{
    MTH3D_tdstVector  stI, stJ, stK, stT;
    float             fVar2, fVar3, fVar4;
    float             fScaleX, fScaleY;
    MTH3D_tdstVector        *p_stSrc;
    GLI_tdstAligned3DVector *p_stPoint;
    GLI_tdstAligned3DVector *p_stLast;
    GLI_tdstAligned2DVector *p_stScreen;
    float             fZ;
    float             fRecip;

    fScaleX = p_stGlobals->p_stCurrentCamera->stScale.xX * p_stGlobals->p_stCurrentCamera->xScreen;
    fScaleY = p_stGlobals->p_stCurrentCamera->stScale.xY * p_stGlobals->p_stCurrentCamera->xScreen;
    POS_fn_vGetTransformMatrix(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stI, &stJ, &stK);
    fVar4 = stK.xY; fVar3 = stK.xX; fVar2 = stJ.xX;
    stJ.xX = stI.xY; stK.xX = stI.xZ; stI.xY = fVar2;
    stK.xY = stJ.xZ; stJ.xZ = fVar4; stI.xZ = fVar3;
    POS_fn_vGetTranslationVector(&p_stGlobals->gs_st_CurrentMatrixMultiplyedWithCameraMatrix, &stT);

    p_stPoint = p_stGlobals->GLI_TurnedScaledDisplecedPoint;
    p_stSrc = p_stGlobals->p_stObj->d_stListOfPoints;
    p_stLast = p_stPoint + p_stGlobals->p_stObj->xNbPoints;
    p_stScreen = p_stGlobals->GLI_ScreenPoint;
    if (p_stPoint < p_stLast) {
        do {
            p_stPoint->xX = p_stSrc->xZ * stI.xZ + p_stSrc->xX * stI.xX + p_stSrc->xY * stI.xY + stT.xX;
            p_stPoint->xY = p_stSrc->xZ * stJ.xZ + p_stSrc->xX * stJ.xX + p_stSrc->xY * stJ.xY + stT.xY;
            p_stPoint->xZ = p_stSrc->xZ * stK.xZ + p_stSrc->xX * stK.xX + p_stSrc->xY * stK.xY + stT.xZ;
            GLI_vSinusEffetOn3DVertex(&p_stPoint->xX);
            fZ = p_stPoint->xZ;

            fRecip = MTH_fn_fInverseOpt(fZ);
            p_stScreen->xX = p_stPoint->xX * fRecip * fScaleX + p_stGlobals->p_stCurrentCamera->stTrans.xX;
            p_stScreen->xY = fRecip * fScaleY * p_stPoint->xY + p_stGlobals->p_stCurrentCamera->stTrans.xY;
            p_stScreen->xOoZ = p_stGlobals->p_stCurrentCamera->xNear * fRecip;
            p_stPoint++;
            p_stScreen++;
            p_stSrc++;
        } while (p_stPoint < p_stLast);
    }
}
