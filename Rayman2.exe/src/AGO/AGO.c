#include <stdlib.h>
#include <math.h>

#include "AGO/AGO.h"
#include "GAM/GAM_types.h"
#include "GAM/GAM_globals.h"
#include "AGO/AGO_globals.h"
#include "GLI/u_Draw.h"
#include "GLI/Object.h"
#ifdef RAYMAN2_WIDESCREEN
#include "GLI/GLI_ratio.h"
/* Safe area box keys of the HUD tables' elements */
#define AGO_M_lSafeAreaKeyGauge(i)  (i)
#define AGO_M_lSafeAreaKeyIcone(i)  (MAX_GAUGES + (i))
#define AGO_M_lSafeAreaKeyText(i)   (MAX_GAUGES + MAX_ICONES + (i))
static void fn_vComputeSafeAreaAnchors(void);
#endif /* RAYMAN2_WIDESCREEN */

AGO_Gauge AGO_g_TheGauges[MAX_GAUGES];   /* 0x004E0F20 */
AGO_Icone AGO_g_TheIcones[MAX_ICONES];   /* 0x004E54A0 */

#include "AGO/AGO_pub.h"
typedef struct AGO_JFFTXT_
{
    unsigned char *pString;
    MTH3D_tdstVector vPos;
    unsigned char ucTransparency;
    unsigned char bFrozenDisplay;
    unsigned char bWaveEffect;
    unsigned char bOther;
    long          xEffectParameter;
    unsigned char ucForcedColor;
    char          _pad19[0x03];
} AGO_JFFTXT;
AGO_JFFTXT AGO_g_JFFTXT[MAX_JFFTXT];     /* 0x004E1080 */
/* 0x004A07D4 */
float AGO_g_xZValueForSprite = 1.0f;

#define M_vSetZValueForSprites(Z) (AGO_g_xZValueForSprite = (Z))

extern float gs_fCoefOfMultiplicationForAnimatedTexture;

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
/* the retail code keeps the products and the sum on the x87 stack (53 bits): the value is
 * rounded where it is stored (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
#define FLOAT_RANGED_RANDOM(x, y) \
	( (double)MTH_M_xLongToReal(rand()) * MTH_M_xSub((y), (x)) * (MTH_C_ONE / MTH_M_xLongToReal(RAND_MAX)) + (x) )
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
#define FLOAT_RANGED_RANDOM(x, y) \
	MTH_M_xAdd(MTH_M_xMul(MTH_M_xMul(MTH_M_xLongToReal(rand()), MTH_M_xSub((y), (x))), MTH_C_ONE / MTH_M_xLongToReal(RAND_MAX)), (x))
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

#define SINUS(f)                  ((MTH_tdxReal)sin(f))
#define COSINUS(f)                ((MTH_tdxReal)cos(f))

#define AGO_GOTO_STEP		MTH_M_xLongToReal(9)

int AGO_g_MustReinitStaticVars = 1;   /* 0x004A4074 */

/* 0x00461120 */
void AddGauge(MTH_tdxReal *V1, MTH_tdxReal *V2, MTH_tdxReal Num, void *EmptyMat, void *FullMat);
void AddIcone(MTH_tdxReal *V1, MTH_tdxReal *V2, MTH_tdxReal Num, void *Mat);
void CreateType72AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter);
void CreateType83AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter);
void CreateType104AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                      void *hVisualMaterial, MTH_tdxReal parameter);
void CreateType158AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                      void *hVisualMaterial, MTH_tdxReal parameter);
void AGO_vAddLogoPart(MTH_tdxReal parameter, void *hVisualMaterial);
void AGO_vActivateLogoDisplay(MTH3D_tdstVector *pPosition, MTH3D_tdstVector *pDirection, MTH_tdxReal parameter);

#include "GLD/GLD_Pub.h"
void *AGO_g_LogoMaterials[6 * 3];   /* 0x004E1020 */

extern unsigned char g_GLI_ForcedAAAColor[3];
extern unsigned char g_GLI_bForceAAAColor;
extern void *__cdecl GLI_pGetVisualMaterialForLetter(int c);

void __cdecl JFFTXT_vGetStringExtents(AGO_JFFTXT *p, MTH3D_tdstVector *x1, MTH3D_tdstVector *x2);
void __cdecl JFFTXT_vDrawString(GLD_tdstViewportAttributes *p_stVpt, AGO_JFFTXT *p);

void __cdecl InitGauges(void);
void __cdecl InitIcones(void);

void __cdecl AGO_vInit(void)
{
    AGO_g_ulNumberOfAgos       = 0;   /* 0x4B9AD0 */
    AGO_g_bUsingMapMondeAGOs   = 0;   /* 0x4B9AE0 */
    g_ffLastFrameTime      = 0;   /* 0x4B9B00 */
    AGO_g_NumberOfZeldaAgos    = 0;   /* 0x4B9B08 */
    AGO_g_MustReinitStaticVars = 1;   /* 0x4A4074 */
    AGO_g_PloufMaterial        = NULL;   /* 0x4B9AD8 */
    AGO_g_Timer7               = 0;   /* 0x4B9B0C */
    AGO_g_SplashFlag           = 0;   /* 0x4B9AF8 */
    AGO_g_xLogoTransparency    = 0;   /* 0x4B9B10 */

    InitGauges();
    InitIcones();
    JFFTXT_vInit();
    AGO_vTrianglesInit();
}

/* 0x0045FFF0 */
MTH_tdxReal AGO_fGetTimeInSeconds(void)
{

    return MTH_M_xMul(MTH_M_xLongToReal(g_stEngineStructure.stEngineTimer.ulCurrentTimerCount), MTH_M_xConstFloatToReal(0.001f));
}

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
/* the retail AGO_fGetTimeInSeconds returns the product on the x87 stack (53 bits): its double twin */
static double AGO_dGetTimeInSeconds(void)
{
    return (double)g_stEngineStructure.stEngineTimer.ulCurrentTimerCount * MTH_M_xConstFloatToReal(0.001f);
}
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

AGO_Part AGO_g_AGO[AGO_MAX_NUMBER_OF_AGOS + 1];   /* 0x004E5800 */

/* 0x00460020 */
long AGO_ulGetElderOne(void)
{

    unsigned long i;
    unsigned long ulOldestIndex;
    MTH_tdxReal fOldestTime;
    AGO_Part *p;

    ulOldestIndex = 0;
    fOldestTime = AGO_g_AGO[0].fCreationTime;

    i = 0;
    p = AGO_g_AGO;
    while ((p->ulType != AGO_STILL | AGO_REMANANCE3) && (i < AGO_MAX_NUMBER_OF_AGOS))
    {
        i++;
        p++;
    }

    if (i >= AGO_MAX_NUMBER_OF_AGOS - 1)
        return -1;

    ulOldestIndex = i;
    fOldestTime = p->fCreationTime;
    i++;

    /* 0x460020 */
    for (; i < AGO_MAX_NUMBER_OF_AGOS ; i++, p++)
    {
        if (p->ulType & AGO_MUSTDIE)
            return i;
        if ((p->fCreationTime < fOldestTime) &&
            (p->ulType != AGO_STILL | AGO_REMANANCE3))
        {
            ulOldestIndex = i;
            fOldestTime = p->fCreationTime;
        }
    }
    return ulOldestIndex;
}

AGO_Part *AGO_vCreatePart(unsigned long parm_ulType, MTH3D_tdstVector *pPosition,
                          MTH3D_tdstVector *pDirection, MTH_tdxReal TimeLimit,
                          MTH_tdxReal fScaleX, MTH_tdxReal fScaleY,
                          void *pVisualMaterial)
{
    AGO_Part     *p;

    if ((parm_ulType & AGO_ZELDA) && (AGO_g_ulNumberOfAgos != AGO_MAX_NUMBER_OF_AGOS))
    {
        if (AGO_g_NumberOfZeldaAgos == MAX_NUMBER_OF_ZELDA_AGOS)
            return NULL;
        AGO_g_NumberOfZeldaAgos++;
    }

    if (AGO_g_ulNumberOfAgos == AGO_MAX_NUMBER_OF_AGOS)
    {
        long i = AGO_ulGetElderOne();
        if (i == -1)
            return NULL;
        p = &AGO_g_AGO[i];
    }
    else
    {

        p = &AGO_g_AGO[AGO_g_ulNumberOfAgos++];
    }

    p->ulType          = parm_ulType;
    MTH3D_M_vCopyVector(&p->vPosition, pPosition);
    MTH3D_M_vCopyVector(&p->vInitialPosition, pPosition);
    if (pDirection != NULL)
        MTH3D_M_vCopyVector(&p->vDirection, pDirection);
    g_ffFrameTime  = AGO_fGetTimeInSeconds();
    p->fCreationTime   = g_ffFrameTime;
    p->fScale[0]       = fScaleX;
    p->fScale[1]       = fScaleY;
    p->fTimeLimit      = TimeLimit;
    p->VisualMaterial  = pVisualMaterial;
    p->AnimTime        = (long)gs_fCoefOfMultiplicationForAnimatedTexture;
    p->fAnimTimeScale  = g_AGO_AnimTimeScale;
    p->Transparency    = MTH_M_xLongToReal(255);
    if ((parm_ulType == AGO_RAYMAN_PLOUF) && (pDirection != NULL))
        p->Transparency = pDirection->xX;
    if ((parm_ulType & AGO_SHADEMASK) == AGO_APPEAR)
        p->Transparency = MTH_M_xLongToReal(5);

	if ((parm_ulType & AGO_TYPEMASK) == AGO_ROTATING_SLOW)
	{

		p->vInitialPosition.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-3.5f), MTH_M_xConstFloatToReal(3.5f));
		p->vInitialPosition.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-3.5f), MTH_M_xConstFloatToReal(3.5f));
		p->vInitialPosition.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-3.5f), MTH_M_xConstFloatToReal(3.5f));
	}

	if (((parm_ulType & AGO_TYPEMASK) == AGO_MOVINGSINXY) || ((parm_ulType & AGO_TYPEMASK) == AGO_MOVINGSINXYUP))
	{
		if (parm_ulType & AGO_ZELDA)
		{

			p->vInitialPosition.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-1.5f), MTH_M_xConstFloatToReal(1.5f));

			p->vInitialPosition.xZ = FLOAT_RANGED_RANDOM(MTH_C_ONE, MTH_C_4);
		}
		else
		{

			p->vInitialPosition.xX = FLOAT_RANGED_RANDOM(-MTH_C_Inv2, MTH_C_Inv2);

			p->vInitialPosition.xZ = FLOAT_RANGED_RANDOM(MTH_C_ONE, MTH_C_2);
		}
	}

	if ((parm_ulType & AGO_TYPEMASK) == AGO_SPIRALE)
	{

		p->vInitialPosition.xX = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(0.005f));
		p->vInitialPosition.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.05f), MTH_M_xConstFloatToReal(0.05f));

		p->vInitialPosition.xZ = FLOAT_RANGED_RANDOM(MTH_C_5, MTH_M_xLongToReal(6));
		p->Transparency = MTH_M_xLongToReal(200);
	}

	if ((parm_ulType & AGO_TYPEMASK) == AGO_GOTO)
	{

		p->fTimeLimit = MTH_C_ZERO;
		p->vInitialPosition.xX = MTH_M_xMul(MTH_M_xSub(p->vDirection.xX, p->vPosition.xX), MTH_C_ONE / AGO_GOTO_STEP);
		p->vInitialPosition.xY = MTH_M_xMul(MTH_M_xSub(p->vDirection.xY, p->vPosition.xY), MTH_C_ONE / AGO_GOTO_STEP);
		p->vInitialPosition.xZ = MTH_M_xMul(MTH_M_xSub(p->vDirection.xZ, p->vPosition.xZ), MTH_C_ONE / AGO_GOTO_STEP);
	}

	if ((parm_ulType & AGO_TYPEMASK) == AGO_2DSPIRALE)
	{
		MTH3D_tdstVector V1,V2;
		MTH_tdxReal Sin1,Cos1,Angle;

		MTH3D_M_vCopyVector(&p->vInitialPosition, pPosition);
		AGO_Define_OrthogonalVectors(pDirection, &V1, &V2);

		Angle = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(7.0f));
		p->fAnimTimeScale = Angle;

		*(MTH_tdxReal *)&p->AnimTime = FLOAT_RANGED_RANDOM(MTH_C_Inv2, MTH_C_ONE);

		Sin1 = MTH_M_xMul(SINUS(Angle), TimeLimit);
		Cos1 = MTH_M_xMul(COSINUS(Angle), TimeLimit);
		p->vPosition.xX = MTH_M_xAdd(pPosition->xX, MTH_M_xAdd(MTH_M_xMul(V1.xX, Sin1), MTH_M_xMul(V2.xX, Cos1)));
		p->vPosition.xY = MTH_M_xAdd(pPosition->xY, MTH_M_xAdd(MTH_M_xMul(V1.xY, Sin1), MTH_M_xMul(V2.xY, Cos1)));
		p->vPosition.xZ = MTH_M_xAdd(pPosition->xZ, MTH_M_xAdd(MTH_M_xMul(V1.xZ, Sin1), MTH_M_xMul(V2.xZ, Cos1)));
	}

	return p;
}

/* 0x00460490 */
void AGO_PC_vRemoveMustDieParts(void)
{
    AGO_Part *pDst;
    AGO_Part *pSrc;
    int       iRemoved;
    unsigned int i;

    i = (unsigned int)AGO_g_ulNumberOfAgos;
    iRemoved = 0;
    pDst = AGO_g_AGO;
    pSrc = pDst;

    for (; i > 0u; i--)
    {

        if ((pSrc->ulType & AGO_MUSTDIE) != 0)
        {
            if (pSrc->ulType & AGO_ZELDA)
                AGO_g_NumberOfZeldaAgos--;
            iRemoved++;
        }
        else
        {
            if (pSrc != pDst)
                *pDst = *pSrc;
            pDst++;
        }
        pSrc++;
    }
    AGO_g_ulNumberOfAgos -= iRemoved;
}

void __cdecl InitGauges(void)
{
    int i;
    for (i = 0; i < MAX_GAUGES; i++)
    {
        AGO_g_TheGauges[i].Transparency = 0;
        AGO_g_TheGauges[i].Position     = 0;
    }
}

/* 0x00460530 */
void AddGauge(MTH_tdxReal *V1, MTH_tdxReal *V2, MTH_tdxReal Num,
                      void *EmptyMat, void *FullMat)
{
    long lIdx;

    lIdx = (long)Num;
    AGO_g_TheGauges[lIdx].Coords[0] = V1[0];
    AGO_g_TheGauges[lIdx].Coords[1] = V1[1];
    AGO_g_TheGauges[lIdx].Coords[2] = V2[0];
    AGO_g_TheGauges[lIdx].Coords[3] = V2[1];
    AGO_g_TheGauges[lIdx].EmptyMaterial = EmptyMat;
    AGO_g_TheGauges[lIdx].FullMaterial = FullMat;
    AGO_g_TheGauges[lIdx].Position = V1[2];
    AGO_g_TheGauges[lIdx].Transparency = (long)V2[2];
}

