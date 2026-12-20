#ifndef A3X_INTN_H
#define A3X_INTN_H

#include "GAM/STRUCTUR/Anim_s.h"
#include "GAM/ChanList.h"
#include "GAM/GAMHandl.h"
#include "MTH/MTH3D.h"

#define C_uwAnimNotInterpolated		0xFFFF

extern	void		fn_v_CalculateGeneral(	tdstAnim3d		*_p_stAnim3d,
											unsigned long	_ulFrame );
extern	tdstEvent	*fn_v_GetEventsAddress(	tdstAnim3d		*_p_stAnim3d,
											unsigned long	_ulFrame,
											tdxHandleToObjectsTablesList _h_ObjectsTablesListElement);
extern	tdstFrame3d	*fn_p_GetFramesAddress(	tdstAnim3d		*_p_stAnim,
											unsigned short	_uwNumFrame,
											unsigned long	_ulFrame,
											void			*p_stSuperObject );

extern void fn_vUpdateFrame(void * _p_stSuperObject,
							tdstFrame3d * _p_stFrame,
							tdstAnim3d * _p_stAnim3d,
							unsigned short _uwFrame);	/* 0x0041A400 */

extern void fn_vUpdateFrameMatrix(void * _p_stSuperObject,
								  tdstFrame3d * _p_stFrame,
								  tdstAnim3d * _p_stAnim3d,
								  unsigned short _uwFrame,
								  unsigned char ucForceUpdate,
								  tdstAChannel * d_stChannelArray);	/* 0x0041A610 */

extern MTH3D_tdstVector *  fn_p_stGetLinearSpeedVector(tdstAnim3d * _p_stAnim3d,unsigned short _uwFrame);

extern MTH3D_tdstMatrix *  fn_p_stGetAngularSpeedMatrix(tdstAnim3d * _p_stAnim3d,
														unsigned short _uwFrame,
														MTH3D_tdstMatrix * p_stMatrix);

#if defined(U64) || defined(NITRO)

extern tdstCouple* fn_p_stGetOldHieCouples(tdstAnim3d *p_stOldAnim,
									unsigned short uwOldFrameNumber);
#endif

#include "GAM/PlayAnim/Interpol/a3x_glob.h"
void __cdecl fn_v_InterpolBetweenKeys(tdstKeyFrame *_p_stKey1, tdstKeyFrame *_p_stKey2,
                                      tdstChannel *_p_stChannel, void *_p_stCompletePosition,
                                      unsigned short _uwInterpolated, SEB_xReal _xT);

#endif
