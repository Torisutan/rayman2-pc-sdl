#ifndef RAYMAN2_GAM_PLAYANIM_INTERPOL_A3X_GLOB_H
#define RAYMAN2_GAM_PLAYANIM_INTERPOL_A3X_GLOB_H

#define xOne		MTH_C_ONE

#define	xExpandValue	((SEB_xReal)3.05185094759971922971282082583e-5)

#define	lOneSubEps	32766

#define	lNbSin		8192L
#define	lNbSinDiv2	(lNbSin >> 1)
#define	lNbSinDiv4	(lNbSin >> 2)
#define	lNbSin34	(lNbSinDiv4 * 3)
#define	lMaskNbSin	(lNbSin - 1)

typedef float SEB_xReal;

typedef SEB_xReal		tdxMatrix33[3][3];
typedef SEB_xReal		tdxVector3[3];
typedef SEB_xReal		tdxQuater4[4];
typedef unsigned long	tdxULongVector3[3];
typedef signed short	tdxSShortQuater4[4];

#endif