/* 0x004605A0 */
void AddIcone(MTH_tdxReal *V1, MTH_tdxReal *V2, MTH_tdxReal Num, void *Mat)
{
    long lIdx;

    lIdx = (long)Num;
    AGO_g_TheIcones[lIdx].Coords[0] = V1[0];
    AGO_g_TheIcones[lIdx].Coords[1] = V1[1];
    AGO_g_TheIcones[lIdx].Coords[2] = V2[0];
    AGO_g_TheIcones[lIdx].Coords[3] = V2[1];
    AGO_g_TheIcones[lIdx].Material = Mat;
    AGO_g_TheIcones[lIdx].Transparency = (long)V2[2];
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
static void AGO_vRedisplayAllParts(GLD_tdstViewportAttributes *p_stVpt);
#endif /* RAYMAN2_HIGH_FRAMERATE */

/* 0x004607E0 */
void AGO_vProcessAllParts(GLD_tdstViewportAttributes *p_stVpt)
{
    AGO_Part     *p;
    unsigned long i;
    float         fAlphaTemp;

#if defined(RAYMAN2_HIGH_FRAMERATE)
    /* A draw without a logic step (fn_vOneTrame): the parts and triangles are drawn as the last
       step left them; nothing moves, fades, dies or counts frames */
    if ( !( GAM_g_ucEnginePass & GAM_C_ucEnginePassStep ) )
    {
        AGO_vRedisplayAllParts(p_stVpt);
        return;
    }
#endif /* RAYMAN2_HIGH_FRAMERATE */

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail code subtracts the last frame time from the unrounded time; the frame times
     * and the difference are rounded at their stores (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
    {
        double dFrameTime = AGO_dGetTimeInSeconds();

        g_ffFrameTime = (MTH_tdxReal)dFrameTime;
        if (g_ffLastFrameTime != 0.0f)
            g_fTimeDifference = (MTH_tdxReal)( dFrameTime - g_ffLastFrameTime );
        else
            g_fTimeDifference = 0.0f;
    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    g_ffFrameTime = AGO_fGetTimeInSeconds();
    if (g_ffLastFrameTime != 0.0f)
        g_fTimeDifference = g_ffFrameTime - g_ffLastFrameTime;
    else
        g_fTimeDifference = 0.0f;
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    g_ffLastFrameTime = g_ffFrameTime;

    if (GAM_g_bInGameMenu && !AGO_g_LastFrozen && !AGO_g_bUsingMapMondeAGOs)
    {
        AGO_g_LastFrozen = 1;
        AGO_g_ulNumberOfAgos = 0;
        AGO_g_NumberOfZeldaAgos = 0;
    }
    else if (!GAM_g_bInGameMenu && AGO_g_LastFrozen && !AGO_g_bUsingMapMondeAGOs)
    {
        AGO_g_LastFrozen = 0;
        AGO_g_ulNumberOfAgos = 0;
        AGO_g_NumberOfZeldaAgos = 0;
    }

    if (AGO_g_bForceWhiteFog)
    {
        AGO_g_bForceWhiteFog++;
        if (AGO_g_bForceWhiteFog == 3)
            AGO_g_bForceWhiteFog = 0;
    }

    if (AGO_g_ulNumberOfAgos == 0)
    {
        AGO_vDisplayTriangles(p_stVpt);
        return;
    }

    AGO_g_OddFrame = (AGO_g_OddFrame == 0) ? 1 : 0;

    fAlphaTemp = GLI_vGetGlobalAlpha();

    for (i = 0; i < AGO_g_ulNumberOfAgos; i++)
    {
        p = &AGO_g_AGO[i];
        {
            int bDie = 0;
            if ((p->ulType & AGO_TIMELIMITED) &&
                MTH_M_bGreater(MTH_M_xSub(g_ffFrameTime, p->fCreationTime), p->fTimeLimit))
                bDie = 1;
            if ((p->ulType & AGO_ZLIMITED) &&
                MTH_M_bGreater(p->vPosition.xZ, p->fTimeLimit))
                bDie = 1;
            if (MTH_M_bLessEqualZero(p->Transparency))
                bDie = 1;
            if (bDie || (p->ulType & AGO_MUSTDIE))
            {
                if ((p->ulType & AGO_ENDASPLOUF) && (p->ulType & AGO_ZELDA) &&
                    (MTH_C_ZERO < FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(6), MTH_C_ONE)))
                    AGO_vAddParticle(0x44, &p->vPosition, &p->vDirection,
                                     p->VisualMaterial, 1.0f);
                p->ulType |= AGO_MUSTDIE;
            }
        }
    }
    AGO_PC_vRemoveMustDieParts();

    for (i = 0; i < AGO_g_ulNumberOfAgos; i++)
        AGO_vProcessPart(i, p_stVpt);

    AGO_vDisplayTriangles(p_stVpt);
    GLI_vSetGlobalAlpha(fAlphaTemp);
    AGO_g_MustReinitStaticVars = 0;
}

#define AGO_TYPEMASK		0x000000FF
#define AGO_STILL			0x00000000
#define AGO_FALLING			0x00000001
#define AGO_SINUSING		0x00000002
#define AGO_MOVING			0x00000003
#define AGO_GEISER			0x00000004
#define AGO_FALLING_SLOW	0x00000005
#define AGO_ROTATING_SLOW	0x00000006
#define AGO_MOVINGSINXY		0x00000007
#define AGO_SPIRALE			0x00000008
#define AGO_MOVING_AND_SLOWING 0x00000009
#define AGO_GOINGTO			0x0000000A
#define AGO_MOVINGSINXYUP	0x0000000B
#define AGO_2DSPIRALE		0x0000000C
#define AGO_FASEGOINGTO		0x0000000E
#define AGO_FIREWORKS		0x0000000F
#define AGO_FALLING_MEGAFAST 0x00000010
#define AGO_FRAME			0x00000011
#define AGO_GOTO			0x00000012

#define AGO_SCALEMASK			0x00000F00
#define AGO_SCALING_SLOW		0x00000100
#define AGO_SCALING_MID			0x00000200
#define AGO_SCALING_FAST		0x00000300
#define AGO_SCALING_FASTEST		0x00000400
#define AGO_UNSCALING_FAST		0x00000500
#define AGO_UNSCALING_SLOW		0x00000600
#define AGO_UNSCALING_FASTEST	0x00000700
#define AGO_SCALING_MEGASLOW	0x00000800
#define AGO_SCALING_MEGAFASTY	0x00000900
#define AGO_SCALING_XTOY		0x00000A00
#define AGO_SCALING_YTOX		0x00000B00
#define AGO_SCALING_YTOX2		0x00000D00
#define AGO_BIG_RANDOM_SCALE	0x00000E00
#define AGO_SMALL_RANDOM_SCALE	0x00000F00

#define AGO_SHADEMASK		0x0000F000
#define AGO_SHADE_SLOW		0x00001000
#define AGO_SHADE_MID 		0x00002000
#define AGO_SHADE_FAST		0x00003000
#define AGO_SHADE_FASTEST   0x00004000
#define AGO_SHADE_MEGAFAST  0x00005000
#define AGO_SHADE_TWOFRAMES	0x00006000
#define AGO_APPEAR			0x00007000
#define AGO_WAIT			0x00008000
#define AGO_RANDOM_SHADE	0x00009000
#define AGO_UNSHADE			0x0000A000

#define AGO_TIMELIMITED		0x00010000
#define AGO_ENDASPLOUF		0x00020000
#define AGO_ZLIMITED		0x00040000
#define AGO_ZELDA			0x00080000
#define AGO_MUSTDIE			0x01000000
#define AGO_FOLLOWZ			0x02000000
#define AGO_LOOPANIM		0x04000000
#define AGO_BASEDSCALE		0x08000000

#define AGO_GEOMETRY_TYPE_MASK	0xF0000000
#define AGO_XYPLAN				0x10000000
#define AGO_ORTHOPLAN			0x20000000
#define AGO_ORIENTEDXYPLAN		0x30000000
#define AGO_REMANANCE			0x40000000
#define AGO_REMANANCE2			0x50000000
#define AGO_REMANANCE3			0x60000000

#define AGO_G				MTH_M_xConstFloatToReal(9.81f)
#define AGO_G_SLOW			MTH_M_xConstFloatToReal(3.50f)

#define AGO_RAYMAN_SMALL_PLOUF (AGO_STILL | AGO_XYPLAN | AGO_SCALING_SLOW |  AGO_SHADE_FAST)

#define AGO_RAYMAN_PLOUF_SKI (AGO_STILL | AGO_ORIENTEDXYPLAN | AGO_SCALING_SLOW |  AGO_SHADE_MEGAFAST)
#define AGO_NAISSANCE_OBUS (AGO_MOVING | AGO_SCALING_SLOW | AGO_SHADE_SLOW)
#define AGO_APPARITION_FUMEE (AGO_MOVING | AGO_SCALING_FAST | AGO_SHADE_FAST)

#define EXPLOSION_SPEED           MTH_M_xLongToReal(3)

#define MTH_M_xMul_32(a, b)       MTH_M_xMul((a), (b))
#define MTH_M_xMul3_32(a, b, c)   MTH_M_xMul_32(MTH_M_xMul_32((a), (b)), (c))

#define AGO_vVectorMulAdd(pfdest, pfsrc, mul) AGO_vVectorMulAddInternal((MTH_tdxReal *)(pfdest), (MTH_tdxReal *)(pfsrc), (MTH_tdxReal)(mul))
void AGO_vProcessPart(unsigned long ulPartNumber, GLD_tdstViewportAttributes *p_stVpt)
{
    AGO_Part *p;
    unsigned long ulTemp;
    MTH_tdxReal TempValue;

    p = &AGO_g_AGO[ulPartNumber];

    ulTemp = (p->ulType & AGO_TYPEMASK);

    switch(ulTemp)
    {

        case AGO_STILL:
            break;

        /* 0x461152 */
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
        /* the retail code keeps each fall step on the x87 stack (53 bits): the vertical speed is
         * rounded at each store (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
        case AGO_FALLING_MEGAFAST:
                p->vDirection.xZ = (MTH_tdxReal)( p->vDirection.xZ - (double)MTH_M_xConstFloatToReal(39.24f) * g_fTimeDifference );
        case AGO_GEISER:

        case AGO_FALLING:
                p->vDirection.xZ = (MTH_tdxReal)( p->vDirection.xZ - (double)AGO_G_SLOW * g_fTimeDifference );

        case AGO_FALLING_SLOW:
                p->vDirection.xZ = (MTH_tdxReal)( p->vDirection.xZ - (double)AGO_G_SLOW * g_fTimeDifference );
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
        case AGO_FALLING_MEGAFAST:
                p->vDirection.xZ += -(MTH_M_xMul(MTH_M_xConstFloatToReal(39.24f), g_fTimeDifference));
        case AGO_GEISER:

        case AGO_FALLING:
                p->vDirection.xZ += -(MTH_M_xMul(AGO_G_SLOW, g_fTimeDifference));

        case AGO_FALLING_SLOW:
                p->vDirection.xZ += -(MTH_M_xMul(AGO_G_SLOW, g_fTimeDifference));
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

        case AGO_MOVING:
            {
                AGO_vVectorMulAdd(&p->vPosition.xX, &p->vDirection.xX, g_fTimeDifference);
            }
            break;

        case AGO_FASEGOINGTO:
            {
                MTH_tdxReal Val1, Val2;
                int Finished = 0;
                int i;
                MTH_tdxReal *pPos = &p->vPosition.xX;
                MTH_tdxReal *pDir = &p->vDirection.xX;
                MTH_tdxReal *pInitPos = &p->vInitialPosition.xX;

                for (i = 0 ; i < 3 ; i++)
                {
                    Val1 = pDir[i] - pPos[i];
                    if (MTH_M_xAbs(Val1) <= MTH_M_xConstFloatToReal(0.1f))
                        Finished++;
                    else
                    {
                        pInitPos[i] = pPos[i];
                        Val2 = MTH_M_xMul(MTH_M_xMul(MTH_M_xConstFloatToReal(6.5f), Val1), g_fTimeDifference);
                        if (MTH_M_xAbs(Val2) >= MTH_M_xAbs(Val1))
                        {
                            Finished++;
                            pPos[i] = pDir[i];
                        }
                        else
                            pPos[i] += Val2;
                    }
                }
                if (Finished)
                    p->ulType |= AGO_MUSTDIE;
            }
        break;

        case AGO_GOINGTO:
            {
                MTH_tdxReal Val1, Val2;
                int Finished = 0;
                int i;
                MTH_tdxReal *pPos = &p->vPosition.xX;
                MTH_tdxReal *pDir = &p->vDirection.xX;
                MTH_tdxReal *pInitPos = &p->vInitialPosition.xX;

                for (i = 0 ; i < 3 ; i++)
                {
                    Val1 = pDir[i] - pPos[i];
                    if (MTH_M_xAbs(Val1) <= MTH_M_xConstFloatToReal(0.1f))
                        Finished++;
                    else
                    {
                        pInitPos[i] = pPos[i];
                        Val2 = MTH_M_xMul3(MTH_M_xConstFloatToReal(1.5f), Val1, g_fTimeDifference);
                        if (MTH_M_xAbs(Val2) >= MTH_M_xAbs(Val1))
                        {
                            Finished++;
                            pPos[i] = pDir[i];
                        }
                        else
                            pPos[i] += Val2;
                    }
                }
                if (Finished)
                    p->ulType |= AGO_MUSTDIE;
            }
        break;

        case AGO_GOTO:
            {
                MTH3D_M_vAddVector(&p->vPosition, &p->vPosition, &p->vInitialPosition);
                p->fTimeLimit += MTH_C_ONE;
                if (p->fTimeLimit >= MTH_M_xSub(AGO_GOTO_STEP, MTH_C_ONE))
                    p->ulType |= AGO_MUSTDIE;
            }
        break;

        case AGO_MOVING_AND_SLOWING:
            {
                TempValue = MTH_M_xMul(MTH_M_xConstFloatToReal(-1.6f), g_fTimeDifference);
                p->vDirection.xX += TempValue;
                p->vDirection.xY += TempValue;
                p->vDirection.xZ += TempValue;

                AGO_vVectorMulAdd(&p->vPosition.xX, &p->vDirection.xX, g_fTimeDifference);
            }
            break;

        case AGO_MOVINGSINXYUP:
        case AGO_MOVINGSINXY:
            {
                AGO_vVectorMulAdd(&p->vPosition.xX, &p->vDirection.xX, g_fTimeDifference);
            }
            break;

        case AGO_SPIRALE:
            {
                if (p->vInitialPosition.xX < MTH_M_xConstFloatToReal(0.25f))
                {
                    p->vInitialPosition.xX = MTH_M_xMul(p->vInitialPosition.xX, MTH_M_xConstFloatToReal(1.51f));
                    p->vInitialPosition.xY = MTH_M_xMul(p->vInitialPosition.xY, MTH_M_xConstFloatToReal(1.1f));
                }
                else
                if (p->vInitialPosition.xX < MTH_M_xConstFloatToReal(0.5f))
                {
                    p->vInitialPosition.xX = MTH_M_xMul(p->vInitialPosition.xX, MTH_M_xConstFloatToReal(1.1f));

                    p->vInitialPosition.xY = MTH_M_xMul(p->vInitialPosition.xY, MTH_M_xConstFloatToReal(1.01f));
                }
                else
                {
                    p->vInitialPosition.xX = MTH_M_xMul(p->vInitialPosition.xX, MTH_M_xConstFloatToReal(0.9f));
                    p->vInitialPosition.xY = MTH_M_xMul(p->vInitialPosition.xY, MTH_M_xConstFloatToReal(0.98f));
                }
            }

            break;

        case AGO_2DSPIRALE:
        {
            MTH3D_tdstVector V1, V2;
            MTH_tdxReal Sin1, Cos1, Angle;

            p->fAnimTimeScale -= MTH_M_xMul(MTH_M_xMul((*((MTH_tdxReal *)(&p->AnimTime))), g_fTimeDifference), MTH_M_xConstFloatToReal(-6.5f));

            (*((MTH_tdxReal *)(&p->AnimTime))) = MTH_M_xSub((*((MTH_tdxReal *)(&p->AnimTime))), MTH_M_xMul(g_fTimeDifference, MTH_M_xConstFloatToReal(-0.20f)));
            p->fTimeLimit -= g_fTimeDifference;
            if (p->fTimeLimit <= MTH_M_xConstFloatToReal(0.01f))
            {
                p->ulType |= AGO_MUSTDIE;
            }

            Angle = p->fAnimTimeScale;
            Sin1 = MTH_M_xMul(SINUS(Angle), p->fTimeLimit);
            Cos1 = MTH_M_xMul(COSINUS(Angle), p->fTimeLimit);

            AGO_Define_OrthogonalVectors(&p->vDirection, &V1, &V2);
            p->vPosition.xX = p->vInitialPosition.xX + MTH_M_xMul(V1.xX, Sin1) + MTH_M_xMul(V2.xX, Cos1);
            p->vPosition.xY = p->vInitialPosition.xY + MTH_M_xMul(V1.xY, Sin1) + MTH_M_xMul(V2.xY, Cos1);
            p->vPosition.xZ = p->vInitialPosition.xZ + MTH_M_xMul(V1.xZ, Sin1) + MTH_M_xMul(V2.xZ, Cos1);
        }
        break;

        case AGO_ROTATING_SLOW:
        {
            MTH_tdxReal cosx, sinx, cosy,siny,cosz, sinz;
            MTH_tdxReal X,Y,Z;
            MTH_tdxReal pos0,pos1,pos2;

            X = MTH_M_xConstFloatToReal(0.707f);
            Y = MTH_M_xConstFloatToReal(0.50f);
            Z = MTH_M_xConstFloatToReal(0.50f);

            pos0 = MTH_M_xMul(p->vInitialPosition.xX, g_ffFrameTime);
            pos1 = MTH_M_xMul(p->vInitialPosition.xY, g_ffFrameTime);
            pos2 = MTH_M_xMul(p->vInitialPosition.xZ, g_ffFrameTime);

            cosx = COSINUS(pos0); sinx = SINUS(pos0);
            cosy = COSINUS(pos1); siny = SINUS(pos1);
            cosz = COSINUS(pos2); sinz = SINUS(pos2);

            p->vPosition.xX = p->vDirection.xX +
                MTH_M_xMul(p->fTimeLimit,
                (
                MTH_M_xMul(MTH_M_xMul_32(cosy, cosz), X) +
                MTH_M_xMul(MTH_M_xMul3_32(-siny, cosx, cosz) - MTH_M_xMul_32(cosx, sinz), Y) +
                MTH_M_xMul(MTH_M_xMul3_32(-siny, cosx, cosz) + MTH_M_xMul_32(sinx, sinz), Z)
                ));
            p->vPosition.xY = p->vDirection.xY +
                MTH_M_xMul(p->fTimeLimit,
                (
                MTH_M_xMul(MTH_M_xMul_32(cosy, sinz), X) +
                MTH_M_xMul(MTH_M_xMul3_32(-sinz, siny, sinx) + MTH_M_xMul_32(cosx, cosz), Y) +
                MTH_M_xMul(MTH_M_xMul3_32(-sinz, siny, cosx) - MTH_M_xMul_32(sinx, cosz), Z)
                ));
            p->vPosition.xZ = p->vDirection.xZ +
                MTH_M_xMul(p->fTimeLimit,
                (
                MTH_M_xMul(siny, X) +
                MTH_M_xMul(MTH_M_xMul_32(sinx, siny), Y) +
                MTH_M_xMul(MTH_M_xMul_32(cosx, cosy), Z)
                ));

            p->fTimeLimit -= MTH_M_xMul(MTH_M_xConstFloatToReal(4.5f), g_fTimeDifference);
            if (p->fTimeLimit <= MTH_M_xConstFloatToReal(0.01f))
                p->ulType |= AGO_MUSTDIE;
        }
        break;

        default: break;

    }

    if ((p->ulType & AGO_ENDASPLOUF) && (AGO_g_PloufMaterial!=NULL) && (!(p->ulType & AGO_ZELDA)))
    {
        if (p->vPosition.xZ <= p->fTimeLimit)
        {

            p->vPosition.xZ = p->fTimeLimit;
            p->ulType = AGO_RAYMAN_SMALL_PLOUF;
            p->fScale[0] = MTH_M_xConstFloatToReal(0.1f);
            p->fScale[1] = MTH_M_xConstFloatToReal(0.1f);
            p->fCreationTime = g_ffFrameTime;
            p->Transparency = MTH_M_xLongToReal(250);
            p->VisualMaterial = AGO_g_PloufMaterial;
        }
    }

    TempValue = MTH_C_ZERO;

    switch (p->ulType & AGO_SCALEMASK)
    {
        case AGO_SCALING_MEGAFASTY:
            p->fScale[0] -= MTH_M_xMul(MTH_M_xConstFloatToReal(-5.3f), g_fTimeDifference);
            p->fScale[1] -= MTH_M_xMul(MTH_M_xConstFloatToReal(-20.5f), g_fTimeDifference);
            break;

        case AGO_SCALING_XTOY:
            p->fScale[0] -= MTH_M_xMul(MTH_M_xConstFloatToReal(-60.0f), g_fTimeDifference);
            p->fScale[1] -= MTH_M_xMul3(EXPLOSION_SPEED, MTH_M_xConstFloatToReal(5.5f), g_fTimeDifference);
            if (p->fScale[0] >= MTH_C_5)
            {
                p->ulType &= (~AGO_SCALEMASK);
                p->ulType |= AGO_SCALING_YTOX;
            }
            break;
        case AGO_SCALING_YTOX:
            p->fScale[0] -= MTH_M_xMul3(EXPLOSION_SPEED, MTH_M_xLongToReal(20), g_fTimeDifference);

            if (p->fScale[0] <= MTH_C_ONE)
            {
                p->fScale[0] = MTH_C_2;
                p->ulType &= (~AGO_SCALEMASK);
                p->ulType |= AGO_SCALING_YTOX2;
            }
            break;
        case AGO_SCALING_YTOX2:
            p->fScale[0] -= MTH_M_xMul3(EXPLOSION_SPEED, MTH_M_xConstFloatToReal(5.5f), g_fTimeDifference);
            p->fScale[1] -= MTH_M_xMul(MTH_M_xConstFloatToReal(-61.5f), g_fTimeDifference);
            if (p->fScale[1] >= MTH_M_xLongToReal(10))
            {
                p->ulType |= AGO_MUSTDIE;
            }
            break;
        case AGO_SCALING_MEGASLOW:
            TempValue = MTH_M_xConstFloatToReal(0.05f);
            break;
        case AGO_SCALING_SLOW:
            TempValue = MTH_M_xConstFloatToReal(1.3f);
            break;
        case AGO_SCALING_MID:
            TempValue = MTH_M_xConstFloatToReal(3.7f);
            break;
        case AGO_SCALING_FAST:
            TempValue = MTH_M_xConstFloatToReal(6.5f);
            break;
        case AGO_SCALING_FASTEST:
            TempValue = MTH_M_xConstFloatToReal(9.5f);
            break;
        case AGO_UNSCALING_FAST:
            TempValue = MTH_M_xConstFloatToReal(-0.5f);
            break;
        case AGO_UNSCALING_FASTEST:
            TempValue = MTH_M_xConstFloatToReal(-3.5f);
            break;
        case AGO_UNSCALING_SLOW:
            TempValue = MTH_M_xConstFloatToReal(-0.2f);
            break;
        default:
            break;
    }

    if (TempValue != MTH_C_ZERO)
    {
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
        /* the retail code keeps the scaling step on the x87 stack (53 bits) for both sums;
         * each scale is rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
        double dStep = (double)TempValue * g_fTimeDifference;

        p->fScale[0] = (MTH_tdxReal)( dStep + p->fScale[0] );
        p->fScale[1] = (MTH_tdxReal)( dStep + p->fScale[1] );
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
        TempValue = MTH_M_xMul(TempValue, g_fTimeDifference);
        p->fScale[0] += TempValue;
        p->fScale[1] += TempValue;
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    }

    if ( (p->ulType & AGO_SCALEMASK) == AGO_BIG_RANDOM_SCALE)
    {
        p->fScale[1]=p->fScale[0] = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_C_ONE);
    }
    else if ( (p->ulType & AGO_SCALEMASK) == AGO_SMALL_RANDOM_SCALE)
    {
        p->fScale[1]=p->fScale[0] = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(0.6f));
    }

    if (p->fScale[0] <= MTH_C_ZERO)
    {
        p->fScale[0] = MTH_M_xConstFloatToReal(0.01f);
        p->ulType |= AGO_MUSTDIE;
    }
    if (p->fScale[1] <= MTH_C_ZERO)
    {
        p->fScale[1] = MTH_M_xConstFloatToReal(0.01f);
        p->ulType |= AGO_MUSTDIE;
    }

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
    /* the retail code keeps the fade step on the x87 stack (53 bits): each transparency is
     * rounded once, at its store; the appearing fade compares the unrounded value
     * (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
    switch (p->ulType & AGO_SHADEMASK)
    {
        case AGO_WAIT:
            if (g_ffFrameTime-p->fCreationTime>p->fTimeLimit)
            {
                p->ulType&=~AGO_SHADEMASK;
                p->ulType|=AGO_SHADE_FAST;

            }
            break;
        case AGO_APPEAR:
        {
            double dTransparency = p->Transparency - (double)MTH_M_xConstFloatToReal(-350.0f) * g_fTimeDifference;

            p->Transparency = (MTH_tdxReal)dTransparency;
            if (dTransparency >= MTH_M_xLongToReal(255))
            {
                p->Transparency = MTH_M_xLongToReal(255);
                p->ulType &= ~AGO_SHADEMASK;
                p->ulType |= AGO_WAIT;
                p->fCreationTime = g_ffFrameTime;
            }
        }
            break;
        case AGO_SHADE_SLOW:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(100) * g_fTimeDifference );
            break;
        case AGO_SHADE_MID:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(160) * g_fTimeDifference );
            break;
        case AGO_SHADE_FAST:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(260) * g_fTimeDifference );
            break;
        case AGO_SHADE_FASTEST:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(350) * g_fTimeDifference );
            break;
        case AGO_SHADE_MEGAFAST:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(850) * g_fTimeDifference );
            break;
        case AGO_SHADE_TWOFRAMES:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xLongToReal(2500) * g_fTimeDifference );
            break;
        case AGO_RANDOM_SHADE:
            p->Transparency = FLOAT_RANGED_RANDOM(MTH_M_xLongToReal(100), MTH_M_xLongToReal(255));
            break;
        case AGO_UNSHADE:
            p->Transparency = (MTH_tdxReal)( p->Transparency - (double)MTH_M_xConstFloatToReal(-100.0f) * g_fTimeDifference );
            break;
        default:
            break;
    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
    switch (p->ulType & AGO_SHADEMASK)
    {
        case AGO_WAIT:
            if (g_ffFrameTime-p->fCreationTime>p->fTimeLimit)
            {
                p->ulType&=~AGO_SHADEMASK;
                p->ulType|=AGO_SHADE_FAST;

            }
            break;
        case AGO_APPEAR:
            p->Transparency -= MTH_M_xMul(MTH_M_xConstFloatToReal(-350.0f), g_fTimeDifference);
            if (p->Transparency >= MTH_M_xLongToReal(255))
            {
                p->Transparency = MTH_M_xLongToReal(255);
                p->ulType &= ~AGO_SHADEMASK;
                p->ulType |= AGO_WAIT;
                p->fCreationTime = g_ffFrameTime;
            }
            break;
        case AGO_SHADE_SLOW:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(100), g_fTimeDifference);
            break;
        case AGO_SHADE_MID:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(160), g_fTimeDifference);
            break;
        case AGO_SHADE_FAST:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(260), g_fTimeDifference);
            break;
        case AGO_SHADE_FASTEST:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(350), g_fTimeDifference);
            break;
        case AGO_SHADE_MEGAFAST:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(850), g_fTimeDifference);
            break;
        case AGO_SHADE_TWOFRAMES:
            p->Transparency -= MTH_M_xMul(MTH_M_xLongToReal(2500), g_fTimeDifference);
            break;
        case AGO_RANDOM_SHADE:
            p->Transparency = FLOAT_RANGED_RANDOM(MTH_M_xLongToReal(100), MTH_M_xLongToReal(255));
            break;
        case AGO_UNSHADE:
            p->Transparency -= MTH_M_xMul(MTH_M_xConstFloatToReal(-100.0f), g_fTimeDifference);
            break;
        default:
            break;
    }
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

    if ((p->Transparency < MTH_C_ZERO) && ((p->ulType & AGO_SHADEMASK) != AGO_APPEAR))
    {
        p->ulType |= AGO_MUSTDIE;
        p->Transparency = MTH_C_ZERO;
    }

    AGO_vDisplayPart(ulPartNumber, p_stVpt);
}

/* 0x00460A10 */
void AGO_vDisplayPart(unsigned long ulPartNumber, GLD_tdstViewportAttributes *_p_stViewport)
{
    AGO_Part *p;
    unsigned long ulTemp;
    MTH_tdxReal AddX = MTH_C_ZERO;
    MTH_tdxReal AddY = MTH_C_ZERO;
    MTH_tdxReal AddZ = MTH_C_ZERO;

    p = &AGO_g_AGO[ulPartNumber];

    ulTemp = (p->ulType & AGO_TYPEMASK);

    switch(ulTemp)
    {

        case AGO_STILL:
            break;
        case AGO_MOVINGSINXYUP:
        case AGO_MOVINGSINXY:
            {
                MTH_tdxReal timet = MTH_M_xMul(p->vInitialPosition.xZ, g_ffFrameTime-p->fCreationTime);
                AddX = MTH_M_xMul(p->vInitialPosition.xX, SINUS(timet));
                AddY = MTH_M_xMul(p->vInitialPosition.xX, COSINUS(timet));
                p->vPosition.xX += AddX;
                p->vPosition.xY += AddY;
                p->vPosition.xZ += AddX + AddY;
            }
            break;

        case AGO_SPIRALE:
            {
                MTH_tdxReal timet = MTH_M_xMul(p->vInitialPosition.xZ, g_ffFrameTime-p->fCreationTime) + p->vDirection.xZ;

                AddX = MTH_M_xMul(p->vInitialPosition.xX, SINUS(timet));
                AddY = MTH_M_xMul(p->vInitialPosition.xX, COSINUS(timet));
                AddX += MTH_M_xMul(p->vInitialPosition.xY, COSINUS(timet));
                AddZ = MTH_M_xMul(p->vInitialPosition.xY, SINUS(timet));
                p->vPosition.xX += AddX;
                p->vPosition.xY += AddY;
                p->vPosition.xZ += AddZ;
            }
            break;

        default: break;
    }

    if ((p->ulType & AGO_TYPEMASK) == AGO_2DSPIRALE)
    {
        g_AGO_AnimTimeScale = MTH_C_ONE;
    }
    else
    {
        g_AGO_AnimTimeScale = p->fAnimTimeScale;
    }

    if (p->Transparency >= MTH_M_xLongToReal(255))
        GLI_vSetGlobalAlpha(MTH_M_xLongToReal(255));
    else
        GLI_vSetGlobalAlpha(p->Transparency);

    if (p->VisualMaterial != NULL)
    {
        if ((p->ulType & AGO_TYPEMASK) == AGO_FRAME)
        {
            GLI_vDisplayFrame(&p->vPosition, &p->vDirection, p->Transparency,_p_stViewport);
            p->ulType |= AGO_MUSTDIE;
        }
        else if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_ORIENTEDXYPLAN)
        {
            MTH3D_tdstVector stV1, stV2;
            MTH_tdxReal fNorm;

            stV2.xX = MTH_M_xNeg(p->vDirection.xX);
            stV2.xY = MTH_M_xNeg(p->vDirection.xY);
            stV2.xZ = MTH_C_ZERO;
            fNorm = MTH_M_xSqrt(MTH_M_xSqrAddSqr(stV2.xX, stV2.xY));
            if (fNorm >= MTH_M_xConstFloatToReal(0.01f))
            {
                fNorm = MTH_M_xInv(fNorm);
                stV1.xX = MTH_M_xMul(MTH_M_xNeg(p->vDirection.xY), fNorm);
                stV1.xY = MTH_M_xMul(p->vDirection.xX, fNorm);
                stV1.xZ = MTH_C_ZERO;
                stV2.xX = MTH_M_xMul(stV2.xX, fNorm);
                stV2.xY = MTH_M_xMul(stV2.xY, fNorm);
                if (GLI_vDrawWorldOrthoPlanarSprite(&p->vPosition,(void *)p->VisualMaterial,p->fScale[0],p->fScale[1],_p_stViewport,p->AnimTime,&stV1, &stV2,0))
                {

                        p->ulType |= AGO_MUSTDIE;
                }
            }
            else
            {
                p->ulType |= AGO_MUSTDIE;
            }
        }
        else
        if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE ||
            (p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE2 ||
            (p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE3)
        {
            MTH3D_tdstVector stV1, stV2, stV3;
            MTH_tdxReal Val1, Val2;
            MTH3D_tdstVector TempPos;

            MTH3D_M_vSubVectorORG(&stV1, &p->vPosition, &p->vInitialPosition);

            if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE3)
                stV1.xZ = MTH_C_ZERO;

            TempPos.xX = MTH_M_xAdd(p->vInitialPosition.xX, MTH_M_xMul(stV1.xX, MTH_C_Inv2));
            TempPos.xY = MTH_M_xAdd(p->vInitialPosition.xY, MTH_M_xMul(stV1.xY, MTH_C_Inv2));
            TempPos.xZ = MTH_M_xAdd(p->vInitialPosition.xZ, MTH_M_xMul(stV1.xZ, MTH_C_Inv2));

            stV2.xX = MTH_M_xNeg(stV1.xY);
            stV2.xY = stV1.xZ;
            stV2.xZ = MTH_C_ZERO;

            if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE3)
                stV2.xY = stV1.xX;

            Val1 = MTH_M_xSqrAddSqr(stV1.xX, stV1.xY);

            if (Val1 >= MTH_M_xConstFloatToReal(0.05f))
            {
                Val2 = MTH_M_xAdd(MTH_M_xMul(stV1.xZ, stV1.xZ), Val1);

                p->fScale[0] = MTH_M_xMul(MTH_M_xSqrt(Val2), MTH_C_Inv2);

                Val1 = MTH_M_xInvSqrt(Val1);
                Val2 = MTH_M_xInvSqrt(Val2);

                stV2.xX = MTH_M_xMul(stV2.xX, Val1);
                stV2.xY = MTH_M_xMul(stV2.xY, Val1);
                stV1.xX = MTH_M_xMul(stV1.xX, Val2);
                stV1.xY = MTH_M_xMul(stV1.xY, Val2);
                stV1.xZ = MTH_M_xMul(stV1.xZ, Val2);

                if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE3)
                {
                    if (!GAM_g_bInGameMenu)
                        GLI_vDrawWorldOrthoPlanarSprite(&TempPos, (void *)p->VisualMaterial, MTH_M_xConstFloatToReal(0.4f), p->fScale[0],_p_stViewport,p->AnimTime,&stV2, &stV1, 0);
                }
                else
                if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_REMANANCE2)
                {
                    GLI_vDrawWorldOrthoPlanarSprite(&TempPos,(void *)p->VisualMaterial,MTH_M_xConstFloatToReal(0.3f),p->fScale[0],_p_stViewport,p->AnimTime,&stV2, &stV1,0);

                    stV3.xX = MTH_M_xMulSubMul(stV1.xY, stV2.xZ, stV1.xZ, stV2.xY);
                    stV3.xY = MTH_M_xMulSubMul(stV1.xZ, stV2.xX, stV1.xX, stV2.xZ);
                    stV3.xZ = MTH_M_xMulSubMul(stV1.xX, stV2.xY, stV1.xY, stV2.xX);

                    GLI_vDrawWorldOrthoPlanarSprite(&TempPos,(void *)p->VisualMaterial,MTH_M_xConstFloatToReal(0.3f),p->fScale[0],_p_stViewport,p->AnimTime,&stV3, &stV1,0);
                }
                else
                if (AGO_g_OddFrame)
                    GLI_vDrawWorldOrthoPlanarSprite(&TempPos,(void *)p->VisualMaterial,MTH_M_xConstFloatToReal(0.1f),p->fScale[0],_p_stViewport,p->AnimTime,&stV2, &stV1,0);
                else
                {

                    stV3.xX = MTH_M_xMulSubMul(stV1.xY, stV2.xZ, stV1.xZ, stV2.xY);
                    stV3.xY = MTH_M_xMulSubMul(stV1.xZ, stV2.xX, stV1.xX, stV2.xZ);
                    stV3.xZ = MTH_M_xMulSubMul(stV1.xX, stV2.xY, stV1.xY, stV2.xX);

                    GLI_vDrawWorldOrthoPlanarSprite(&TempPos,(void *)p->VisualMaterial,MTH_M_xConstFloatToReal(0.1f), p->fScale[0],_p_stViewport,p->AnimTime,&stV3, &stV1,0);
                }
            }
        }
        else
        if ((p->ulType & AGO_GEOMETRY_TYPE_MASK) == AGO_ORTHOPLAN)
        {
            MTH3D_tdstVector stV1, stV2;
            MTH3D_tdstVector *p1,*p2;

            AGO_Define_OrthogonalVectors(&p->vDirection, &stV1, &stV2);

            if ((p->ulType & AGO_FOLLOWZ) == AGO_FOLLOWZ)
            {

                if (stV1.xZ > stV2.xZ)
                    { p1=&stV2; p2=&stV1; }
                else
                    { p1=&stV1; p2=&stV2; }
            }
            else { p1=&stV1; p2=&stV2; }

            if (GLI_vDrawWorldOrthoPlanarSprite(&p->vPosition,(void *)p->VisualMaterial,p->fScale[0],p->fScale[1],_p_stViewport,p->AnimTime, p1, p2,0))
            {

                p->ulType |= AGO_MUSTDIE;
            }
        }
        else
        if ((p->ulType & AGO_GEOMETRY_TYPE_MASK)==AGO_XYPLAN)
        {

            if (GLI_vDrawWorldPlanarSprite(&p->vPosition,(void *)p->VisualMaterial,p->fScale[0],p->fScale[1],_p_stViewport,p->AnimTime))
            {

                    p->ulType |= AGO_MUSTDIE;
            }
        }
        else
        {

            if (p->ulType & AGO_BASEDSCALE)
                p->vPosition.xZ += p->fScale[1];

            if (GLI_vDrawWorldSprite(&p->vPosition,(void *)p->VisualMaterial,p->fScale[0],p->fScale[1],_p_stViewport,p->AnimTime))
            {

                    p->ulType |= AGO_MUSTDIE;
            }

            if (p->ulType & AGO_BASEDSCALE)
                p->vPosition.xZ -= p->fScale[1];
        }

        if (((p->ulType & AGO_TYPEMASK) == AGO_MOVINGSINXY) || ((p->ulType & AGO_TYPEMASK) == AGO_MOVINGSINXYUP))
        {
            p->vPosition.xX -= AddX;
            p->vPosition.xY -= AddY;
            p->vPosition.xZ -= AddY + AddX;
        }

        if ((p->ulType & AGO_TYPEMASK) == AGO_SPIRALE)
        {
            p->vPosition.xX -= AddX;
            p->vPosition.xY -= AddY;
            p->vPosition.xZ -= AddZ;
        }
    }
}

