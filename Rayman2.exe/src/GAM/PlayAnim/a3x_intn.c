#include "GAM/PlayAnim/Interpol/a3x_mem.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "MTH/MTH_flt.h"

#include "GAM/PlayAnim/Interpol/a3x_int.h"

static const unsigned long A3X_xInterpParamScale_bits = 0x39000000u;
#define A3X_xInterpParamScale (*(const float *)&A3X_xInterpParamScale_bits)

/* 0x0049FAC8 */
extern SEB_xReal xEps;

#define A3X_xScaleEqualEps      0.01
#define A3X_FX_SinIdx(x)        (ax_SinTab[(unsigned long)(x) & 0x1fffUL])

/* 0x00419BD0 */
void __cdecl fn_v_InterpolBetweenKeys(tdstKeyFrame *_p_stKey1, tdstKeyFrame *_p_stKey2,
                                      tdstChannel *_p_stChannel, void *_p_stCompletePosition,
                                      register unsigned short _uwInterpolated, register SEB_xReal _xT)
{
    tdxMatrix33         a3a3_xMtxOri, a3a3_xMtxTra;
    tdxVector3          a3_xPosition;

    static tdxQuater4   a4_xQuatI, a4_xQuatS1, a4_xQuatS2;   /* 0x004A7180 */
    static tdxMatrix33  a3a3_xMtxOriSca, a3a3_xMtxSca;       /* 0x004A7110 */
    static tdxVector3   a3_xVecSca;                          /* 0x004A7138 */
    SEB_xReal           xSinOmega;
    SEB_xReal           xCoef1, xCoef2;
    tdxVector3         *p_Vect1, *p_Vect2;
    short               swOmega, swCosOmega, swTbyOmega;

    POS_fn_vSetIdentityMatrix(_p_stCompletePosition);

    MTH3D_M_vSetIdentityMatrix((MTH3D_tdstMatrix *)a3a3_xMtxOri);
    MTH3D_M_vSetIdentityMatrix((MTH3D_tdstMatrix *)a3a3_xMtxTra);
    MTH3D_M_vNullVector((MTH3D_tdstVector *)a3_xPosition);

    if ((_xT == MTH_C_ZERO) || ((_p_stKey1->uwMask & SEB_xMaskQuatOri) != 0x0000))
    {
        if ((_p_stKey1->uwMask & SEB_xMaskIdQuatOri) == 0x0000)
        {
            fn_v_ExpandQuat(a4_xQuatI, p_a4_xQuaternions[_p_stKey1->uwNumOfQuatOri]);
            fn_v_QuatToMatrix(a3a3_xMtxOri, a4_xQuatI);
            POS_fn_vSetRotationMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxOri[0],
                                      (MTH3D_tdstVector *)a3a3_xMtxOri[1], (MTH3D_tdstVector *)a3a3_xMtxOri[2]);
        }
    }
    else
    {
        fn_v_ExpandQuat(a4_xQuatS1, p_a4_xQuaternions[_p_stKey1->uwNumOfQuatOri]);
        fn_v_ExpandQuat(a4_xQuatS2, p_a4_xQuaternions[_p_stKey2->uwNumOfQuatOri]);
        fn_v_InterpolQuatWithOmega(a4_xQuatI, a4_xQuatS1, a4_xQuatS2, _xT, _p_stKey1->uwAngQuatOri);
        fn_v_QuatToMatrix(a3a3_xMtxOri, a4_xQuatI);
        POS_fn_vSetRotationMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxOri[0],
                                  (MTH3D_tdstVector *)a3a3_xMtxOri[1], (MTH3D_tdstVector *)a3a3_xMtxOri[2]);
    }

    if (((_p_stKey1->uwMask & (SEB_xMaskScaleValues | SEB_xMaskIdScaleValues)) == (SEB_xMaskScaleValues | SEB_xMaskIdScaleValues))
        || ((_xT == MTH_C_ZERO) && ((_p_stKey1->uwMask & SEB_xMaskIdScaleValues) != 0x0000)))
    {
        MTH3D_M_vCopyMatrix((MTH3D_tdstMatrix *)a3a3_xMtxTra, (MTH3D_tdstMatrix *)a3a3_xMtxOri);
    }

    else
    {
        fn_v_InterpolVect(a3_xVecSca, p_a3_xVectors[_p_stKey1->uwNumOfScaleValues],
                                     p_a3_xVectors[_p_stKey2->uwNumOfScaleValues], _xT);

        if ((_xT == MTH_C_ZERO) || ((_p_stKey1->uwMask & SEB_xMaskQuatSca) != 0x0000))
        {
            if ((_p_stKey1->uwMask & SEB_xMaskIdQuatSca) != 0x0000)
            {

                if (MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[1], A3X_xScaleEqualEps) &&
                    MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[2], A3X_xScaleEqualEps))
                {
                    POS_fn_vSetZoomMatrix(_p_stCompletePosition, a3_xVecSca[0]);
                    POS_fn_vGetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                               (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
                }
                else
                {
                    fn_v_MatrixByDia(a3a3_xMtxTra, a3a3_xMtxOri, a3_xVecSca);
                    POS_fn_vSetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                               (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
                }
            }
            else
            {
                fn_v_ExpandQuat(a4_xQuatI, p_a4_xQuaternions[_p_stKey1->uwNumOfQuatSca]);
                fn_v_QuatToMatrix(a3a3_xMtxOriSca, a4_xQuatI);

                if (MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[1], A3X_xScaleEqualEps) &&
                    MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[2], A3X_xScaleEqualEps))
                {
                    POS_fn_vSetZoomMatrix(_p_stCompletePosition, a3_xVecSca[0]);
                    POS_fn_vGetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                               (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
                }
                else
                {
                    fn_v_RotDiaInvRot(a3a3_xMtxSca, a3a3_xMtxOriSca, a3_xVecSca);

                    fn_v_MultMatrix( a3a3_xMtxTra, a3a3_xMtxOri, a3a3_xMtxSca );
                    POS_fn_vSetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                               (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
                }
            }
        }
        else
        {
            fn_v_ExpandQuat(a4_xQuatS1, p_a4_xQuaternions[_p_stKey1->uwNumOfQuatSca]);
            fn_v_ExpandQuat(a4_xQuatS2, p_a4_xQuaternions[_p_stKey2->uwNumOfQuatSca]);
            fn_v_InterpolQuatWithOmega(a4_xQuatI, a4_xQuatS1, a4_xQuatS2, _xT, _p_stKey1->uwAngQuatSca);
            fn_v_QuatToMatrix(a3a3_xMtxOriSca, a4_xQuatI);

            if (MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[1], A3X_xScaleEqualEps) &&
                MTH_M_bEqualWithEpsilon(a3_xVecSca[0], a3_xVecSca[2], A3X_xScaleEqualEps))
            {
                POS_fn_vSetZoomMatrix(_p_stCompletePosition, a3_xVecSca[0]);
                POS_fn_vGetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                           (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
            }
            else
            {
                fn_v_RotDiaInvRot(a3a3_xMtxSca, a3a3_xMtxOriSca, a3_xVecSca);

                fn_v_MultMatrix( a3a3_xMtxTra, a3a3_xMtxOri, a3a3_xMtxSca );
                POS_fn_vSetTransformMatrix(_p_stCompletePosition, (MTH3D_tdstVector *)a3a3_xMtxTra[0],
                                           (MTH3D_tdstVector *)a3a3_xMtxTra[1], (MTH3D_tdstVector *)a3a3_xMtxTra[2]);
            }
        }
    }

    if ((_xT == MTH_C_ZERO) || (_p_stKey1->uwMask & SEB_xMaskPosition) != 0x0000)
    {
        float r_xDistMaster;

        p_Vect1 = &p_a3_xVectors[_p_stKey1->uwNumOfPosition];
        r_xDistMaster = _p_stKey1->xDistMaster;
        a3_xPosition[0] = MTH_M_xMul((*p_Vect1)[0], r_xDistMaster);
        a3_xPosition[1] = MTH_M_xMul((*p_Vect1)[1], r_xDistMaster);
        a3_xPosition[2] = MTH_M_xMul((*p_Vect1)[2], r_xDistMaster);
        POS_fn_vSetTranslationVector(_p_stCompletePosition, (MTH3D_tdstVector *)a3_xPosition);
    }
    else
    {
        if (_uwInterpolated == 0x0000)
        {

            fn_v_MatrixByVector(a3_xVecSca, a3a3_xMtxTra,
                                                 p_a3_xVectors[_p_stChannel->uwNumOfLocalPivotPos]);

            fn_v_InterpolVect(a3_xPosition, _p_stKey1->a3_xWorldPivotPosition,
                                         _p_stKey2->a3_xWorldPivotPosition, _xT);

            a3_xPosition[0] = MTH_M_xSub(a3_xPosition[0], a3_xVecSca[0]);
            a3_xPosition[1] = MTH_M_xSub(a3_xPosition[1], a3_xVecSca[1]);
            a3_xPosition[2] = MTH_M_xSub(a3_xPosition[2], a3_xVecSca[2]);
            POS_fn_vSetTranslationVector(_p_stCompletePosition, (MTH3D_tdstVector *)a3_xPosition);
        }
        else
        {

            if (MTH_M_bGreater(_p_stKey1->xDistMaster, xEps) || MTH_M_bGreater(_p_stKey2->xDistMaster, xEps))
            {
                p_Vect1 = &p_a3_xVectors[_p_stKey1->uwNumOfPosition];

                if ((_p_stKey1->uwMask & SEB_xMaskZeroAngCentre) != 0x0000)
                {

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
                    /* the retail compiler keeps the distance on the x87 stack (53 bits): each
                     * component is rounded once, at its store (docs/DEVIATIONS.md 65) */
                    double dDist = ((double)_p_stKey2->xDistMaster - _p_stKey1->xDistMaster) * _xT + _p_stKey1->xDistMaster;

                    a3_xPosition[0] = (SEB_xReal)(dDist * (*p_Vect1)[0]);
                    a3_xPosition[1] = (SEB_xReal)(dDist * (*p_Vect1)[1]);
                    a3_xPosition[2] = (SEB_xReal)(dDist * (*p_Vect1)[2]);
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
                    xCoef1 = MTH_M_xAdd(MTH_M_xMul(MTH_M_xSub(_p_stKey2->xDistMaster, _p_stKey1->xDistMaster), _xT), _p_stKey1->xDistMaster);

                    a3_xPosition[0] = MTH_M_xMul(xCoef1, (*p_Vect1)[0]);
                    a3_xPosition[1] = MTH_M_xMul(xCoef1, (*p_Vect1)[1]);
                    a3_xPosition[2] = MTH_M_xMul(xCoef1, (*p_Vect1)[2]);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
                    POS_fn_vSetTranslationVector(_p_stCompletePosition, (MTH3D_tdstVector *)a3_xPosition);
                }
                else
                {
                    p_Vect2 = &p_a3_xVectors[_p_stKey2->uwNumOfPosition];
                    swOmega = _p_stKey1->uwAngObjCentre;

                    swCosOmega = A3X_FX_SinIdx(swOmega & 0x0000FFFF);
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
                    /* the retail compiler keeps the inverse, the second coefficient and the
                     * distance on the x87 stack (53 bits) and truncates the unrounded product
                     * t * omega; only the first coefficient is stored as a float before the
                     * distance scales it; each component is rounded once, at its store
                     * (docs/DEVIATIONS.md 65) */
                    {
                        double dInv, dCoef1, dCoef2, dDist;

                        if (swCosOmega != 0)
                        {
                            dInv = 1.0 / (double)swCosOmega;
                            swTbyOmega = (short)((double)_xT * swOmega);
                            xCoef1 = (SEB_xReal)(A3X_FX_SinIdx(MTH_M_xSub(swOmega, swTbyOmega) & 0x0000FFFF) * dInv);
                            dCoef2 = A3X_FX_SinIdx(swTbyOmega & 0x0000FFFF) * dInv;
                        }
                        else
                        {
                            xCoef1 = MTH_M_xSub(MTH_C_ONE, _xT);
                            dCoef2 = _xT;
                        }

                        dDist = ((double)_p_stKey2->xDistMaster - _p_stKey1->xDistMaster) * _xT + _p_stKey1->xDistMaster;
                        dCoef1 = xCoef1 * dDist;
                        dCoef2 = dCoef2 * dDist;

                        a3_xPosition[0] = (SEB_xReal)(dCoef1 * (*p_Vect1)[0] + dCoef2 * (*p_Vect2)[0]);
                        a3_xPosition[1] = (SEB_xReal)(dCoef1 * (*p_Vect1)[1] + dCoef2 * (*p_Vect2)[1]);
                        a3_xPosition[2] = (SEB_xReal)(dCoef1 * (*p_Vect1)[2] + dCoef2 * (*p_Vect2)[2]);
                    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
                    if (swCosOmega != 0)
                    {
                        xSinOmega = MTH_M_xInv(swCosOmega);
                        swTbyOmega = (short)MTH_M_xMul(_xT, swOmega);
                        xCoef1 = MTH_M_xMul(A3X_FX_SinIdx(MTH_M_xSub(swOmega, swTbyOmega) & 0x0000FFFF), xSinOmega);
                        xCoef2 = MTH_M_xMul(A3X_FX_SinIdx(swTbyOmega & 0x0000FFFF), xSinOmega);
                    }
                    else
                    {
                        xCoef1 = MTH_M_xSub(MTH_C_ONE, _xT);
                        xCoef2 = _xT;
                    }

                    xSinOmega = MTH_M_xAdd(MTH_M_xMul(MTH_M_xSub(_p_stKey2->xDistMaster, _p_stKey1->xDistMaster), _xT), _p_stKey1->xDistMaster);
                    xCoef1 = MTH_M_xMul(xCoef1, xSinOmega);
                    xCoef2 = MTH_M_xMul(xCoef2, xSinOmega);

                    a3_xPosition[0] = MTH_M_xMulAddMul(xCoef1, (*p_Vect1)[0], xCoef2, (*p_Vect2)[0]);
                    a3_xPosition[1] = MTH_M_xMulAddMul(xCoef1, (*p_Vect1)[1], xCoef2, (*p_Vect2)[1]);
                    a3_xPosition[2] = MTH_M_xMulAddMul(xCoef1, (*p_Vect1)[2], xCoef2, (*p_Vect2)[2]);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
                    POS_fn_vSetTranslationVector(_p_stCompletePosition, (MTH3D_tdstVector *)a3_xPosition);
                }
            }
        }
    }
}
#include "GAM/PlayAnim.h"
#include "GAM/PlayAnim/Interpol/a3x_cach.h"
#include "GAM/PlayAnim/Interpol/a3x_intn.h"
#include "TMP/Tmp_Ext.h"
#include "GAM/PlayAnim/PlayEvts.h"

