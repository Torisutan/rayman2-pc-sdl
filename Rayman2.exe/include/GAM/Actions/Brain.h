#ifndef GAM_ACTIONS_BRAIN_H
#define GAM_ACTIONS_BRAIN_H

/* 0x00417E80 */
MS_tdxHandleToBrain __cdecl fn_h_BrainRealAlloc(void);

#define fn_bBrainWaterCollideSO(hSupObj)	fn_bBrainGetWarnMechanicsFlag(M_GetMSHandle(hSupObj,Brain));

static __inline ACP_tdxBool fn_bBrainGetWarnMechanicsFlag(MS_tdxHandleToBrain h_Brain)
{
	return h_Brain->bWarnMechanicsFlag;
}

#endif