/* 0x004610F0 */
void AGO_vVectorMulAddInternal(MTH_tdxReal *pfdest, MTH_tdxReal *pfsrc, MTH_tdxReal mul)
{
    int i;
    for (i = 0; i < 3; i++)
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
        /* the retail code adds the unrounded product (x87 stack, 53 bits); one rounding at the
         * store (MTH/MTH_def.h; docs/DEVIATIONS.md 89) */
        pfdest[i] = (MTH_tdxReal)( pfdest[i] + (double)pfsrc[i] * mul );
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
        pfdest[i] = pfdest[i] + pfsrc[i] * mul;
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}

/* 0x00461B10 */
void CreateType5AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                    void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;

	p_stPosition->xZ += MTH_M_xConstFloatToReal(0.6f);

	/* 0x00461B3B */
	g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(2.0f));
	Pos.xX = p_stPosition->xX;
	Pos.xY = p_stPosition->xY + MTH_C_Inv2;
	Pos.xZ = p_stPosition->xZ + MTH_M_xConstFloatToReal(0.8f);

	Direction.xX = MTH_C_ONE;
	Direction.xY = MTH_M_xConstFloatToReal(0.56f);
	Direction.xZ = MTH_M_xConstFloatToReal(-0.53f);
	AGO_vCreatePart( AGO_NAISSANCE_OBUS ,  &Pos,  &Direction,  parameter, MTH_M_xConstFloatToReal(0.8f), MTH_M_xConstFloatToReal(0.8f), hVisualMaterial );

	g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(2.0f));
	Pos.xX = p_stPosition->xX;
	Pos.xY = p_stPosition->xY - MTH_C_Inv2;
	Pos.xZ = p_stPosition->xZ + MTH_M_xConstFloatToReal(1.5f);
	Direction.xX = -MTH_C_Inv2;
	Direction.xY = MTH_M_xConstFloatToReal(-0.98f);
	Direction.xZ = MTH_M_xConstFloatToReal(0.23f);
	AGO_vCreatePart( AGO_NAISSANCE_OBUS  ,  &Pos,  &Direction,  parameter, MTH_C_Inv2, MTH_M_xConstFloatToReal(0.6f), hVisualMaterial );

	g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(2.0f));
	Pos.xX = p_stPosition->xX;
	Pos.xY = p_stPosition->xY + MTH_C_Inv2;
	Pos.xZ = p_stPosition->xZ - MTH_C_Inv2;
	Direction.xX = MTH_C_Inv2;
	Direction.xY = MTH_M_xConstFloatToReal(0.16f);
	Direction.xZ = MTH_M_xConstFloatToReal(0.13f);
	AGO_vCreatePart( AGO_NAISSANCE_OBUS ,  &Pos,  &Direction,  parameter, MTH_M_xConstFloatToReal(0.3f), MTH_M_xConstFloatToReal(0.3f), hVisualMaterial );

	g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(2.0f));
	Pos.xX = p_stPosition->xX;
	Pos.xY = p_stPosition->xY - MTH_C_Inv2;
	Pos.xZ = p_stPosition->xZ;
	Direction.xX = MTH_C_ONE;
	Direction.xY = MTH_M_xConstFloatToReal(-0.29f);
	Direction.xZ = MTH_M_xConstFloatToReal(-0.63f);
	AGO_vCreatePart( AGO_NAISSANCE_OBUS ,  &Pos,  &Direction,  parameter, MTH_C_ONE, MTH_C_ONE, hVisualMaterial );
}