tdstEvent	*fn_p_GetEventsAddress(	tdstAnim3d		*_p_stAnim3d,
									unsigned long	_ulFrame,
									tdxHandleToObjectsTablesList _h_ObjectsTablesListElement)
{
	return	_p_stAnim3d->d_stAnimEvent;
}

/* 0x0041A400 */
void fn_vUpdateFrame(void * _p_stSuperObject,tdstFrame3d * _p_stFrame,tdstAnim3d * _p_stAnim3d,unsigned short _uwFrame)
{
    tdstA3dGENERAL  *p_stCurrentA3dGENERAL;
    tdstOnlyFrame   *p_stCurrentOnlyFrame;
    tdstChannel  *p_stCurrentChannel;
    tdstElement3d   *p_stCurrentElement3d;
    unsigned short   uwT_NTTO;
    unsigned short   uwCnt1;
    unsigned short   uwCorrectedFrame;

    unsigned short   uwNumOfA3dGENERAL;

    (void)_p_stSuperObject;
    uwNumOfA3dGENERAL = _p_stAnim3d->uwNumOfA3dGENERAL;

    if (_uwFrame >= _p_stAnim3d->uwNumberOfFrames)
        return;

    if (_p_stFrame->p_stAnim == _p_stAnim3d && _p_stFrame->uwFrameNumber == _uwFrame)
        return;

    _p_stFrame->p_stAnim = _p_stAnim3d;
    _p_stFrame->uwFrameNumber = _uwFrame;
    _p_stFrame->ucMatrixUpdated = FALSE;

    p_stCurrentA3dGENERAL = fn_p_GetA3dGENERAL(uwNumOfA3dGENERAL, _uwFrame);
    uwCorrectedFrame = (unsigned short)(_uwFrame - p_stCurrentA3dGENERAL->uwStartFrame);

    p_stCurrentChannel = &p_stChannels[p_stCurrentA3dGENERAL->uwNumOfFirstChannel];
    p_stCurrentOnlyFrame = &p_stOnlyFrames[p_stCurrentA3dGENERAL->uwNumOfFirstOnlyFrame + uwCorrectedFrame];
    uwT_NTTO = p_stCurrentOnlyFrame->uwNumOfSavedFrame;

    if (p_stCurrentOnlyFrame->uwNumOfAngularSpeedQuat == SEB_Invalid)
    {
        if (_p_stFrame->p_stAngularSpeedMatrix != NULL)
            TMP_fn_vFree(&_p_stFrame->p_stAngularSpeedMatrix);
        _p_stFrame->p_stAngularSpeedMatrix = NULL;
    }
    else
    {
        float a4_xQuat[4];
        if (_p_stFrame->p_stAngularSpeedMatrix == NULL)
            _p_stFrame->p_stAngularSpeedMatrix = TMP_M_p_Malloc(sizeof(MTH3D_tdstMatrix));
        fn_v_ExpandQuat(a4_xQuat,
            p_a4_xQuaternions[p_stCurrentOnlyFrame->uwNumOfAngularSpeedQuat]);
        fn_v_QuatToMatrix((float (*)[3])_p_stFrame->p_stAngularSpeedMatrix, a4_xQuat);
    }

    if (p_stCurrentOnlyFrame->uwNumOfSpeedVector == SEB_Invalid)
        _p_stFrame->p_stLinearSpeedVector = NULL;
    else
        _p_stFrame->p_stLinearSpeedVector = (MTH3D_tdstVector *) &p_a3_xVectors[p_stCurrentOnlyFrame->uwNumOfSpeedVector];

    if (p_stCurrentOnlyFrame->uwHierarchyNbCouples)
        _p_stFrame->stHierarchy.d_stCouples = (tdstCouple *)&p_stHierarchies[p_stCurrentOnlyFrame->uwNumOfFirstHierarchyCouple];
    else
        _p_stFrame->stHierarchy.d_stCouples = NULL;
    _p_stFrame->stHierarchy.ulNbOfCouples = p_stCurrentOnlyFrame->uwHierarchyNbCouples;

    p_stCurrentElement3d = _p_stFrame->p_stArrayOfElts3d;
    for (uwCnt1 = 0; uwCnt1 < p_stCurrentA3dGENERAL->uwNumberOfChannels; uwCnt1++)
    {
        tdstFrame *p_stCurrentFrame = &p_stFrames[p_stCurrentChannel->uwNumOfFirstFrame + uwT_NTTO];

        if (p_stCurrentFrame->uwNumOfNTTO != (unsigned short)0xFFFF)
        {
            /* 0x41A576 */
            p_stCurrentElement3d->wElement = p_stNTTO[p_stCurrentFrame->uwNumOfNTTO].ucNumberInTable;
            p_stCurrentElement3d->ucChannelNumber = (unsigned char)(p_stCurrentChannel->uwChannelNumber);
            p_stCurrentElement3d->bf1ActiveStatus = TRUE;
            p_stCurrentElement3d->eTypeOfElement = (tdeTypeOfElement)(p_stNTTO[p_stCurrentFrame->uwNumOfNTTO].uwTypeOfObject & 0x00FF);
            p_stCurrentElement3d->ucTransparency = p_stNTTO[p_stCurrentFrame->uwNumOfNTTO].ucTransparency;
        }
        else
        {

            p_stCurrentElement3d->wElement = 0x7FFF;
            p_stCurrentElement3d->ucChannelNumber = (unsigned char)p_stCurrentChannel->uwChannelNumber;
            p_stCurrentElement3d->bf1ActiveStatus = TRUE;
            p_stCurrentElement3d->eTypeOfElement = TE_EmptyObject;
            p_stCurrentElement3d->ucTransparency = 0;
        }

        p_stCurrentChannel++;
        p_stCurrentElement3d++;
    }
}
#define A3X_xInterpParamOne   (-1.0f)

