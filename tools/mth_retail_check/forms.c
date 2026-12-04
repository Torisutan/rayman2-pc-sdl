/* The position functions of POS/Position.c behind wrappers that take and give words (float bits).
 * Built with the engine's flags and target prefix, as Position.c; see check.c. */
#include <string.h>
#include "POS/POS_types.h"
#include "check.h"

void POS_fn_vRotatePositionAroundAxisNoTranslation(POS_tdxHandleToPosition _hPos,
                                                    MTH3D_tdstVector *_p_stAxisVector,
                                                    MTH_tdxReal _xAngle);

/* Position.c reads it; the engine points it at an identity position */
POS_tdstCompletePosition POS_g_stIdentityMatrix;
POS_tdstCompletePosition *POS_g_p_stIdentityMatrix = &POS_g_stIdentityMatrix;

#define C_ulPosWords 22

/* ---- words <-> engine types ---------------------------------------------------------------- */

static void fn_vGetPos(POS_tdstCompletePosition *_p_stPos, const tduiWord *_p_uiIn)
{
    memset(_p_stPos, 0, sizeof(*_p_stPos));
    _p_stPos->ulType = _p_uiIn[0];
    memcpy(&_p_stPos->stTranslationVector, _p_uiIn + 1, 3 * sizeof(tduiWord));
    memcpy(&_p_stPos->stRotationMatrix, _p_uiIn + 4, 9 * sizeof(tduiWord));
    memcpy(&_p_stPos->stTransformMatrix, _p_uiIn + 13, 9 * sizeof(tduiWord));
}

static void fn_vPutPos(tduiWord *_p_uiOut, const POS_tdstCompletePosition *_p_stPos)
{
    _p_uiOut[0] = (tduiWord)_p_stPos->ulType;
    memcpy(_p_uiOut + 1, &_p_stPos->stTranslationVector, 3 * sizeof(tduiWord));
    memcpy(_p_uiOut + 4, &_p_stPos->stRotationMatrix, 9 * sizeof(tduiWord));
    memcpy(_p_uiOut + 13, &_p_stPos->stTransformMatrix, 9 * sizeof(tduiWord));
}

static MTH_tdxReal fn_xGetReal(const tduiWord *_p_uiIn)
{
    MTH_tdxReal xValue;
    memcpy(&xValue, _p_uiIn, sizeof(xValue));
    return xValue;
}

/* ---- forms ---------------------------------------------------------------------------------- */

/* POS_fn_vNormalizeMatrix: pos -> pos */
static void fn_vNormalizeMatrix(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stPos;
    fn_vGetPos(&stPos, _p_uiIn);
    POS_fn_vNormalizeMatrix(&stPos);
    fn_vPutPos(_p_uiOut, &stPos);
}

/* MEC_fn_vCorrectMatrix's two calls (MEC/MECTools.c): pos, scale x y z -> pos */
static void fn_vCorrectMatrix(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stPos;
    MTH3D_tdstVector stI, stJ, stK;
    fn_vGetPos(&stPos, _p_uiIn);
    memset(&stI, 0, sizeof(stI));
    memset(&stJ, 0, sizeof(stJ));
    memset(&stK, 0, sizeof(stK));
    memcpy(&stI.xX, _p_uiIn + C_ulPosWords + 0, sizeof(tduiWord));
    memcpy(&stJ.xY, _p_uiIn + C_ulPosWords + 1, sizeof(tduiWord));
    memcpy(&stK.xZ, _p_uiIn + C_ulPosWords + 2, sizeof(tduiWord));
    POS_fn_vNormalizeMatrix(&stPos);
    POS_fn_vSetScaleMatrix(&stPos, &stI, &stJ, &stK);
    fn_vPutPos(_p_uiOut, &stPos);
}

/* POS_fn_vQuatToMat: x y z w -> matrix (9) */
static void fn_vQuatToMat(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    MTH3D_tdstMatrix stMatrix;
    POS_fn_vQuatToMat(&stMatrix, fn_xGetReal(_p_uiIn), fn_xGetReal(_p_uiIn + 1),
                      fn_xGetReal(_p_uiIn + 2), fn_xGetReal(_p_uiIn + 3));
    memcpy(_p_uiOut, &stMatrix, 9 * sizeof(tduiWord));
}

/* POS_fn_vInvertMatrix: pos -> pos */
static void fn_vInvertMatrix(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stSrc, stDest;
    fn_vGetPos(&stSrc, _p_uiIn);
    memset(&stDest, 0, sizeof(stDest));
    POS_fn_vInvertMatrix(&stDest, &stSrc);
    fn_vPutPos(_p_uiOut, &stDest);
}

