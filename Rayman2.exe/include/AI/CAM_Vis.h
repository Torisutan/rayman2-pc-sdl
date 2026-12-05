#ifndef __CAM_VIS_H__
#define __CAM_VIS_H__

#define C_mode_MUSTSEE					1
#define C_mode_MUSTGO					2
#define C_mode_FAILURE					4
#define C_mode_MORE_CORRECT				8

#define C_cantest_NOTEST_NORMAL			0
#define C_cantest_TEST_NORMAL			1

struct CAM_tdstUpdateCamera_;
struct MTH3D_tdstVector_;

/* 0x00486EA0 */
extern void			CAM_fn_vForceFailureVisibility(struct CAM_tdstUpdateCamera_ *);
/* 0x00486F40 */
extern void			CAM_fn_vComputeFailureVisibility(struct CAM_tdstUpdateCamera_ *);
/* 0x00486FA0 */
extern void			CAM_fn_vTestBadDistance(struct CAM_tdstUpdateCamera_ *);
/* 0x004870C0 */
extern void			CAM_fn_vTestBadVisibility(struct CAM_tdstUpdateCamera_	*);
/* 0x004873B0 */
extern void			CAM_fn_vTestOppositeCollision(struct CAM_tdstUpdateCamera_ *);
/* 0x004875D0 */
extern char			CAM_fn_cCanResetConstraintMoveVisFailure(struct CAM_tdstUpdateCamera_ *, struct MTH3D_tdstVector_ *);

#endif