void fn_vUpdateFrameMatrix(void * _p_stSuperObject,tdstFrame3d * _p_stFrame,tdstAnim3d * _p_stAnim3d,
						   unsigned short _uwFrame,unsigned char ucForceUpdate,tdstAChannel * d_stChannelArray)
{
    tdstA3dGENERAL *p_stCurrentA3dGENERAL;
    tdstChannel *p_stCurrentChannel;
    unsigned short  uwT_NTTO;
    unsigned short  uwCnt1;
    unsigned short  uwCorrectedFrame;

    fn_vUpdateFrame(_p_stSuperObject, _p_stFrame, _p_stAnim3d, _uwFrame);

    if (_p_stFrame->ucMatrixUpdated && !ucForceUpdate)
        return;
    _p_stFrame->ucMatrixUpdated = TRUE;

    p_stCurrentA3dGENERAL = fn_p_GetA3dGENERAL(_p_stAnim3d->uwNumOfA3dGENERAL, _uwFrame);

    uwCorrectedFrame = (unsigned short) (_uwFrame - p_stCurrentA3dGENERAL->uwStartFrame);

    /* 0x41A66D */
    p_stCurrentChannel = &p_stChannels [p_stCurrentA3dGENERAL->uwNumOfFirstChannel];
    uwT_NTTO = p_stOnlyFrames[p_stCurrentA3dGENERAL->uwNumOfFirstOnlyFrame + uwCorrectedFrame].uwNumOfSavedFrame;

    for (uwCnt1 = 0; uwCnt1 < p_stCurrentA3dGENERAL->uwNumberOfChannels; uwCnt1++)
    {
        if ((p_stCurrentChannel->uwChannelNumber != SEB_Invalid) &&
            (!d_stChannelArray[p_stCurrentChannel->uwChannelNumber].bControlledChannel))
        {
            tdstFrame    *p_stCurrentFrame;
            tdstFrameKF  *p_stCurrentFrameKF;
            tdstKeyFrame *p_stCurrentKeyFrame, *p_stOldKeyFrame;
            float         xDT;

            p_stCurrentFrame = &p_stFrames[p_stCurrentChannel->uwNumOfFirstFrame + uwT_NTTO];
            p_stCurrentFrameKF = &p_stFramesKF[p_stCurrentChannel->ulNumOfFirstFrameKF + uwCorrectedFrame];
            p_stOldKeyFrame = &p_stKeyFrames[p_stCurrentFrameKF->ulNumOfKeyFrame];

            if ((p_stOldKeyFrame->uwMask & SEB_xMaskLastKey) != 0x0000)
            {
                if ((p_stOldKeyFrame->uwMask & SEB_xTypeWrapLastKey) != 0x0000)
                {
                    p_stCurrentKeyFrame = &p_stKeyFrames[p_stFramesKF[p_stCurrentChannel->ulNumOfFirstFrameKF].ulNumOfKeyFrame];
                    xDT = MTH_M_xDiv(MTH_M_xLongToReal(_uwFrame - p_stOldKeyFrame->uwFrameNumber),
                        MTH_M_xLongToReal(p_stCurrentA3dGENERAL->uwNumberOfFrames + p_stCurrentKeyFrame->uwFrameNumber - p_stOldKeyFrame->uwFrameNumber));
                }
                else
                {
                    p_stCurrentKeyFrame = p_stOldKeyFrame;
                    xDT = MTH_C_ZERO;
                }
            }
            else
            {
                p_stCurrentKeyFrame = p_stOldKeyFrame + 1;
                if (p_stCurrentKeyFrame->uwFrameNumber == p_stOldKeyFrame->uwFrameNumber)
                    xDT = MTH_C_ZERO;
                else
                    xDT = MTH_M_xDiv(MTH_M_xLongToReal(_uwFrame - p_stOldKeyFrame->uwFrameNumber),
                        MTH_M_xLongToReal(p_stCurrentKeyFrame->uwFrameNumber - p_stOldKeyFrame->uwFrameNumber));
            }

            if (p_stOldKeyFrame->swInterpolationParameter != 0 && xDT != MTH_C_ZERO)
            {
                float fTmp = (float)(int)p_stCurrentKeyFrame->swInterpolationParameter * A3X_xInterpParamScale;
                xDT = ((fTmp * xDT - A3X_xInterpParamOne) - fTmp) * xDT;
            }

            fn_v_InterpolBetweenKeys(p_stOldKeyFrame, p_stCurrentKeyFrame, p_stCurrentChannel,
                d_stChannelArray[p_stCurrentChannel->uwChannelNumber].hSupObject->hLocalMatrix, 0, xDT);
        }

        p_stCurrentChannel++;
    }
}