/* POS_fn_vInvertIsoMatrix: pos -> pos */
static void fn_vInvertIsoMatrix(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stSrc, stDest;
    fn_vGetPos(&stSrc, _p_uiIn);
    memset(&stDest, 0, sizeof(stDest));
    POS_fn_vInvertIsoMatrix(&stDest, &stSrc);
    fn_vPutPos(_p_uiOut, &stDest);
}

/* POS_fn_vMulMatrixMatrix: pos A, pos B -> pos */
static void fn_vMulMatrixMatrix(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stA, stB, stDest;
    fn_vGetPos(&stA, _p_uiIn);
    fn_vGetPos(&stB, _p_uiIn + C_ulPosWords);
    memset(&stDest, 0, sizeof(stDest));
    POS_fn_vMulMatrixMatrix(&stDest, &stA, &stB);
    fn_vPutPos(_p_uiOut, &stDest);
}

/* POS_fn_vMulMatrixVertex: pos, vertex -> vertex */
static void fn_vMulMatrixVertex(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stPos;
    MTH3D_tdstVector stSrc, stDest;
    fn_vGetPos(&stPos, _p_uiIn);
    memcpy(&stSrc, _p_uiIn + C_ulPosWords, 3 * sizeof(tduiWord));
    memset(&stDest, 0, sizeof(stDest));
    POS_fn_vMulMatrixVertex(&stDest, &stPos, &stSrc);
    memcpy(_p_uiOut, &stDest, 3 * sizeof(tduiWord));
}

/* POS_fn_vRotatePositionAroundAxisNoTranslation: pos, axis, angle -> pos */
static void fn_vRotateAroundAxis(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stPos;
    MTH3D_tdstVector stAxis;
    fn_vGetPos(&stPos, _p_uiIn);
    memcpy(&stAxis, _p_uiIn + C_ulPosWords, 3 * sizeof(tduiWord));
    POS_fn_vRotatePositionAroundAxisNoTranslation(&stPos, &stAxis, fn_xGetReal(_p_uiIn + C_ulPosWords + 3));
    fn_vPutPos(_p_uiOut, &stPos);
}

/* POS_fn_xGetMaxScale: pos -> real (stored to a float, as its callers do) */
static void fn_vGetMaxScale(const tduiWord *_p_uiIn, tduiWord *_p_uiOut)
{
    POS_tdstCompletePosition stPos;
    volatile MTH_tdxReal xResult;
    MTH_tdxReal xCopy;
    fn_vGetPos(&stPos, _p_uiIn);
    xResult = POS_fn_xGetMaxScale(&stPos);
    xCopy = xResult;
    memcpy(_p_uiOut, &xCopy, sizeof(tduiWord));
}

/* Same order as FORMS in tools/mth_retail_check.py */
const tdstForm g_a_stForm[] =
{
    { "POS_fn_vNormalizeMatrix", C_ulPosWords, C_ulPosWords, fn_vNormalizeMatrix },
    { "MEC_fn_vCorrectMatrix", C_ulPosWords + 3, C_ulPosWords, fn_vCorrectMatrix },
    { "POS_fn_vQuatToMat", 4, 9, fn_vQuatToMat },
    { "POS_fn_vInvertMatrix", C_ulPosWords, C_ulPosWords, fn_vInvertMatrix },
    { "POS_fn_vInvertIsoMatrix", C_ulPosWords, C_ulPosWords, fn_vInvertIsoMatrix },
    { "POS_fn_vMulMatrixMatrix", 2 * C_ulPosWords, C_ulPosWords, fn_vMulMatrixMatrix },
    { "POS_fn_vMulMatrixVertex", C_ulPosWords + 3, 3, fn_vMulMatrixVertex },
    { "POS_fn_vRotatePositionAroundAxisNoTranslation", C_ulPosWords + 4, C_ulPosWords, fn_vRotateAroundAxis },
    { "POS_fn_xGetMaxScale", C_ulPosWords, 1, fn_vGetMaxScale }
};

const unsigned int g_uiNbForms = sizeof(g_a_stForm) / sizeof(g_a_stForm[0]);

/* 0 when the engine types are not laid out as the words */
int fn_bInitForms(void)
{
    if (sizeof(MTH3D_tdstVector) != 3 * sizeof(tduiWord) || sizeof(MTH3D_tdstMatrix) != 9 * sizeof(tduiWord))
        return 0;
    POS_fn_vSetIdentityMatrix(POS_g_p_stIdentityMatrix);
    return 1;
}