/* 0x00461D80 */
void CreateType8AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection, void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH3D_tdstVector Pos2;
	MTH_tdxReal fNorm;
	MTH_tdxReal vx,vy;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	Pos.xZ = MTH_M_xAdd(Pos.xZ, MTH_M_xConstFloatToReal(0.2f));
	MTH3D_M_vCopyVector(&Pos2, &Pos);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	/* 0x461D9D */
	vx = -(Direction.xY);
	vy = Direction.xX;

	fNorm = MTH_M_xSqrt(MTH_M_xSqrAddSqr(vx, vy));

	if (fNorm >= 0.01f)
	{
		fNorm = MTH_M_xDiv(MTH_M_xConstFloatToReal(0.4f), fNorm);
		vx = MTH_M_xMul(vx, fNorm);
		vy = MTH_M_xMul(vy, fNorm);

		fNorm = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.9f), MTH_M_xConstFloatToReal(0.0f));

 		Pos.xX = Pos.xX + -(vx) + MTH_M_xMul(fNorm, Direction.xX);
 		Pos.xY = Pos.xY + -(vy) + MTH_M_xMul(fNorm, Direction.xY);

		fNorm = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.9f), MTH_M_xConstFloatToReal(0.0f));
		Pos2.xX = Pos2.xX + vx + MTH_M_xMul(fNorm, Direction.xX);
		Pos2.xY = Pos2.xY + vy + MTH_M_xMul(fNorm, Direction.xY);

		AGO_vCreatePart( AGO_RAYMAN_PLOUF_SKI ,  &Pos,   &Direction, MTH_M_xLongToReal(200), MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(0.8f), hVisualMaterial );
		AGO_vCreatePart( AGO_RAYMAN_PLOUF_SKI ,  &Pos2,  &Direction, MTH_M_xLongToReal(200), MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(0.8f), hVisualMaterial );
	}
}

/* 0x00461F40 */
void CreateType16AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection, void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos, Pos2, Direction;
	MTH_tdxReal xDeltaX, xDeltaY, xSqrDelta;
	MTH_tdxReal xNorm, xSideX, xSideY, xPosZ, xRight;
	MTH_tdxReal xRand1, xRand2;

	xDeltaX = MTH_M_xSub(p_stDirection->xX, AGO_g_Type16PrevX);
	xDeltaY = MTH_M_xSub(p_stDirection->xY, AGO_g_Type16PrevY);
	AGO_g_Type16PrevX = p_stDirection->xX;
	xSqrDelta = MTH_M_xAdd(MTH_M_xSqr(xDeltaY), MTH_M_xSqr(xDeltaX));
	AGO_g_Type16PrevY = p_stDirection->xY;
	if (xSqrDelta < MTH_M_xConstFloatToReal(0.0004f))
		return;

	xNorm = MTH_M_xSqrt(MTH_M_xAdd(MTH_M_xSqr(p_stDirection->xX), MTH_M_xSqr(MTH_M_xNeg(p_stDirection->xY))));
	xPosZ = MTH_M_xAdd(p_stPosition->xZ, MTH_M_xConstFloatToReal(0.2f));
	xRight = MTH_C_ZERO;
	if (MTH_M_xMul(MTH_M_xAdd(xDeltaX, xDeltaY), xSqrDelta) >= MTH_C_ZERO)
		xRight = MTH_C_ONE;
	if (xNorm < MTH_M_xConstFloatToReal(0.01f))
		return;

	xSideX = MTH_M_xMul(xNorm, MTH_M_xNeg(p_stDirection->xY));
	xSideY = MTH_M_xMul(xNorm, p_stDirection->xX);

	xRand1 = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(1.5f));
	Pos2.xX = MTH_M_xAdd(MTH_M_xSub(MTH_M_xMul(xRand1, p_stDirection->xX), MTH_M_xMul(xSideX, MTH_M_xConstFloatToReal(0.4f))), p_stPosition->xX);
	Pos2.xY = MTH_M_xAdd(MTH_M_xSub(MTH_M_xMul(xRand1, p_stDirection->xY), MTH_M_xMul(xSideY, MTH_M_xConstFloatToReal(0.4f))), p_stPosition->xY);
	xRand2 = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(1.3f));
	Pos2.xX = MTH_M_xSub(Pos2.xX, MTH_M_xMul(xSideX, MTH_M_xConstFloatToReal(0.4f)));
	Pos2.xY = MTH_M_xSub(Pos2.xY, MTH_M_xMul(xSideY, MTH_M_xConstFloatToReal(0.4f)));
	Pos2.xZ = xPosZ;

	Pos.xX = MTH_M_xAdd(MTH_M_xAdd(MTH_M_xAdd(MTH_M_xMul(xRand2, p_stDirection->xX), MTH_M_xMul(xSideX, MTH_M_xConstFloatToReal(0.4f))), p_stPosition->xX), MTH_M_xMul(xSideX, MTH_M_xConstFloatToReal(0.4f)));
	Pos.xY = MTH_M_xAdd(MTH_M_xAdd(MTH_M_xAdd(MTH_M_xMul(xRand2, p_stDirection->xY), MTH_M_xMul(xSideY, MTH_M_xConstFloatToReal(0.4f))), p_stPosition->xY), MTH_M_xMul(xSideY, MTH_M_xConstFloatToReal(0.4f)));
	Pos.xZ = xPosZ;

	Direction.xX = MTH_M_xMul(p_stDirection->xY, MTH_M_xConstFloatToReal(-0.6f));
	Direction.xY = MTH_M_xMul(p_stDirection->xX, MTH_M_xConstFloatToReal(0.6f));
	Direction.xZ = MTH_M_xSub(MTH_M_xMul(xSideX, p_stDirection->xY), MTH_M_xMul(p_stDirection->xX, xSideY));

	if (xRight == MTH_C_ZERO)
		AGO_vCreatePart(AGO_STILL | AGO_ORTHOPLAN | AGO_FOLLOWZ | AGO_SCALING_FAST | AGO_SHADE_MEGAFAST, &Pos, &Direction, MTH_M_xLongToReal(200), xSqrDelta, xSqrDelta, hVisualMaterial);
	else
	{
		Direction.xZ = MTH_M_xNeg(Direction.xZ);
		AGO_vCreatePart(AGO_STILL | AGO_ORTHOPLAN | AGO_FOLLOWZ | AGO_SCALING_FAST | AGO_SHADE_MEGAFAST, &Pos2, &Direction, MTH_M_xLongToReal(200), xSqrDelta, xSqrDelta, hVisualMaterial);
	}
}

/* 0x00462230 */
void CreateType72AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter)
{
    MTH3D_tdstVector Pos;
    MTH3D_tdstVector Direction;
    int i;
    MTH_tdxReal scale;

    MTH3D_M_vCopyVector(&Direction, p_stDirection);

    for (i = 0 ; i < 3 ; i++)
    {
        MTH_tdxReal x = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.05f), MTH_M_xConstFloatToReal(0.95f));

        MTH3D_M_vLinearInterpolVectorORG(&Pos, p_stPosition, p_stDirection, x);
        scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(1.0f));
        AGO_vCreatePart(AGO_STILL | AGO_SHADE_MEGAFAST | AGO_SCALING_FASTEST, &Pos, &Direction, parameter, scale, scale, hVisualMaterial);
    }
}

/* 0x00462320 */
void CreateType52AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection, void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;
	MTH_tdxReal scale;
	MTH_tdxReal *pPos = &Pos.xX;
	MTH_tdxReal *pDir = &Direction.xX;
	MTH_tdxReal *pInPos = &p_stPosition->xX;
	MTH_tdxReal *pInDir = &p_stDirection->xX;
	MTH_tdxReal *pExtra = &AGO_gExtraParameter1.xX;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	/* 0x00462320 */
	for (i = 0 ; i < 3 ; i++)
	{
		pPos[i] = pInPos[i] + MTH_M_xMul(MTH_C_4, pInDir[i]) + FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4)+ MTH_M_xMul(MTH_M_xConstFloatToReal(0.3f), pExtra[i]);
		pDir[i] = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f)) + pExtra[i];
	}

	scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.40f), MTH_M_xConstFloatToReal(0.45f));
	AGO_vCreatePart( AGO_ZELDA |  AGO_MOVING |  AGO_TIMELIMITED,  &Pos, &Direction,  MTH_C_ONE, scale, scale, hVisualMaterial );
}

void CreateType60AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection, void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;
	MTH_tdxReal scale;

	/* 0x4B9AF8 */
	if (AGO_g_SplashFlag)
		return;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	for (i = 0 ; i < 10 ; i++)
	{
		Direction.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-3.0f), MTH_M_xConstFloatToReal(3.0f));
		Direction.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-3.0f), MTH_M_xConstFloatToReal(3.0f));
		Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(2.0f), MTH_M_xConstFloatToReal(6.0f));
		scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.03f), MTH_M_xConstFloatToReal(0.05f));
		AGO_vCreatePart( AGO_FALLING | AGO_SHADE_SLOW | AGO_ENDASPLOUF,  &Pos,  &Direction,  Pos.xZ, scale, scale, hVisualMaterial);
	}
}

/* 0x00462580 */
void CreateType62AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection, void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;
	MTH_tdxReal scale;
	MTH_tdxReal time;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	for (i = 0 ; i < 10 ; i++)
	{
		Direction.xX = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
		Direction.xY = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
		Direction.xZ = MTH_C_ZERO;

		scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.01f), MTH_M_xConstFloatToReal(0.10f));
		/* 0x4B9AF8 */
		if (AGO_g_SplashFlag)
		{
			time = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(1.0f));
		}
		else
		{
			time = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(1.0f), MTH_M_xConstFloatToReal(3.0f));
		}

		AGO_vCreatePart( AGO_MOVING | AGO_TIMELIMITED,  &Pos,  &Direction,  time, scale, scale, hVisualMaterial );
	}
}

/* 0x004626B0 */
void CreateType35AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                       void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH3D_tdstVector stV1,stV2,stV3;
	MTH_tdxReal Mul1,Mul2;
	MTH_tdxReal cos1,sin1;

	MTH3D_M_vSubVector(&stV3, p_stPosition, p_stDirection);
	MTH3D_M_vNormalizeVector(&stV3, &stV3);

	AGO_Define_OrthogonalVectors(&stV3, &stV1, &stV2);

	Mul1 = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-6.28f), MTH_M_xConstFloatToReal(6.28f));

	cos1 = (MTH_tdxReal)cos((double)Mul1);
	sin1 = (MTH_tdxReal)sin((double)Mul1);

	stV3.xX = MTH_M_xMulAddMul(cos1, stV1.xX, sin1, stV2.xX);
	stV3.xY = MTH_M_xMulAddMul(cos1, stV1.xY, sin1, stV2.xY);
	stV3.xZ = MTH_M_xMulAddMul(cos1, stV1.xZ, sin1, stV2.xZ);

	Mul2 = MTH3D_M_xSqrVector(&stV3);

	if ((Mul2 < MTH_C_ONE) && (AGO_g_OddFrame))
	{
		Mul2 = MTH_M_xMul(Mul2, parameter);
	}
	else
	{
		Mul2 = MTH_M_xMul(MTH_M_xInvSqrt(Mul2), parameter);
	}
	MTH3D_M_vMulScalarVector(&Pos, Mul2, &stV3);
	MTH3D_M_vAddVector(&Pos, &Pos, p_stDirection);

	MTH3D_M_vCopyVector(&Direction, p_stPosition);

	AGO_vCreatePart( AGO_REMANANCE | AGO_GOINGTO ,  &Pos,  &Direction,  MTH_C_2 , MTH_M_xConstFloatToReal(0.9f), MTH_M_xConstFloatToReal(0.9f), hVisualMaterial );
}

/* 0x00462860 */
void CreateType15AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH_tdxReal scale;
	int i,j;
	MTH_tdxReal offset,offset2;

	for (i = 8 ; i ; i--)
	{
		g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_C_3);
		offset = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.5f), MTH_M_xConstFloatToReal(0.8f));
		offset2 = MTH_M_xMul(FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.5f), MTH_M_xConstFloatToReal(2.2f)), parameter);
		scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.8f), MTH_M_xConstFloatToReal(1.5f));

		Direction.xX = MTH_M_xMul(p_stDirection->xX, offset2);
		Direction.xY = MTH_M_xMul(p_stDirection->xY, offset2);
		Direction.xZ = MTH_M_xMul(p_stDirection->xZ, offset2);

		Pos.xX = MTH_M_xAdd(p_stPosition->xX, MTH_M_xMul(offset, p_stDirection->xX));
		Pos.xY = MTH_M_xAdd(p_stPosition->xY, MTH_M_xMul(offset, p_stDirection->xY));
		Pos.xZ = MTH_M_xAdd(p_stPosition->xZ, MTH_M_xMul(offset, p_stDirection->xZ));

		AGO_vCreatePart( AGO_MOVING_AND_SLOWING | AGO_SHADE_FAST,  &Pos,  &Direction,  offset2 , scale, scale, hVisualMaterial );
	}
}

/* 0x00462980 */
void CreateType158AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                      void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH_tdxReal scale;
	int i, j;
	MTH_tdxReal offset2;

	for (i = 8 ; i ; i--)
	{
		g_AGO_AnimTimeScale=FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(3.0f));
		offset2 = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(4.0f), MTH_M_xConstFloatToReal(6.5f));
		scale = parameter;

		Direction.xX = MTH_M_xMulAddMul(p_stDirection->xX, offset2, p_stDirection->xX, FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-1.5f), MTH_M_xConstFloatToReal(1.5f)));
		Pos.xX = MTH_M_xAdd(p_stPosition->xX, MTH_M_xMul(FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(0.3f)), p_stDirection->xX));
		Direction.xY = MTH_M_xMulAddMul(p_stDirection->xY, offset2, p_stDirection->xY, FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-1.5f), MTH_M_xConstFloatToReal(1.5f)));
		Pos.xY = MTH_M_xAdd(p_stPosition->xY, MTH_M_xMul(FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(0.3f)), p_stDirection->xY));
		Direction.xZ = MTH_M_xMulAddMul(p_stDirection->xZ, offset2, p_stDirection->xZ, FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-1.5f), MTH_M_xConstFloatToReal(1.5f)));
		Pos.xZ = MTH_M_xAdd(p_stPosition->xZ, MTH_M_xMul(FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xConstFloatToReal(0.3f)), p_stDirection->xZ));

		AGO_vCreatePart( AGO_MOVING   | AGO_SHADE_MID | AGO_SCALING_SLOW,  &Pos,  &Direction,  offset2 , scale, scale, hVisualMaterial );
	}
}

void CreateType21AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                       void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;
	int j;
	/* 0x4B9B18 */
	MTH_tdxReal xTemp;

	xTemp = MTH_M_xInv(parameter);

	Direction.xX = MTH_M_xMul(MTH_M_xSub(p_stDirection->xX, p_stPosition->xX), xTemp);
	Direction.xY = MTH_M_xMul(MTH_M_xSub(p_stDirection->xY, p_stPosition->xY), xTemp);
	Direction.xZ = MTH_M_xMul(MTH_M_xSub(p_stDirection->xZ, p_stPosition->xZ), xTemp);

	for (i = 0 ; MTH_M_xLongToReal(i) < parameter ; i++)
	{
		AGO_Part *p;

		Pos.xX = MTH_M_xAdd(p_stPosition->xX, MTH_M_xMul(MTH_M_xAdd(MTH_M_xLongToReal(i), AGO_g_Type21Offset), Direction.xX));
		Pos.xY = MTH_M_xAdd(p_stPosition->xY, MTH_M_xMul(MTH_M_xAdd(MTH_M_xLongToReal(i), AGO_g_Type21Offset), Direction.xY));
		Pos.xZ = MTH_M_xAdd(p_stPosition->xZ, MTH_M_xMul(MTH_M_xAdd(MTH_M_xLongToReal(i), AGO_g_Type21Offset), Direction.xZ));

		p = AGO_vCreatePart( AGO_STILL |  AGO_SHADE_TWOFRAMES,  &Pos,  NULL,  MTH_C_2 , MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(0.7f), hVisualMaterial);
		if (p)
			p->Transparency = MTH_M_xLongToReal(400);
	}
	AGO_g_Type21Offset = MTH_M_xAdd(AGO_g_Type21Offset, MTH_M_xMul(MTH_M_xConstFloatToReal(6.123456f), g_fTimeDifference));
	while (AGO_g_Type21Offset >= MTH_C_ONE)
		AGO_g_Type21Offset -= MTH_C_ONE;
}

/* 0x00462BB0 */
void CreateType65AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH_tdxReal scale;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	MTH3D_M_vSetVectorElements(&Direction, MTH_C_ZERO, MTH_C_ONE, MTH_C_ZERO);

	scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.100f), MTH_M_xConstFloatToReal(0.150f));

	AGO_vCreatePart(AGO_2DSPIRALE, &Pos, &Direction, MTH_M_xMul(MTH_M_xLongToReal(3), parameter), scale, scale, hVisualMaterial);
}

void CreateType28AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                       void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH_tdxReal scale;

	/* 0x4B9B1C */
	g_ffFrameTime = AGO_fGetTimeInSeconds();
	if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer28 == MTH_C_ZERO)) AGO_g_Timer28 = g_ffFrameTime;
	if (AGO_g_Timer28 > g_ffFrameTime) return;
	AGO_g_Timer28 = g_ffFrameTime + MTH_M_xConstFloatToReal(0.05f);

	Pos.xX = MTH_M_xAdd(MTH_M_xAdd(FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4), MTH_M_xMul(MTH_C_8, p_stDirection->xX)), p_stPosition->xX);
	Pos.xY = p_stPosition->xY + MTH_M_xMul(MTH_C_8, p_stDirection->xY) + FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4);
	Pos.xZ = p_stPosition->xZ + MTH_M_xMul(MTH_C_8, p_stDirection->xZ) + FLOAT_RANGED_RANDOM(-MTH_C_5, -MTH_C_4);
	scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.20f)), MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.25f)));
	Direction.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
	Direction.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
	Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(2.5f), MTH_M_xConstFloatToReal(4.5f));
	AGO_vCreatePart( AGO_ZELDA |  AGO_MOVINGSINXYUP |  AGO_APPEAR,  &Pos,  &Direction,  MTH_C_Inv2, scale, scale, hVisualMaterial );
}