MTH3D_tdstVector *__cdecl fn_p_stGetLinearSpeedVector(tdstAnim3d *_p_stAnim3d, unsigned short _uwFrame)
{
    unsigned short uwNumOfA3dGENERAL;
    tdstA3dGENERAL *p_stCurrentA3dGENERAL;
    tdstOnlyFrame *p_stCurrentOnlyFrame;

    if (_uwFrame >= _p_stAnim3d->uwNumberOfFrames)
        return NULL;

    uwNumOfA3dGENERAL = _p_stAnim3d->uwNumOfA3dGENERAL;
    p_stCurrentA3dGENERAL = fn_p_GetA3dGENERAL(uwNumOfA3dGENERAL, _uwFrame);

    _uwFrame -= p_stCurrentA3dGENERAL->uwStartFrame;

    p_stCurrentOnlyFrame = &p_stOnlyFrames[p_stCurrentA3dGENERAL->uwNumOfFirstOnlyFrame + _uwFrame];

    if (p_stCurrentOnlyFrame->uwNumOfSpeedVector == SEB_Invalid)
        return NULL;
    return (MTH3D_tdstVector *) &p_a3_xVectors[p_stCurrentOnlyFrame->uwNumOfSpeedVector];
}

MTH3D_tdstMatrix *__cdecl fn_p_stGetAngularSpeedMatrix(tdstAnim3d *_p_stAnim3d, unsigned short _uwFrame,
                                                       MTH3D_tdstMatrix *p_stMatrix)
{
    unsigned short uwNumOfA3dGENERAL;
    tdstA3dGENERAL *p_stCurrentA3dGENERAL;
    tdstOnlyFrame *p_stCurrentOnlyFrame;

    if (_uwFrame >= _p_stAnim3d->uwNumberOfFrames)
        return NULL;

    uwNumOfA3dGENERAL = _p_stAnim3d->uwNumOfA3dGENERAL;
    p_stCurrentA3dGENERAL = fn_p_GetA3dGENERAL(uwNumOfA3dGENERAL, _uwFrame);

    _uwFrame -= p_stCurrentA3dGENERAL->uwStartFrame;

    p_stCurrentOnlyFrame = &p_stOnlyFrames[p_stCurrentA3dGENERAL->uwNumOfFirstOnlyFrame + _uwFrame];

    if (p_stCurrentOnlyFrame->uwNumOfAngularSpeedQuat == SEB_Invalid)
    {
        return NULL;
    }
    else
    {
        float a4_xQuatOri[4];

        fn_v_ExpandQuat(a4_xQuatOri,p_a4_xQuaternions[p_stCurrentOnlyFrame->uwNumOfAngularSpeedQuat]);

        fn_v_QuatToMatrix((float (*)[3])(p_stMatrix), a4_xQuatOri);

        return p_stMatrix;
    }
}