/* 0x00462E30 */
void CreateType67AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                       void *hVisualMaterial, float parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	MTH_tdxReal scale;

	/* 0x4B9B20 */
	g_ffFrameTime = AGO_fGetTimeInSeconds();
	if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer67 == MTH_C_ZERO)) AGO_g_Timer67 = g_ffFrameTime;
	if (AGO_g_Timer67 > g_ffFrameTime) return;
	AGO_g_Timer67 = g_ffFrameTime + MTH_M_xConstFloatToReal(0.05f);

	Pos.xX = MTH_M_xAdd(p_stPosition->xX, MTH_M_xAdd(MTH_M_xMul(MTH_C_8, p_stDirection->xX), MTH_M_xMul(MTH_C_2, FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4))));
	Pos.xY = p_stPosition->xY + MTH_M_xMul(MTH_C_8, p_stDirection->xY) + MTH_M_xMul(MTH_C_2, FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4));
	Pos.xZ = p_stPosition->xZ + MTH_M_xMul(MTH_C_8, p_stDirection->xZ) + MTH_M_xMul(MTH_C_2, FLOAT_RANGED_RANDOM(-MTH_C_5, -MTH_C_4));
	scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.10f)), MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.15f)));
	Direction.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
	Direction.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
	Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(2.5f), MTH_M_xConstFloatToReal(4.5f));
	AGO_vCreatePart( AGO_ENDASPLOUF | AGO_ZELDA |  AGO_MOVINGSINXYUP |  AGO_APPEAR,  &Pos,  &Direction,  MTH_C_Inv2, scale, scale, hVisualMaterial );
}

#define LIMIT_AGO_TO_EVERY(timelimit) \
{ \
	static MTH_tdxReal NextBubble = MTH_C_ZERO;					 \
	g_ffFrameTime = AGO_fGetTimeInSeconds();			 \
	if ((AGO_g_MustReinitStaticVars) || (NextBubble == MTH_C_ZERO)) NextBubble = g_ffFrameTime;	 \
	if (NextBubble > g_ffFrameTime) return;			 \
	NextBubble = g_ffFrameTime + timelimit;				 \
}

void CreateType83AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                     void *hVisualMaterial, MTH_tdxReal parameter)
{
    MTH3D_tdstVector Pos;
    MTH3D_tdstVector Direction;
    MTH_tdxReal scale;

    LIMIT_AGO_TO_EVERY(MTH_M_xConstFloatToReal(0.05f));

    Pos.xX = MTH_M_xAdd(p_stPosition->xX, MTH_M_xAdd(MTH_M_xMul(MTH_C_5, p_stDirection->xX), MTH_M_xMul(MTH_C_2, FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2))));
    Pos.xY = p_stPosition->xY + MTH_M_xMul(MTH_C_5, p_stDirection->xY) + MTH_M_xMul(MTH_C_2, FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2));
    Pos.xZ = p_stPosition->xZ + MTH_M_xMul(MTH_C_5, p_stDirection->xZ) - MTH_M_xLongToReal(4);
    scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.20f)), MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.25f)));
    Direction.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
    Direction.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
    Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(2.5f), MTH_M_xConstFloatToReal(4.5f));

    AGO_vCreatePart(AGO_ZELDA | AGO_MOVINGSINXY | AGO_APPEAR, &Pos, &Direction, MTH_C_Inv2, scale, scale, hVisualMaterial);
}

/* 0x00463210 */
void CreateType104AGO(MTH3D_tdstVector *p_stPosition, MTH3D_tdstVector *p_stDirection,
                      void *hVisualMaterial, MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	for (i = 0 ; i < 10 ; i++)
	{
		Direction.xX = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
		Direction.xY = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
		Direction.xZ = MTH_C_ZERO;
		AGO_vCreatePart( AGO_FALLING | AGO_TIMELIMITED,  &Pos,  &Direction,  FLOAT_RANGED_RANDOM(MTH_C_ONE, MTH_C_3), MTH_C_ZERO, MTH_C_ZERO, hVisualMaterial );
	}
}

int __cdecl AGO_CompareVector(MTH3D_tdstVector *v1, MTH3D_tdstVector *v2)
{

	if ((v1->xX != v2->xX) ||
		(v1->xY != v2->xY) ||
		(v1->xZ != v2->xZ))
			return 0;
	return 1;
}

/* 0x00463320 */
void AGO_vTransformHandVector(MTH_tdxReal *Position, MTH_tdxReal *Direction)
{
	MTH_tdxReal other[3];
	Position[0] = MTH_M_xAdd(Position[0], MTH_M_xMul(Direction[0], MTH_M_xConstFloatToReal(0.13f)));
	Position[1] = MTH_M_xAdd(Position[1], MTH_M_xMul(Direction[1], MTH_M_xConstFloatToReal(0.13f)));
	Position[2] = MTH_M_xAdd(Position[2], MTH_M_xAdd(MTH_M_xMul(Direction[2], MTH_M_xConstFloatToReal(0.1f)), MTH_M_xConstFloatToReal(0.2f)));

	other[0] = Direction[1];
	other[1] = MTH_M_xNeg(Direction[0]);
	other[2] = MTH_C_ZERO;

	Position[0] = MTH_M_xAdd(Position[0], MTH_M_xMul(other[0], MTH_M_xConstFloatToReal(0.3f)));
	Position[1] = MTH_M_xAdd(Position[1], MTH_M_xMul(other[1], MTH_M_xConstFloatToReal(0.3f)));
}

void AGO_vAddParticle(unsigned long PartType,
					  MTH3D_tdstVector *p_stPosition,
					  MTH3D_tdstVector *p_stDirection,
					  void *hVisualMaterial,
					  MTH_tdxReal parameter)
{
	MTH3D_tdstVector Pos;
	MTH3D_tdstVector Direction;
	int i;
	MTH_tdxReal scale;

	g_AGO_AnimTimeScale = MTH_C_ONE;

	MTH3D_M_vCopyVector(&Pos, p_stPosition);
	MTH3D_M_vCopyVector(&Direction, p_stDirection);

	switch(PartType)
	{

		case 1:
			parameter += MTH_C_ONE;
			AGO_vCreatePart( AGO_STILL |  AGO_TIMELIMITED,  &Pos,  NULL,  MTH_C_2 , parameter, parameter, hVisualMaterial );
		break;

		case 2:
			parameter += MTH_C_ONE;
			AGO_vCreatePart( AGO_STILL |  AGO_TIMELIMITED,  &Pos,  NULL,  Direction.xX , parameter, parameter, hVisualMaterial );
		break;

		case 5:
			CreateType5AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
		break;

		case 7:
			AGO_g_PloufMaterial = hVisualMaterial;

			{
				g_ffFrameTime = AGO_fGetTimeInSeconds();
				if (AGO_g_Timer7 == MTH_C_ZERO)
					AGO_g_Timer7 = g_ffFrameTime;
				if (AGO_g_Timer7 > g_ffFrameTime)
					return;
				AGO_g_Timer7 = g_ffFrameTime + MTH_M_xConstFloatToReal(0.2f);
			}

			if (Direction.xX > MTH_M_xLongToReal(300))
				Direction.xX = MTH_M_xLongToReal(250);

			if (AGO_g_SplashFlag)
			{
				AGO_vCreatePart( AGO_RAYMAN_SMALL_PLOUF ,  &Pos,  &Direction,  Direction.xX, Direction.xZ, Direction.xZ, hVisualMaterial);
			}
			else
			{
				AGO_vCreatePart( AGO_RAYMAN_PLOUF ,  &Pos,  &Direction,  Direction.xX, Direction.xZ, Direction.xZ, hVisualMaterial);
			}
		break;

		case 8:
			CreateType8AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
		break;

		case 9:
		{
			scale = FLOAT_RANGED_RANDOM(MTH_C_Inv2, MTH_M_xConstFloatToReal(0.8f));
			AGO_vCreatePart( AGO_STILL | AGO_SHADE_FASTEST | AGO_UNSCALING_FAST,  &Pos,  NULL,  parameter, scale, scale, hVisualMaterial );
			for (i = 8 ; i ; i--)
			{
				Direction.xX = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
				Direction.xY = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
				Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xLongToReal(6));
				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.19f), MTH_M_xConstFloatToReal(0.35f));
				AGO_vCreatePart( AGO_FALLING | AGO_SHADE_FAST,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
			}
		}
		break;

		case 10:
		{

			g_ffFrameTime = AGO_fGetTimeInSeconds();
			if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer10 == MTH_C_ZERO))
				AGO_g_Timer10 = g_ffFrameTime;
			if (AGO_g_Timer10 > g_ffFrameTime)
				return;
			AGO_g_Timer10 = g_ffFrameTime + MTH_M_xConstFloatToReal(0.1f);
			MTH3D_M_vSetVectorElements(&Direction, MTH_C_ZERO, MTH_C_ZERO, MTH_C_ZERO);
			scale = MTH_M_xConstFloatToReal(0.40f);
			AGO_vCreatePart( AGO_FALLING_SLOW | AGO_UNSCALING_SLOW | AGO_SHADE_SLOW ,  &Pos,  &Direction, parameter, scale, scale, hVisualMaterial );
		}
		break;

		case 11:
			{
				MTH_tdxReal fRadius = p_stDirection->xX;
				MTH_tdxReal cos1,sin1;
				int Number = MTH_M_xRealToLong(parameter);

				for (i = 0 ; i < Number ; i++)
				{
					MTH_tdxReal angle = MTH_M_xDiv(MTH_M_xMul(MTH_M_xLongToReal(i), MTH_M_xConstFloatToReal(6.28f)), MTH_M_xLongToReal(Number));

					cos1 = (float)cos(angle);
					sin1 = (float)sin(angle);
					g_AGO_AnimTimeScale=FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_C_3);
					Pos.xX = p_stPosition->xX + MTH_M_xMul(fRadius, cos1);
					Pos.xY = p_stPosition->xY + MTH_M_xMul(fRadius, sin1);
					Pos.xZ = p_stPosition->xZ;
					Direction.xX = MTH_M_xMul(fRadius, cos1);
					Direction.xY = MTH_M_xMul(fRadius, sin1);
					Direction.xZ = MTH_M_xConstFloatToReal(1.53f);
					scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(1.2f));
					AGO_vCreatePart( AGO_APPARITION_FUMEE ,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
				}
			}
		break;

		case 15:
			{
				CreateType15AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 16:
			CreateType16AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
		break;

		case 19:
		{
			MTH_tdxReal fNorm;

			fNorm = MTH3D_M_xSqrVector(p_stDirection);
			if (fNorm <= MTH_M_xConstFloatToReal(0.001f))
				return;

			MTH3D_M_vMulScalarVector(p_stDirection, MTH_M_xInvSqrt(fNorm), p_stDirection);

			MTH3D_M_vCopyVector(&Direction, p_stDirection);
			scale = MTH_C_Inv2;
			AGO_vCreatePart( AGO_STILL | AGO_ORTHOPLAN | AGO_SCALING_SLOW | AGO_SHADE_MID ,  &Pos,  &Direction, parameter, scale, scale, hVisualMaterial );
		}
		break;

		case 20:
		{
			MTH_tdxReal fNorm;

			fNorm = MTH3D_M_xSqrVector(p_stDirection);
			if (fNorm <= MTH_M_xConstFloatToReal(0.001f))
				return;

			MTH3D_M_vMulScalarVector(p_stDirection, MTH_M_xInvSqrt(fNorm), p_stDirection);

			MTH3D_M_vCopyVector(&Direction, p_stDirection);
			scale = MTH_C_Inv2;
			AGO_vCreatePart( AGO_STILL | AGO_ORTHOPLAN | AGO_SCALING_FASTEST | AGO_SHADE_MEGAFAST ,  &Pos,  &Direction, parameter, scale, scale, hVisualMaterial );
		}
		break;

		case 21:
		{
				CreateType21AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
		}
		break;

		case 23:
		{

			AGO_vTransformHandVector(&Pos.xX, &Direction.xX);
			MTH3D_M_vCopyVector(&Direction, p_stPosition);

			scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.10f), MTH_M_xConstFloatToReal(0.15f));

			Pos.xX = Direction.xX + FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
			Pos.xY = Direction.xY + FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
			Pos.xZ = Direction.xZ + FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);

			AGO_vCreatePart( AGO_FASEGOINGTO ,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial);
		}
		break;

		case 26:
			{

				g_ffFrameTime = AGO_fGetTimeInSeconds();
				if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer1A == MTH_C_ZERO))
					AGO_g_Timer1A = g_ffFrameTime;
				if (AGO_g_Timer1A > g_ffFrameTime)
					return;
				AGO_g_Timer1A = g_ffFrameTime + FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_C_Inv2);

				if (Pos.xZ > parameter)
					return;

				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.02f), MTH_M_xConstFloatToReal(0.1f));
				Direction.xX = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Direction.xY = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Direction.xZ = FLOAT_RANGED_RANDOM(MTH_C_ONE, MTH_C_4);
				AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_ZLIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );

				Pos.xY += MTH_M_xConstFloatToReal(0.2f);
				Pos.xZ += MTH_M_xConstFloatToReal(0.2f);
				if (Pos.xZ < parameter)
					AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_ZLIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );
				Pos.xY -= MTH_C_Inv2;
				Pos.xZ += MTH_M_xConstFloatToReal(0.1f);
				if (Pos.xZ < parameter)
					AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_ZLIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );

			}
		break;

		case 27:
			{

				g_ffFrameTime = AGO_fGetTimeInSeconds();
				if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer1B == MTH_C_ZERO))
					AGO_g_Timer1B = g_ffFrameTime;
				if (AGO_g_Timer1B > g_ffFrameTime)
					return;
				AGO_g_Timer1B = g_ffFrameTime + FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_C_Inv2);

				if (parameter > MTH_M_xLongToReal(7))
					parameter = MTH_M_xLongToReal(7);

				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.02f), MTH_M_xConstFloatToReal(0.1f));
				Direction.xX = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Direction.xY = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Direction.xZ = FLOAT_RANGED_RANDOM(MTH_C_2, MTH_C_4);
				AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_TIMELIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );

				Pos.xY += MTH_M_xConstFloatToReal(0.2f);
				Pos.xZ += MTH_M_xConstFloatToReal(0.2f);
				AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_TIMELIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );
				Pos.xY -= MTH_C_Inv2;
				Pos.xZ += MTH_M_xConstFloatToReal(0.1f);
				AGO_vCreatePart( AGO_MOVINGSINXY |  AGO_TIMELIMITED | AGO_SCALING_MEGASLOW,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );

			}
		break;

		case 28:
			{
				CreateType28AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 29:
			{

				Pos.xX = p_stPosition->xX + MTH_M_xMul(MTH_M_xLongToReal(8), p_stDirection->xX) + FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4);
				Direction.xX = FLOAT_RANGED_RANDOM(-MTH_C_Inv2, MTH_C_Inv2);
				Pos.xY = p_stPosition->xY + MTH_M_xMul(MTH_M_xLongToReal(8), p_stDirection->xY) + FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4);
				Direction.xY = FLOAT_RANGED_RANDOM(-MTH_C_Inv2, MTH_C_Inv2);
				Pos.xZ = p_stPosition->xZ + MTH_M_xMul(MTH_M_xLongToReal(8), p_stDirection->xZ) + FLOAT_RANGED_RANDOM(-MTH_C_4, MTH_C_4);
				Direction.xZ = FLOAT_RANGED_RANDOM(-MTH_C_Inv2, MTH_C_Inv2);

				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.12f), MTH_M_xConstFloatToReal(0.19f));
				AGO_vCreatePart( AGO_ZELDA |  AGO_MOVINGSINXY |  AGO_APPEAR,  &Pos,  &Direction,  MTH_C_Inv2 , scale, scale, hVisualMaterial );
			}
		break;

		case 30:
		{
			scale = FLOAT_RANGED_RANDOM(MTH_C_Inv2, MTH_M_xConstFloatToReal(0.8f));
			AGO_vCreatePart( AGO_STILL | AGO_SHADE_FASTEST | AGO_UNSCALING_FAST,  &Pos,  NULL,  parameter, scale, scale, hVisualMaterial );
			for (i = MTH_M_xRealToLong(parameter) ; i ; i--)
			{
				Direction.xX = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
				Direction.xY = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
				Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_C_3);
				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.10f), MTH_M_xConstFloatToReal(0.15f));
				AGO_vCreatePart( AGO_FALLING | AGO_SHADE_FAST,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
			}
		}
		break;

		case 31:
		{

			g_ffFrameTime = AGO_fGetTimeInSeconds();
			if ((AGO_g_MustReinitStaticVars) || (AGO_g_Timer1F == MTH_C_ZERO))
				AGO_g_Timer1F = g_ffFrameTime;
			if (AGO_g_Timer1F > g_ffFrameTime)
				return;
			AGO_g_Timer1F = g_ffFrameTime + MTH_C_Inv2;

			Direction.xX = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
			Direction.xY = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
			Direction.xZ = FLOAT_RANGED_RANDOM(MTH_C_ZERO, MTH_M_xLongToReal(6));
			scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.35f), MTH_M_xConstFloatToReal(0.65f));
			AGO_vCreatePart( AGO_SPIRALE | AGO_SHADE_SLOW,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
		}
		break;

		case 33:
		{
			scale = FLOAT_RANGED_RANDOM(-parameter,parameter);
			Pos.xX -= MTH_M_xMul(scale, p_stDirection->xY);
			Pos.xY += MTH_M_xMul(scale, p_stDirection->xX);
			AGO_vCreatePart( AGO_STILL |  AGO_SHADE_FAST,  &Pos,  NULL,  MTH_C_2, MTH_C_2, MTH_C_2, hVisualMaterial );
		}
		break;

		case 35:
		{
			CreateType35AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
		}
		break;

		case 39:
			{
				scale = MTH_M_xMul(p_stDirection->xY, MTH_C_Inv2);
				AGO_vCreatePart( AGO_STILL | AGO_SCALING_SLOW | AGO_BASEDSCALE | AGO_SHADE_SLOW,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.01f) , scale, scale, hVisualMaterial );
			}
			break;

		case 42:
			{
				g_AGO_AnimTimeScale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.7f), MTH_M_xConstFloatToReal(1.8f));
				scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.2f), MTH_M_xConstFloatToReal(0.8f));
				Pos.xX += FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Pos.xY += FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
				Direction.xX = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
				Direction.xY = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xConstFloatToReal(0.2f));
				Direction.xZ = FLOAT_RANGED_RANDOM(MTH_C_ONE, MTH_C_2);
				AGO_vCreatePart( AGO_MOVING | AGO_SCALING_SLOW,  &Pos,  &Direction,  MTH_M_xConstFloatToReal(0.01f), scale, scale, hVisualMaterial );
			}
			break;

		case 45:
			{
				for (i = 9 ; i ; i--)
				{
					Direction.xX = FLOAT_RANGED_RANDOM(-MTH_M_xMul(MTH_C_2, parameter), MTH_M_xMul(MTH_C_2, parameter));
					Direction.xY = FLOAT_RANGED_RANDOM(-MTH_M_xMul(MTH_C_2, parameter), MTH_M_xMul(MTH_C_2, parameter));
					Direction.xZ = FLOAT_RANGED_RANDOM(-MTH_M_xMul(MTH_M_xConstFloatToReal(0.2f), parameter), MTH_M_xMul(MTH_M_xLongToReal(6), parameter));
					scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(MTH_M_xConstFloatToReal(0.8f), parameter), MTH_M_xMul(MTH_M_xConstFloatToReal(0.16f), parameter));
					AGO_vCreatePart( AGO_FALLING | AGO_SHADE_MID  | AGO_UNSCALING_FAST ,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
				}
			}
			break;

		case 46:
			{
				g_AGO_AnimTimeScale = MTH_M_xConstFloatToReal(0.7f);
				AGO_vCreatePart( AGO_STILL | AGO_SCALING_SLOW,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.01f) , MTH_M_xMul(MTH_C_Inv2, parameter), MTH_M_xMul(MTH_C_Inv2, parameter), hVisualMaterial );
				Pos.xX += FLOAT_RANGED_RANDOM(-MTH_M_xMul(MTH_C_2, parameter), MTH_M_xMul(MTH_C_2, parameter));
				Pos.xY += FLOAT_RANGED_RANDOM(-MTH_M_xMul(MTH_C_2, parameter), MTH_M_xMul(MTH_C_2, parameter));
				g_AGO_AnimTimeScale = MTH_M_xConstFloatToReal(1.25f);
				AGO_vCreatePart( AGO_STILL | AGO_SCALING_SLOW,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.01f) , MTH_M_xMul(MTH_C_Inv2, parameter), MTH_M_xMul(MTH_C_Inv2, parameter), hVisualMaterial );
			}
			break;

		case 47:
			{
				AGO_vCreatePart( AGO_STILL | AGO_SCALING_FASTEST | AGO_SHADE_TWOFRAMES,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.01f), parameter, parameter, hVisualMaterial );
			}
			break;

		case 48:
			{
				if (parameter >= MTH_M_xLongToReal(9))
				{
					AGO_vCreatePart( AGO_STILL | AGO_XYPLAN | AGO_SCALING_FASTEST |  AGO_SHADE_MID,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f) , MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.7f)), MTH_M_xMul(parameter, MTH_M_xConstFloatToReal(0.7f)), hVisualMaterial );
				}
				else
				{
					AGO_vCreatePart( AGO_STILL | AGO_XYPLAN | AGO_SCALING_FASTEST |  AGO_SHADE_FAST,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f) , MTH_M_xMul(MTH_M_xConstFloatToReal(0.05f), parameter), MTH_M_xMul(MTH_M_xConstFloatToReal(0.05f), parameter), hVisualMaterial );
				}
			}
			break;

		case 49:
			{
				AGO_Part *p;
				p = AGO_vCreatePart( AGO_STILL | AGO_SCALING_XTOY | AGO_SHADE_MEGAFAST,  &Pos,  NULL,  MTH_M_xLongToReal(255), MTH_M_xMul(MTH_M_xConstFloatToReal(0.7f), parameter), MTH_M_xMul(MTH_M_xConstFloatToReal(0.7f), parameter), hVisualMaterial );
				if (p)
					p->Transparency = MTH_M_xLongToReal(300);
			}
			break;

		case 50:
			{
				MTH3D_M_vCopyVector(&AGO_gExtraParameter1, &Pos);
				MTH3D_M_vCopyVector(&AGO_gExtraParameter2, &Direction);

				AGO_gExtraFloatParameter = parameter;

				AGO_gExtraMaterial = hVisualMaterial;
			}
			break;

		case 51:
			{
				AGO_Part *p;
				p = AGO_vCreatePart(AGO_STILL | AGO_REMANANCE2 | AGO_SHADE_MEGAFAST,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f) , MTH_C_ONE, MTH_C_ONE, hVisualMaterial );
				if (p)
					MTH3D_M_vCopyVector(&p->vInitialPosition, &p->vDirection);
			}
			break;

		case 52:
			{
				CreateType52AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 55:
			{
				scale = Direction.xX;
				/* 0x0046469E */
				i = MTH_M_xRealToLong(Direction.xY) + 1;
				for ( ; i ; i--)
				{
					Direction.xX = FLOAT_RANGED_RANDOM(-parameter, parameter);
					Direction.xY = FLOAT_RANGED_RANDOM(-parameter, parameter);
					Direction.xZ = FLOAT_RANGED_RANDOM(-parameter, parameter);
					AGO_vCreatePart( AGO_MOVING |  AGO_SHADE_FAST,  &Pos, &Direction,  MTH_C_ONE , scale, scale, hVisualMaterial );
				}
			}
		break;

		case 60:
			{
				CreateType60AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 62:
			{
				CreateType62AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 65:
			{
				CreateType65AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		case 67:
			{
				CreateType67AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
			}
		break;

		default:
			AGO_vAddParticleContd(PartType, p_stPosition, p_stDirection, hVisualMaterial, parameter);
			break;
	}
}

void AGO_vAddParticleContd(unsigned long PartType,
                           MTH3D_tdstVector *p_stPosition,
                           MTH3D_tdstVector *p_stDirection,
                           void *hVisualMaterial,
                           float parameter)
{
    int i;
    MTH_tdxReal scale;
    MTH3D_tdstVector Pos, Direction;

    g_AGO_AnimTimeScale = MTH_C_ONE;

    MTH3D_M_vCopyVector(&Pos, p_stPosition);
    MTH3D_M_vCopyVector(&Direction, p_stDirection);

    switch (PartType)
    {
        case 68:
        {
            for (i = 6 ; i ; i--)
            {
                Direction.xX = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
                Direction.xY = FLOAT_RANGED_RANDOM(MTH_C_MinusONE, MTH_C_ONE);
                Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_C_4);
                scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.05f), MTH_M_xConstFloatToReal(0.12f));
                AGO_vCreatePart( AGO_FALLING_SLOW | AGO_SHADE_FAST,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
            }
        }
        break;

        case 69:
        {
            AGO_Part *p;
            int j;

            AGO_vTransformHandVector(&Pos.xX, &Direction.xX);

            /* 0x004649FE */
            for (j = 0; j < 3; j++)
            {
                Direction.xX = Pos.xX + FLOAT_RANGED_RANDOM(-MTH_M_xConstFloatToReal(1.5f), MTH_M_xConstFloatToReal(1.5f));
                Direction.xY = Pos.xY + FLOAT_RANGED_RANDOM(-MTH_M_xConstFloatToReal(1.5f), MTH_M_xConstFloatToReal(1.5f));
                Direction.xZ = Pos.xZ + FLOAT_RANGED_RANDOM(-MTH_M_xConstFloatToReal(1.5f), MTH_M_xConstFloatToReal(1.5f));
                p = AGO_vCreatePart(AGO_STILL | AGO_REMANANCE2 | AGO_SHADE_TWOFRAMES,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f), MTH_C_5, MTH_C_5, hVisualMaterial );
                if (p)
                    MTH3D_M_vCopyVector(&p->vInitialPosition, &Direction);
            }
        }
        break;

        case 71:
        {
            AGO_Part *p;
            AGO_vTransformHandVector(&Pos.xX, &Direction.xX);
            scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(MTH_M_xConstFloatToReal(0.3f), parameter), MTH_M_xMul(MTH_M_xConstFloatToReal(0.3f), parameter));
            p = AGO_vCreatePart(AGO_STILL | AGO_SHADE_TWOFRAMES,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f) , scale, scale, hVisualMaterial );
            if (p)
                p->Transparency = MTH_M_xLongToReal(500);
        }
        break;

        case 72:
        {
            CreateType72AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
        }
        break;

        case 83:
        {
            CreateType83AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
        }
        break;

        case 99:
        {
            scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.5f), MTH_M_xConstFloatToReal(0.8f));
            AGO_vCreatePart( AGO_STILL | AGO_SHADE_FASTEST | AGO_UNSCALING_FAST,  &Pos,  NULL,  parameter, scale, scale, hVisualMaterial );

            for (i = 4 + 4 * MTH_M_xRealToLong(parameter) ; i ; i--)
            {
                Direction.xX = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
                Direction.xY = FLOAT_RANGED_RANDOM(-MTH_C_2, MTH_C_2);
                Direction.xZ = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(-0.2f), MTH_M_xLongToReal(6));
                scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.19f), MTH_M_xConstFloatToReal(0.35f));
                AGO_vCreatePart( AGO_FALLING | AGO_SHADE_FAST,  &Pos,  &Direction,  parameter, scale, scale, hVisualMaterial );
            }
        }
        break;

        case 100:
        case 101:
        case 102:
        case 103:
            break;

        case 104:
            CreateType104AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
            break;

        case 105:
        {
            int j;
            scale = Direction.xX;
            i = MTH_M_xRealToLong(Direction.xY) + 1;

            /* 0x00464CB5 */
            for ( ; i ; i--)
            {
                Direction.xX = FLOAT_RANGED_RANDOM(-parameter, parameter);
                Direction.xY = FLOAT_RANGED_RANDOM(-parameter, parameter);
                Direction.xZ = FLOAT_RANGED_RANDOM(-parameter, parameter);
                AGO_vCreatePart( AGO_FALLING_MEGAFAST | AGO_BIG_RANDOM_SCALE | AGO_SHADE_FAST,  &Pos, &Direction,  MTH_C_ONE , scale, scale, hVisualMaterial );
            }
        }
        break;

        case 110:
        {
            AGO_Part *p;
            /* 0x00464d3b */
            p = AGO_vCreatePart( AGO_FRAME,  &Pos, &Direction,  parameter, MTH_C_ONE, MTH_C_ONE, hVisualMaterial );
            if (p)
                p->Transparency = parameter;
        }
        break;

        case 120:
        {
            AddGauge(&Pos.xX, &Direction.xX, parameter, AGO_gExtraMaterial, hVisualMaterial);
        }
        break;

        case 125:
        {
            AddIcone(&Pos.xX, &Direction.xX, parameter, hVisualMaterial);
        }
        break;

        case 132:
        {
            MTH_tdxReal Norm;

            scale = FLOAT_RANGED_RANDOM(MTH_M_xMul(MTH_M_xConstFloatToReal(0.6f), parameter), MTH_M_xMul(MTH_M_xConstFloatToReal(0.8f), parameter));

            Direction.xX = MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132X)) - MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), SINUS(AGO_g_Angle132Y));
            Direction.xY = MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), SINUS(AGO_g_Angle132X)) + MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132Y)) + MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132Z)) - MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), SINUS(AGO_g_Angle132X));
            Direction.xZ = MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132X)) - MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132Y)) + MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), SINUS(AGO_g_Angle132Z)) - MTH_M_xMul_32(MTH_M_xConstFloatToReal(0.5773502691896f), COSINUS(AGO_g_Angle132Y));

            AGO_g_Angle132X = AGO_g_Angle132X + g_fTimeDifference;

            AGO_g_Angle132Y = AGO_g_Angle132Y - MTH_M_xMul(g_fTimeDifference, MTH_M_xConstFloatToReal(-6.9f));
            AGO_g_Angle132Z = AGO_g_Angle132Z - MTH_M_xMul(g_fTimeDifference, MTH_M_xConstFloatToReal(-3.1564f));

            MTH3D_M_vNormalizeVector(&Direction, &Direction);

            AGO_vCreatePart(AGO_ORTHOPLAN | AGO_STILL | AGO_SHADE_FASTEST,  &Pos,  &Direction,  MTH_M_xConstFloatToReal(0.1f) , scale, scale, hVisualMaterial );

            Pos.xX += p_stDirection->xX;
            Pos.xY += p_stDirection->xY;
            Pos.xZ += p_stDirection->xZ;
            Norm = Direction.xX;
            Direction.xX = Direction.xZ;
            Direction.xZ = Norm;

            AGO_vCreatePart(AGO_ORTHOPLAN | AGO_STILL | AGO_SHADE_FASTEST,  &Pos,  &Direction,  MTH_M_xConstFloatToReal(0.1f) , scale, scale, hVisualMaterial );
        }
        break;

        case 151:
        {
            AGO_Part *p;
            scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.1f), MTH_M_xConstFloatToReal(0.5f));
            p = AGO_vCreatePart(AGO_MOVING | AGO_TIMELIMITED | AGO_UNSHADE,  &Pos,  &Direction,  parameter , scale, scale, hVisualMaterial );
            if (p)
                p->Transparency = MTH_M_xConstFloatToReal(0.01f);
        }
        break;

        case 155:
        {
            scale = Direction.xX;
            i = MTH_M_xRealToLong(Direction.xY) + 1;
            for ( ; i ; i--)
            {
                Direction.xX = FLOAT_RANGED_RANDOM(-parameter, parameter);
                Direction.xY = FLOAT_RANGED_RANDOM(-parameter, parameter);
                Direction.xZ = FLOAT_RANGED_RANDOM(-parameter, parameter);
                AGO_vCreatePart( AGO_MOVING |  AGO_SHADE_MEGAFAST,  &Pos, &Direction,  MTH_C_ONE , scale, scale, hVisualMaterial );
            }
        }
        break;

        case 156:
            parameter += MTH_C_ONE;
            g_AGO_AnimTimeScale = MTH_M_xConstFloatToReal(0.3333333f);
            AGO_vCreatePart( AGO_STILL |  AGO_TIMELIMITED,  &Pos,  NULL,  MTH_C_2 , parameter, parameter, hVisualMaterial );
        break;

        case 157:
            AGO_vCreatePart( AGO_STILL | AGO_XYPLAN | AGO_SHADE_TWOFRAMES,  &Pos,  NULL,  MTH_C_2 , parameter, parameter, hVisualMaterial );
        break;

        case 158:
            CreateType158AGO(p_stPosition, p_stDirection, hVisualMaterial, parameter);
        break;

        case 163:
        {
            AGO_Part *p;
            int i;

            for (i = 0 ; i < AGO_g_ulNumberOfAgos ; i++)
            {
                p = &AGO_g_AGO[i];
                if (p->ulType == AGO_STILL | AGO_REMANANCE3)
                {
                    if ((AGO_CompareVector(&p->vInitialPosition, &Pos)) &&
                        (AGO_CompareVector(&p->vPosition, &Direction))) return;
                    if ((AGO_CompareVector(&p->vInitialPosition, &Direction)) &&
                        (AGO_CompareVector(&p->vPosition, &Pos))) return;
                }
            }

            p = &AGO_g_AGO[AGO_g_ulNumberOfAgos];
            AGO_vCreatePart(AGO_STILL | AGO_REMANANCE3,  &Pos,  NULL,  MTH_M_xConstFloatToReal(0.1f) , MTH_C_ONE, MTH_C_ONE, hVisualMaterial );

            MTH3D_M_vCopyVector(&p->vInitialPosition, &Direction);

            AGO_g_bUsingMapMondeAGOs = 1;
        }
        break;

        case 167:
        {
            if (parameter <= MTH_M_xConstFloatToReal(0.01f))
                AGO_g_SplashFlag = 0;
            else
                AGO_g_SplashFlag = 1;
        }
        break;

        case 170:
        {
            AGO_vAddLogoPart(parameter, hVisualMaterial);
        }
        break;

        case 171:
        {
            AGO_vActivateLogoDisplay(p_stPosition, p_stDirection, parameter);
        }
        break;
        case 175:
        {
            int j;
            MTH_tdxReal fNorm1 = MTH_C_ZERO;
            MTH3D_tdstVector V1, V2, V3, V4;

            if (parameter == MTH_C_ZERO)
                return;

            parameter = MTH_M_xMul(parameter, MTH_C_Inv2);

            MTH3D_M_vCopyVector(&V4, &Direction);
            MTH3D_M_vSubVector(&Direction, &Direction, &Pos);
            fNorm1 = MTH3D_M_xSqrVector(&Direction);

            if (fNorm1 != MTH_C_ZERO)
            {
                MTH3D_M_vNormalizeVector(&Direction, &Direction);

                AGO_Define_OrthogonalVectors(&Direction, &V2, &V1);

                for (j = 0 ; j < 12 ; j++)
                {
                    fNorm1 = MTH_C_ZERO;

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
                    /* the retail code draws the random number of the second product first and
                     * rounds that product at its store (the next random number is a call), then
                     * keeps the first product and the sum on the x87 stack (53 bits) until the
                     * component's store; the norm of the rounded components stays unrounded,
                     * the inverse norm times the parameter is rounded, each new component is
                     * rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 71) */
                    {
                        MTH_tdxReal xTerm;
                        double dNorm;

                        xTerm = (MTH_tdxReal)( V2.xX * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) );
                        V3.xX = (MTH_tdxReal)( V1.xX * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) + xTerm );
                        xTerm = (MTH_tdxReal)( V2.xY * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) );
                        V3.xY = (MTH_tdxReal)( V1.xY * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) + xTerm );
                        xTerm = (MTH_tdxReal)( V2.xZ * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) );
                        V3.xZ = (MTH_tdxReal)( V1.xZ * FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)) + xTerm );
                        dNorm = (double)V3.xX * V3.xX + (double)V3.xY * V3.xY + (double)V3.xZ * V3.xZ;

                        if (dNorm != 0.0)
                        {
                            fNorm1 = (MTH_tdxReal)( 1.0 / sqrt(dNorm) * parameter );
                            V3.xX = (MTH_tdxReal)( (double)V3.xX * fNorm1 + V4.xX );
                            V3.xY = (MTH_tdxReal)( (double)V3.xY * fNorm1 + V4.xY );
                            V3.xZ = (MTH_tdxReal)( (double)V3.xZ * fNorm1 + V4.xZ );
                        }
                    }
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
                    V3.xX = MTH_M_xMul(V1.xX, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8))) + MTH_M_xMul(V2.xX, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)));
                    V3.xY = MTH_M_xMul(V1.xY, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8))) + MTH_M_xMul(V2.xY, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)));
                    V3.xZ = MTH_M_xMul(V1.xZ, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8))) + MTH_M_xMul(V2.xZ, FLOAT_RANGED_RANDOM(-MTH_M_xLongToReal(8), MTH_M_xLongToReal(8)));
                    fNorm1 = MTH3D_M_xSqrVector(&V3);

                    if (fNorm1 != MTH_C_ZERO)
                    {
                        fNorm1 = MTH_M_xMul(MTH_M_xInvSqrt(fNorm1), parameter);
                        MTH3D_M_vMulAddVector(&V3, fNorm1, &V3, &V4);
                    }
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */

                    scale = FLOAT_RANGED_RANDOM(MTH_M_xConstFloatToReal(0.05f), MTH_M_xConstFloatToReal(0.3f));
                    AGO_vCreatePart( AGO_GOTO  ,  &V3,  &Pos,  MTH_C_2, scale, scale, hVisualMaterial );
                }
            }
        }
        break;

        case 260:
        case 261:
        case 300:
            break;

        case 500:
        {

            unsigned long IntParam=(int)parameter;

            AGO_vCreateTriangle(
                &AGO_gExtraParameter1.xX,
                &AGO_gExtraParameter2.xX,
                &Pos.xX,
                AGO_gExtraMaterial,
                0.0f,0.0f,
                1.0f,0.0f,
                1.0f,1.0f,
                AGO_gExtraFloatParameter,
                IntParam);

            if (IntParam & 1)
            {
                AGO_vCreateTriangle(
                    &Direction.xX,
                    &AGO_gExtraParameter1.xX,
                    &Pos.xX,
                    AGO_gExtraMaterial,
                    0.0f,1.0f,
                    0.0f,0.0f,
                    1.0f,1.0f,
                    AGO_gExtraFloatParameter,
                    IntParam);
            }
        }
        break;

        case 0:
        default:
            AGO_vCreatePart( AGO_STILL | AGO_TIMELIMITED | AGO_LOOPANIM,  &Pos,  NULL,  MTH_C_2 , MTH_C_ONE, MTH_C_ONE, hVisualMaterial );
            break;
    }
}

/* 0x004656E0 */
void AGO_Define_OrthogonalVectors(MTH3D_tdstVector *p_stDirection, MTH3D_tdstVector *p_stV1, MTH3D_tdstVector *p_stV2)
{
	MTH3D_tdstVector stV1, stV2, stV3;
	MTH_tdxReal xNorm1, xNorm2, xNorm3;

	stV1.xX = (-(p_stDirection->xY)); stV1.xY = p_stDirection->xX; stV1.xZ = MTH_C_ZERO;
	stV2.xX = (-(p_stDirection->xZ)); stV2.xY = MTH_C_ZERO; stV2.xZ = p_stDirection->xX;
	stV3.xX = MTH_C_ZERO; stV3.xY = (-(p_stDirection->xZ)); stV3.xZ = p_stDirection->xY;

#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
	/* the retail code keeps the squared norms on the x87 stack (53 bits): the first compare
	 * takes the third norm unrounded against the stored first one, the second compare takes
	 * stored norms; the inverse norm scales the second component unrounded and the others
	 * after its store, and the scaled first component enters the cross product unrounded;
	 * each result is rounded once, at its store (MTH/MTH_def.h; docs/DEVIATIONS.md 90) */
	{
		double dNorm3, dInv, dV1X;
		MTH_tdxReal xInv;

		xNorm1 = (MTH_tdxReal)( (double)stV1.xX * stV1.xX + (double)stV1.xY * stV1.xY );
		xNorm2 = (MTH_tdxReal)( (double)stV2.xX * stV2.xX + (double)stV2.xZ * stV2.xZ );
		dNorm3 = (double)stV3.xY * stV3.xY + (double)stV3.xZ * stV3.xZ;
		xNorm3 = (MTH_tdxReal)dNorm3;

		if (dNorm3 > xNorm1)
		{
			stV1.xX = stV3.xX;
			stV1.xY = stV3.xY;
			stV1.xZ = stV3.xZ;
			xNorm1 = xNorm3;
		}
		if (MTH_M_bGreater(xNorm2, xNorm1))
		{
			stV1.xX = stV2.xX;
			stV1.xY = stV2.xY;
			stV1.xZ = stV2.xZ;
			xNorm1 = xNorm2;
		}

		dInv = 1.0 / sqrt((double)xNorm1);
		xInv = (MTH_tdxReal)dInv;
		dV1X = (double)xInv * stV1.xX;
		stV1.xY = (MTH_tdxReal)( dInv * stV1.xY );
		stV1.xZ = (MTH_tdxReal)( (double)xInv * stV1.xZ );

		p_stV2->xX = (MTH_tdxReal)( (double)p_stDirection->xY * stV1.xZ - (double)p_stDirection->xZ * stV1.xY );
		p_stV2->xY = (MTH_tdxReal)( p_stDirection->xZ * dV1X - (double)p_stDirection->xX * stV1.xZ );
		p_stV2->xZ = (MTH_tdxReal)( (double)p_stDirection->xX * stV1.xY - p_stDirection->xY * dV1X );

		p_stV1->xX = (MTH_tdxReal)dV1X;
		p_stV1->xY = stV1.xY;
		p_stV1->xZ = stV1.xZ;
	}
#else /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
	xNorm1 = MTH3D_M_xSqrVector(&stV1);
	xNorm2 = MTH3D_M_xSqrVector(&stV2);
	xNorm3 = MTH3D_M_xSqrVector(&stV3);

	if (MTH_M_bGreater(xNorm3, xNorm1))
	{
		stV1.xX = stV3.xX;
		stV1.xY = stV3.xY;
		stV1.xZ = stV3.xZ;
		xNorm1 = xNorm3;
	}
	if (MTH_M_bGreater(xNorm2, xNorm1))
	{
		stV1.xX = stV2.xX;
		stV1.xY = stV2.xY;
		stV1.xZ = stV2.xZ;
		xNorm1 = xNorm2;
	}

	MTH3D_M_vMulScalarVector(&stV1, MTH_M_xInvSqrt(xNorm1), &stV1);

	p_stV2->xX = MTH_M_xMulSubMul(p_stDirection->xY, stV1.xZ, p_stDirection->xZ, stV1.xY);
	p_stV2->xY = MTH_M_xMulSubMul(p_stDirection->xZ, stV1.xX, p_stDirection->xX, stV1.xZ);
	p_stV2->xZ = MTH_M_xMulSubMul(p_stDirection->xX, stV1.xY, p_stDirection->xY, stV1.xX);

	p_stV1->xX = stV1.xX;
	p_stV1->xY = stV1.xY;
	p_stV1->xZ = stV1.xZ;
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
}

AGO_Triangles AGO_g_pAGO_Triangles[AGO_MAX_TRIANGLES];   /* 0x004E1620 */

float AGO_g_LogoPosition[4];        /* 0x004E1600 */

/* 0x00465850 */
void AGO_vAddLogoPart(MTH_tdxReal parameter, void *hVisualMaterial)
{
    AGO_g_LogoMaterials[((long)(parameter))] = hVisualMaterial;
}

/* 0x00465870 */
void AGO_vActivateLogoDisplay(MTH3D_tdstVector *pPosition, MTH3D_tdstVector *pDirection, MTH_tdxReal parameter)
{
    AGO_g_LogoPosition[0] = pPosition->xX;
    AGO_g_LogoPosition[1] = pPosition->xY;
    AGO_g_LogoPosition[2] = pDirection->xX;
    AGO_g_LogoPosition[3] = pDirection->xY;
    AGO_g_xLogoTransparency = parameter;
}

void AGO_vDisplayLogo(GLD_tdstViewportAttributes *p_stVpt)
{

    int i, j;
    MTH_tdxReal x, y, dx, dy, xNext, yNext;

    if (GAM_g_bEngineFrozen)
        return;

    dx = (MTH_tdxReal)floor((AGO_g_LogoPosition[2] - AGO_g_LogoPosition[0])
                            * p_stVpt->dwRightInPix * 0.00166666659f);
    dy = (MTH_tdxReal)floor((AGO_g_LogoPosition[3] - AGO_g_LogoPosition[1])
                            * p_stVpt->dwBottomInPix * 0.00333333318f);
    GLI_vSetGlobalAlpha(AGO_g_xLogoTransparency);
    x = (MTH_tdxReal)floor(p_stVpt->dwRightInPix * AGO_g_LogoPosition[0] * 0.01f);

    for (i = 0 ; i < 6 ; i++)
    {
        y = (MTH_tdxReal)floor(p_stVpt->dwBottomInPix * AGO_g_LogoPosition[1] * 0.01f);
        xNext = x + dx;
        for (j = 0 ; j < 3 ; j++)
        {
            yNext = y + dy;

            GLI_vDraw2DSprite(p_stVpt, xNext, x, y, yNext, AGO_g_LogoMaterials[j + 3 * i]);
            y = yNext;
        }
        x = xNext;
    }
}

void __cdecl InitIcones(void)
{
    int i;
    for (i = 0; i < MAX_ICONES; i++)
        AGO_g_TheIcones[i].Transparency = 0;
}

/* 0x00460600 */
void AGO_vDisplayIcones(GLD_tdstViewportAttributes *p_stVpt)
{
    int i;

    for (i = 0; i < MAX_ICONES; i++)
    {
        if ((!GAM_g_bEngineFrozen) || ((i > 14) && (i < 25)))
            if (AGO_g_TheIcones[i].Transparency > 0)
            {
#ifdef RAYMAN2_WIDESCREEN
                /* HUD (engine not frozen): the icon's group may go to a screen edge */
                GLI_fn_vSetSafeAreaAnchorOfBox(AGO_M_lSafeAreaKeyIcone(i));
#endif /* RAYMAN2_WIDESCREEN */
                GLI_vSetGlobalAlpha((float)AGO_g_TheIcones[i].Transparency);
                GLI_vDraw2DSpriteWithPercent(p_stVpt,
                    AGO_g_TheIcones[i].Coords[0], AGO_g_TheIcones[i].Coords[1],
                    AGO_g_TheIcones[i].Coords[2], AGO_g_TheIcones[i].Coords[3],
                    AGO_g_TheIcones[i].Material);
#ifdef RAYMAN2_WIDESCREEN
                GLI_g_eSafeAreaAnchor = GLI_C_eSafeAreaCentre;
#endif /* RAYMAN2_WIDESCREEN */
            }
    }
}

void AGO_vDisplayGAUGES(GLD_tdstViewportAttributes *p_stVpt)
{
	int i;
	AGO_Gauge *pG;

#ifdef RAYMAN2_WIDESCREEN
	fn_vComputeSafeAreaAnchors();
#endif /* RAYMAN2_WIDESCREEN */

	/* 0x00460670 */
	for(i=0;i<MAX_GAUGES;i++)
	{
		pG = &AGO_g_TheGauges[i];

		if (pG->Transparency > 0)
		{
			MTH_tdxReal diffx,diffy;
			MTH_tdxReal position;

			diffx = MTH_M_xSub(pG->Coords[2], pG->Coords[0]);
			diffy = MTH_M_xSub(pG->Coords[3], pG->Coords[1]);

#ifdef RAYMAN2_WIDESCREEN
			/* HUD (engine not frozen): the gauge's group may go to a screen edge */
			GLI_fn_vSetSafeAreaAnchorOfBox(AGO_M_lSafeAreaKeyGauge(i));
#endif /* RAYMAN2_WIDESCREEN */
			if (MTH_M_bGreater(diffx, diffy))
			{
				position = MTH_M_xAdd(pG->Coords[0], MTH_M_xMul(MTH_M_xMul(pG->Position, diffx), MTH_M_xConstFloatToReal(0.01f)));
				GLI_vSetGlobalAlpha(MTH_M_xLongToReal(pG->Transparency));

				GLI_vDraw2DSpriteWithPercent(	p_stVpt,
									pG->Coords[0],
									pG->Coords[1],
									position,
									pG->Coords[3],
									pG->FullMaterial);

				if (MTH_M_bLess(pG->Position, MTH_M_xLongToReal(100)))
				{
					GLI_vDraw2DSpriteWithPercent(	p_stVpt,
										position,
										pG->Coords[1],
										pG->Coords[2],
										pG->Coords[3],
										pG->EmptyMaterial);
				}

			}
			else
			{
				position = MTH_M_xSub(pG->Coords[3], MTH_M_xMul(MTH_M_xMul(pG->Position, diffy), MTH_M_xConstFloatToReal(0.01f)));
				GLI_vSetGlobalAlpha(MTH_M_xLongToReal(pG->Transparency));

				GLI_vDraw2DSpriteWithPercent(	p_stVpt,
									pG->Coords[0],
									position,
									pG->Coords[2],
									pG->Coords[3],
									pG->FullMaterial);

				if (MTH_M_bLess(pG->Position, MTH_M_xLongToReal(100)))
				{
					GLI_vDraw2DSpriteWithPercent(	p_stVpt,
										pG->Coords[0],
										pG->Coords[1],
										pG->Coords[2],
										position,
										pG->EmptyMaterial);
				}
			}
#ifdef RAYMAN2_WIDESCREEN
			GLI_g_eSafeAreaAnchor = GLI_C_eSafeAreaCentre;
#endif /* RAYMAN2_WIDESCREEN */
		}
	}

	M_vSetZValueForSprites( MTH_M_xConstFloatToReal(0.998f));

	AGO_vDisplayIcones(p_stVpt);

	if (MTH_M_bGreater(AGO_g_xLogoTransparency, MTH_M_xConstFloatToReal(0.01f)))
	{
		M_vSetZValueForSprites( MTH_M_xConstFloatToReal(0.999f ));
		AGO_vDisplayLogo(p_stVpt);
	}

	M_vSetZValueForSprites( MTH_C_ONE );

	JFFTXT_vAffiche(p_stVpt);
}

void __cdecl JFFTXT_vInit(void)
{
    int i;
    for (i = 0; i < MAX_JFFTXT; i++)
    {
        AGO_g_JFFTXT[i].pString          = NULL;
        AGO_g_JFFTXT[i].ucTransparency   = 0;
        AGO_g_JFFTXT[i].bFrozenDisplay   = 0;
        AGO_g_JFFTXT[i].bWaveEffect      = 0;
        AGO_g_JFFTXT[i].bOther           = 0;
        AGO_g_JFFTXT[i].xEffectParameter = 0;
    }
}

void __cdecl JFFTXT_vAddText(int StringNumber, MTH3D_tdstVector *p_stPosition, unsigned char *pszString, MTH_tdxReal xParameter)
{
    AGO_JFFTXT *p;

    if (StringNumber < MAX_JFFTXT)
    {
        p = &(AGO_g_JFFTXT[StringNumber]);
        p->pString = (char *)pszString;
        p->ucTransparency = (unsigned char)xParameter;
        p->bFrozenDisplay = 0;
        MTH3D_M_vCopyVector(&p->vPos, p_stPosition);
        p->bWaveEffect = 0;
        p->bOther = 0;

    }
}

void __cdecl JFFTXT_vExtendText(int StringNumber, int ID, MTH_tdxReal xParameter)
{
    AGO_JFFTXT *p;

    if (StringNumber < MAX_JFFTXT)
    {
        p = &(AGO_g_JFFTXT[StringNumber]);

        switch(ID)
        {
        case 0:
            p->ucTransparency = (unsigned char)xParameter;
            break;
        case 1:

            p->bWaveEffect = ((unsigned char)MTH_M_xRealToLong(xParameter) == 0) ? (unsigned char)0 : (unsigned char)1;
            break;
        case 2:
            p->bOther = JFFTXT_FADEIN;
            if (MTH_M_xRealToLong(p->ucTransparency) == 0)
                p->ucTransparency = (unsigned char)MTH_C_ONE;
            break;
        case 3:
            p->bOther = JFFTXT_FADEOUT;
            break;
        case 4:
            p->vPos.xZ = xParameter;
            break;
        case 5:
            if (MTH_M_xRealToLong(xParameter) == 0)
            {
                p->bOther &= ~JFFTXT_SELECTED;
            }
            else
            {
                p->bOther |= JFFTXT_SELECTED;
                p->xEffectParameter = MTH_M_xRealToLong(xParameter);
            }
            break;
        case 6:
            /* 0x465B37 */
            if (xParameter == MTH_C_ONE)
                p->bOther |= JFFTXT_AUTOFRAME;
            else
                p->bOther &= ~JFFTXT_AUTOFRAME;
            break;
        case 7:
            {
                switch (MTH_M_xRealToLong(xParameter))
                {
                case 0:
                    p->bOther &= ~JFFTXT_FORCED_COLOR;
                    p->ucForcedColor = 0;
                    break;
                case 1:
                    p->bOther |= JFFTXT_FORCED_COLOR;
                    p->ucForcedColor = 1;
                    break;
                case 2:
                    p->bOther |= JFFTXT_FORCED_COLOR;
                    p->ucForcedColor = 2;
                    break;
                case 3:
                    p->bOther |= JFFTXT_FORCED_COLOR;
                    p->ucForcedColor = 3;
                    break;
                }
            }
            break;
        }
    }
}

void __cdecl JFFTXT_vModifyCaracter(int StringNumber, int Position, unsigned char newcar)
{
    AGO_JFFTXT *p;

    if (StringNumber < MAX_JFFTXT)
    {
        p = &(AGO_g_JFFTXT[StringNumber]);

        if (p->pString != NULL)
        {
            p->pString[Position] = newcar;
        }
    }
}

void __cdecl JFFTXT_vAffiche(GLD_tdstViewportAttributes *p_stVpt)
{
    AGO_JFFTXT *p;
    int i;

    for (i = 0; i < MAX_JFFTXT; i++)
    {
        p = &(AGO_g_JFFTXT[i]);

        if ((p->ucTransparency != 0) && (p->pString != NULL))
        {
            if ((i < 15) || (!GAM_g_bEngineFrozen))
            {
                if (p->bOther & JFFTXT_FADEIN)
                {
                    long trsp;
                    trsp = MTH_M_xRealToLong(MTH_M_xSub(MTH_M_xLongToReal(p->ucTransparency), MTH_M_xMul(g_fTimeDifference, MTH_M_xLongToReal(-200))));
                    if (trsp >= 255)
                    {
                        trsp = 255;
                        p->bOther &= ~JFFTXT_FADEIN;
                    }
                    p->ucTransparency = (unsigned char)trsp;
                }
                else if (p->bOther & JFFTXT_FADEOUT)
                {
                    long trsp;
                    trsp = MTH_M_xRealToLong(MTH_M_xSub(MTH_M_xLongToReal(p->ucTransparency), MTH_M_xMul(g_fTimeDifference, MTH_M_xLongToReal(200))));
                    if (trsp <= 0)
                    {
                        trsp = 0;
                        p->bOther &= ~JFFTXT_FADEOUT;
                    }
                    p->ucTransparency = (unsigned char)trsp;
                }

#ifdef RAYMAN2_WIDESCREEN
                /* HUD (engine not frozen): the string's group may go to a screen edge */
                GLI_fn_vSetSafeAreaAnchorOfBox(AGO_M_lSafeAreaKeyText(i));
#endif /* RAYMAN2_WIDESCREEN */
                if (p->bOther & JFFTXT_AUTOFRAME)
                {
                    MTH3D_tdstVector x1, x2;

                    JFFTXT_vGetStringExtents(p, &x1, &x2);

                    GLI_vDisplayFrame(&x1, &x2,
                        MTH_M_xLongToReal(MTH_M_xRealToLong(MTH_M_xMul(MTH_M_xLongToReal(p->ucTransparency), MTH_M_xConstFloatToReal(0.7f)))),
                        p_stVpt);
                }
                JFFTXT_vDrawString(p_stVpt, p);
#ifdef RAYMAN2_WIDESCREEN
                GLI_g_eSafeAreaAnchor = GLI_C_eSafeAreaCentre;
#endif /* RAYMAN2_WIDESCREEN */
            }
        }
    }
    g_GLI_bForceAAAColor = 0;
}

unsigned int __cdecl JFFTXT_toupper(unsigned int c)
{
    if ((c >= 'a') && (c <= 'z'))
    {
        c = c - 'a' + 'A';
    }
    return c;
}

int __cdecl JFFTXT_iGetStringLength(unsigned char *pt, int dx)
{
    int i = 0;
    int Length = 0;
    unsigned char c;

    c = pt[i];

    while (c != '\0')
    {
        if (c == '/')
        {
            c = JFFTXT_toupper(pt[++i]);
            if (c == 'L')
                return Length;

            while (c != ':')
            {
                c = pt[++i];
            }
        }
        else
        {
            if (c == 32)
            {
                Length += MTH_M_xRealToLong(MTH_M_xMul(MTH_M_xLongToReal(dx), MTH_M_xConstFloatToReal(0.6f)));
            }
            else
            {
                Length += dx;
            }
        }
        c = pt[++i];
    }

    return (Length);
}

void __cdecl JFFTXT_GetSizeValues(MTH_tdxReal size, int *dx, int *dy, int *cx, int *cy)
{
    size = MTH_M_xSub(size, MTH_M_xLongToReal(15));
    *cy = MTH_M_xRealToLong(MTH_M_xSub(MTH_M_xLongToReal(38), MTH_M_xMul(size, MTH_M_xConstFloatToReal(-2.5f))));
    size = MTH_M_xMul(size, MTH_C_2);
    *dx = MTH_M_xRealToLong(MTH_M_xAdd(size, MTH_M_xLongToReal(32)));
    *cx = MTH_M_xRealToLong(MTH_M_xAdd(size, MTH_M_xLongToReal(32)));
    *dy = MTH_M_xRealToLong(MTH_M_xSub(MTH_M_xLongToReal(46), MTH_M_xMul(size, MTH_M_xConstFloatToReal(-2.0f))));
}

void __cdecl JFFTXT_vGetStringExtents(AGO_JFFTXT *p, MTH3D_tdstVector *x1, MTH3D_tdstVector *x2)
{
    int i = 0;
    unsigned char *pt;
    unsigned char c;
    MTH_tdxReal x, y;
    int dx, dy;
    int cx, cy;
    int bCentering = 0;

    pt = (unsigned char *)p->pString;

    x = p->vPos.xX;
    y = p->vPos.xY;

    /* 0x465E54 */
    x2->xX = x1->xX = x;
    x2->xY = x1->xY = y;

    JFFTXT_GetSizeValues(p->vPos.xZ, &dx, &dy, &cx, &cy);

    c = JFFTXT_toupper(pt[i]);

    while (c != '\0')
    {
        if (c == '/')
        {
            c = JFFTXT_toupper(pt[++i]);
            if (c == '\0')
                return;

            if (c == 'L')
            {
                c = pt[++i];
                if (c == '\0')
                    return;
                if (c == ':')
                {
                    if (bCentering)
                        x = MTH_M_xLongToReal((1000 - JFFTXT_iGetStringLength(&pt[i+1], dx)) >> 1);
                    else
                        x = p->vPos.xX;

                    if (MTH_M_bLess(x, x1->xX))
                        x1->xX = x;
                    y = MTH_M_xAdd(y, MTH_M_xLongToReal(dy));
                    if (MTH_M_bGreater(y, x2->xY))
                        x2->xY = y;
                }
                else
                    return;
            }
            else if (c == 'O')
            {
                c = pt[++i];
                if (c == '\0')
                    return;

                while (c != ':')
                {
                    c = pt[++i];
                    if (c == '\0')
                        return;
                }
            }
            else if (c == 'C')
            {
                c = pt[++i];
                if (c == '\0')
                    return;
                if (c == ':')
                {
                    bCentering ^= 1;
                    if (bCentering)
                    {
                        x = MTH_M_xLongToReal((1000-JFFTXT_iGetStringLength(&pt[i+1], dx))>>1);
                        if (MTH_M_bLess(x, x1->xX))
                            x1->xX = x;
                        if (MTH_M_bGreater(x, x2->xX))
                            x2->xX = x;
                    }
                }
                else
                    return;
            }
        }
        else if (c == 32)
        {
            /* 0x466000 */
            x = MTH_M_xSub(x, MTH_M_xLongToReal(MTH_M_xRealToLong(MTH_M_xMul(MTH_M_xLongToReal(dx), MTH_M_xConstFloatToReal(-0.6f)))));
        }
        else
        {
            x = MTH_M_xAdd(x, MTH_M_xLongToReal(dx));
        }

        if (MTH_M_bGreater(x, x2->xX))
            x2->xX = x;

        c = JFFTXT_toupper(pt[++i]);
    }

    x1->xX = MTH_M_xMul(MTH_M_xSub(x1->xX, MTH_M_xLongToReal(10)), MTH_M_xConstFloatToReal(0.1f));
    x1->xY = MTH_M_xMul(MTH_M_xSub(x1->xY, MTH_M_xLongToReal(10)), MTH_M_xConstFloatToReal(0.1f));
    x2->xX = MTH_M_xMul(MTH_M_xAdd(x2->xX, MTH_M_xLongToReal(10)), MTH_M_xConstFloatToReal(0.1f));
    /* 0x466088 */
    x2->xY = MTH_M_xMul(MTH_M_xAdd(MTH_M_xAdd(MTH_M_xLongToReal(dy), x2->xY), MTH_M_xLongToReal(10)), MTH_M_xConstFloatToReal(0.1f));
}

#define BLUE_R 110
#define BLUE_G 190
#define BLUE_B 255

#define RED_R  250
#define RED_G	70
#define RED_B	70

#define YELLOW_R 255
#define YELLOW_G 255
#define YELLOW_B 120

void __cdecl JFFTXT_vDrawString(GLD_tdstViewportAttributes *p_stVpt, AGO_JFFTXT *p)
{
    int i = 0;
    unsigned char *pt;
    unsigned int c;
    MTH_tdxReal x, y;
    int dx, dy;
    int cx, cy;
    void *hVisualMaterial;
    unsigned int CurrentOffset = 0;
    int bCentering = 0;
    MTH_tdxReal Waveeffect = MTH_C_ZERO;
    int RealChar = 1;

    g_GLI_bForceAAAColor = 1;

    pt = p->pString;

    if (p->bOther & JFFTXT_FORCED_COLOR)
    {
        switch (p->ucForcedColor)
        {
        case 1:
            g_GLI_ForcedAAAColor[0] = BLUE_R;
            g_GLI_ForcedAAAColor[1] = BLUE_G;
            g_GLI_ForcedAAAColor[2] = BLUE_B;
            break;
        case 2:
            g_GLI_ForcedAAAColor[0] = RED_R;
            g_GLI_ForcedAAAColor[1] = RED_G;
            g_GLI_ForcedAAAColor[2] = RED_B;
            break;
        case 3:
            g_GLI_ForcedAAAColor[0] = YELLOW_R;
            g_GLI_ForcedAAAColor[1] = YELLOW_G;
            g_GLI_ForcedAAAColor[2] = YELLOW_B;
            break;
        }
    }
    else
    {
        g_GLI_ForcedAAAColor[0] = BLUE_R;
        g_GLI_ForcedAAAColor[1] = BLUE_G;
        g_GLI_ForcedAAAColor[2] = BLUE_B;
    }

    if (p->bWaveEffect)
    {
        Waveeffect = MTH_M_xMul(MTH_M_xLongToReal(7), MTH_M_xSin(MTH_M_xMul(g_ffFrameTime, MTH_M_xLongToReal(5))));
    }

    x = p->vPos.xX;
    y = p->vPos.xY;

    JFFTXT_GetSizeValues(p->vPos.xZ, &dx, &dy, &cx, &cy);

    GLI_vSetGlobalAlpha(p->ucTransparency);

    c = JFFTXT_toupper(pt[i]);

    while (c != '\0')
    {
        if (c == '/')
        {
            c = JFFTXT_toupper(pt[++i]);
            if (c == '\0')
                return;

            if (c == 'L')
            {
                c = pt[++i];
                if (c == '\0')
                    return;
                if (c == ':')
                {
                    if (bCentering)
                        x = MTH_M_xLongToReal((1000 - JFFTXT_iGetStringLength(&pt[i + 1], dx)) >> 1);
                    else
                        x = p->vPos.xX;
                    y = MTH_M_xAdd(y, MTH_M_xLongToReal(dy));
                }
                else
                    return;
            }
            else if (c == 'O')
            {
                CurrentOffset = 0;

                c = pt[++i];
                if (c == '\0')
                    return;

                while (c != ':')
                {
                    CurrentOffset *= 10;
                    CurrentOffset += c - '0';
                    c = pt[++i];
                    if (c == '\0')
                        return;
                }

                if ((CurrentOffset == 0) || (CurrentOffset == 600))
                {
                    g_GLI_ForcedAAAColor[0] = BLUE_R;
                    g_GLI_ForcedAAAColor[1] = BLUE_G;
                    g_GLI_ForcedAAAColor[2] = BLUE_B;
                }
                else if (CurrentOffset == 200)
                {
                    g_GLI_ForcedAAAColor[0] = RED_R;
                    g_GLI_ForcedAAAColor[1] = RED_G;
                    g_GLI_ForcedAAAColor[2] = RED_B;
                }
                else if (CurrentOffset == 400)
                {
                    g_GLI_ForcedAAAColor[0] = YELLOW_R;
                    g_GLI_ForcedAAAColor[1] = YELLOW_G;
                    g_GLI_ForcedAAAColor[2] = YELLOW_B;
                }
            }
            else if (c == 'C')
            {
                c = pt[++i];
                if (c == '\0')
                    return;
                if (c == ':')
                {
                    bCentering ^= 1;
                    if (bCentering)
                        x = MTH_M_xLongToReal((1000 - JFFTXT_iGetStringLength(&pt[i + 1], dx)) >> 1);
                }
                else
                    return;
            }
        }
        else if (c == 32)
        {

            x = MTH_M_xSub(x, MTH_M_xLongToReal(MTH_M_xRealToLong(MTH_M_xMul(MTH_M_xLongToReal(dx), MTH_M_xConstFloatToReal(-0.6f)))));
            RealChar++;
        }
        else
        {
            unsigned int c2;
            MTH_tdxReal ftempy;

            c2 = (unsigned int)(c);
            if (c > 160)
                c2 -= 32;
            c2 -= 32;

            hVisualMaterial = GLI_pGetVisualMaterialForLetter(c2 + CurrentOffset);

            if (hVisualMaterial != NULL)
            {
                if (CurrentOffset >= 800)
                    g_GLI_bForceAAAColor = 0;

                if (p->bOther & JFFTXT_SELECTED)
                {
                    if (RealChar == p->xEffectParameter)
                    {
                        GLI_vSetGlobalAlpha(p->ucTransparency >> 1);

                        Waveeffect = MTH_M_xMul(MTH_M_xLongToReal(7), MTH_M_xSin(MTH_M_xMul(g_ffFrameTime, MTH_M_xLongToReal(5))));
                    }
                    else
                    {
                        GLI_vSetGlobalAlpha(p->ucTransparency);
                        Waveeffect = MTH_C_ZERO;
                    }
                }

                ftempy = y;

                if (c == '.')
                {
                    ftempy += MTH_M_xLongToReal(cy >> 2);
                }
                else if (c == ',')
                {
                    ftempy += MTH_M_xLongToReal(cy >> 1);
                }
                else if (c == '\'')
                {
                    ftempy -= MTH_M_xLongToReal(cy >> 2);
                }

                GLI_vDraw2DSpriteWithPercent(p_stVpt,
                    MTH_M_xMul(x, MTH_M_xConstFloatToReal(0.1f)),
                    MTH_M_xMul(MTH_M_xSub(ftempy, Waveeffect), MTH_M_xConstFloatToReal(0.1f)),
                    MTH_M_xMul(MTH_M_xAdd(x, MTH_M_xLongToReal(cx)), MTH_M_xConstFloatToReal(0.1f)),
                    MTH_M_xMul(MTH_M_xAdd(MTH_M_xAdd(ftempy, MTH_M_xLongToReal(cy)), Waveeffect), MTH_M_xConstFloatToReal(0.1f)),
                    hVisualMaterial);

                g_GLI_bForceAAAColor = 1;
            }

            x = MTH_M_xAdd(x, MTH_M_xLongToReal(dx));
            RealChar++;
        }
        c = JFFTXT_toupper(pt[++i]);
    }
}
#ifdef RAYMAN2_WIDESCREEN
/*
 ----------------------------------------------------------------------------------------
  Description   : Edge anchors of this frame's HUD (wide display modes): the boxes of
                  the gauges, icons and strings drawn while the engine is not frozen
                  (the original's own test for the in-game HUD) are grouped where they
                  touch, so an icon and its counter go to a screen edge together
 ----------------------------------------------------------------------------------------
 */
static void fn_vComputeSafeAreaAnchors(void)
{
    MTH3D_tdstVector stMin, stMax;
    int i;

    GLI_fn_vResetSafeAreaBoxes();
    if (GAM_g_bEngineFrozen)
        return;

    for (i = 0; i < MAX_GAUGES; i++)
        if (AGO_g_TheGauges[i].Transparency > 0)
            GLI_fn_vAddSafeAreaBox(AGO_M_lSafeAreaKeyGauge(i),
                                   AGO_g_TheGauges[i].Coords[0], AGO_g_TheGauges[i].Coords[1],
                                   AGO_g_TheGauges[i].Coords[2], AGO_g_TheGauges[i].Coords[3]);
    for (i = 0; i < MAX_ICONES; i++)
        if (AGO_g_TheIcones[i].Transparency > 0)
            GLI_fn_vAddSafeAreaBox(AGO_M_lSafeAreaKeyIcone(i),
                                   AGO_g_TheIcones[i].Coords[0], AGO_g_TheIcones[i].Coords[1],
                                   AGO_g_TheIcones[i].Coords[2], AGO_g_TheIcones[i].Coords[3]);
    for (i = 0; i < MAX_JFFTXT; i++)
        if ((AGO_g_JFFTXT[i].ucTransparency != 0) && (AGO_g_JFFTXT[i].pString != NULL))
        {
            JFFTXT_vGetStringExtents(&AGO_g_JFFTXT[i], &stMin, &stMax);
            GLI_fn_vAddSafeAreaBox(AGO_M_lSafeAreaKeyText(i), stMin.xX, stMin.xY, stMax.xX, stMax.xY);
        }

    GLI_fn_vComputeSafeAreaAnchors(MTH_M_xConstFloatToReal(100.0f));
}
#endif /* RAYMAN2_WIDESCREEN */

/* 0x00466520 */
void AGO_vTrianglesInit(void)
{
    AGO_g_NbAGO_Triangles = 0;
}

void AGO_vCreateTriangle(float c1[3], float c2[3], float c3[3], void *VisualMat,
                         float U1, float V1, float U2, float V2, float U3, float V3,
                         float DelayTime, unsigned long Parameter)
{
    AGO_Triangles *p;
    int            i;

    if (AGO_g_NbAGO_Triangles == AGO_MAX_TRIANGLES)
    {
        unsigned long Least = AGO_g_pAGO_Triangles[0].CreationTime;
        int           LeastIndex = 0;
        for (i = 0; i < AGO_MAX_TRIANGLES; i++)
            if (AGO_g_pAGO_Triangles[i].CreationTime < Least)
            {
                Least = AGO_g_pAGO_Triangles[i].CreationTime;
                LeastIndex = i;
            }
        p = &AGO_g_pAGO_Triangles[LeastIndex];
    }
    else
    {
        p = &AGO_g_pAGO_Triangles[AGO_g_NbAGO_Triangles++];
    }

    p->CreationTime = AGO_g_NbEngineFramesSinceStart;
    for (i = 0; i < 3; i++)
    {
        p->c[0][i] = c1[i];
        p->c[1][i] = c2[i];
        p->c[2][i] = c3[i];
    }
    p->uv[0][0] = U1; p->uv[0][1] = V1;
    p->uv[1][0] = U2; p->uv[1][1] = V2;
    p->uv[2][0] = U3; p->uv[2][1] = V3;
    p->fTransparency  = 255.0f;
    p->VisualMaterial = VisualMat;
    p->DelayTime      = (unsigned long)DelayTime;
    p->type           = 0;
    if (Parameter & 0x02)
        p->type |= AGO_TRI_FADE;
}

void AGO_vDisplayTriangles(GLD_tdstViewportAttributes *p_stVpt)
{
    AGO_Triangles *p;
    unsigned long  i;

    AGO_g_NbEngineFramesSinceStart++;

    for (i = 0; i < AGO_g_NbAGO_Triangles; i++)
    {
        p = &AGO_g_pAGO_Triangles[i];

        if (p->type & AGO_TRI_FADE)
        {
            p->fTransparency=255.0f-255.0f*((float)(AGO_g_NbEngineFramesSinceStart-p->CreationTime-1))/((float)(p->DelayTime));
        }

        GLI_vSetGlobalAlpha(p->fTransparency);

        GLI_vDisplayWorldTriangle(
            p_stVpt,
            p->c,
            p->uv,
            p->VisualMaterial);

        if (AGO_g_NbEngineFramesSinceStart-p->CreationTime>=p->DelayTime)
        {
            p->type|=0x80000000;
        }
    }

    i = 0;
    while (i < AGO_g_NbAGO_Triangles)
    {
        p = &AGO_g_pAGO_Triangles[i];
        if (p->type & 0x80000000)
        {
            unsigned long j;
            for (j = i + 1; j < AGO_g_NbAGO_Triangles; j++)
                AGO_g_pAGO_Triangles[j - 1] = AGO_g_pAGO_Triangles[j];
            AGO_g_NbAGO_Triangles--;
        }
        else
        {
            i++;
        }
    }
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
/*
 ----------------------------------------------------------------------------------------
  Description   : The display half of AGO_vProcessAllParts, for a draw without a logic
                  step: each part is drawn from a copy (AGO_vDisplayPart writes the part:
                  its rotation offset added and taken back, a culled part marked to die),
                  the triangles with the transparency their last step gave them.
 ----------------------------------------------------------------------------------------
 */
static void AGO_vRedisplayAllParts(GLD_tdstViewportAttributes *p_stVpt)
{
    AGO_Part       stPart;
    AGO_Triangles *p;
    unsigned long  i;
    float          fAlphaTemp;

    if (AGO_g_ulNumberOfAgos != 0)
    {
        fAlphaTemp = GLI_vGetGlobalAlpha();
        for (i = 0; i < AGO_g_ulNumberOfAgos; i++)
        {
            stPart = AGO_g_AGO[i];
            AGO_vDisplayPart(i, p_stVpt);
            AGO_g_AGO[i] = stPart;
        }
    }

    for (i = 0; i < AGO_g_NbAGO_Triangles; i++)
    {
        p = &AGO_g_pAGO_Triangles[i];
        GLI_vSetGlobalAlpha(p->fTransparency);
        GLI_vDisplayWorldTriangle(p_stVpt, p->c, p->uv, p->VisualMaterial);
    }

    if (AGO_g_ulNumberOfAgos != 0)
        GLI_vSetGlobalAlpha(fAlphaTemp);
}
#endif /* RAYMAN2_HIGH_FRAMERATE */
