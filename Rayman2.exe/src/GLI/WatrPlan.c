#include "GLI/RasterDefaults.h"
#include "GLI/GLI_globals.h"

#include <math.h>

static float               GLI_pc_xCosPhaseCoef;
static const unsigned long GLI_pc_ulCosPhaseTimeScaleBits = 0x3C51B717u;
#define GLI_M_xCosPhaseCoef       GLI_pc_xCosPhaseCoef
#define GLI_M_xCosPhaseTimeScale  (*(const float *)&GLI_pc_ulCosPhaseTimeScaleBits)

float               GLI_RD_g_xMagic7244_storage;   /* 0x004A7244 */
static unsigned char GLI_RD_g_bCosTableInit_storage = 1;   /* 0x004A06FC */
static long          GLI_RD_g_l06ec_storage;              /* 0x004A06EC */
static long          GLI_RD_g_l06f0_storage;              /* 0x004A06F0 */
static long          GLI_RD_g_l06f4_storage;              /* 0x004A06F4 */
long                GLI_RD_g_l06f8_storage;        /* 0x004A06F8 */
#define GLI_RD_g_xMagic7244     GLI_RD_g_xMagic7244_storage
#define GLI_RD_g_bCosTableInit  GLI_RD_g_bCosTableInit_storage
#define GLI_RD_g_l06ec          GLI_RD_g_l06ec_storage
#define GLI_RD_g_l06f0          GLI_RD_g_l06f0_storage
#define GLI_RD_g_l06f4          GLI_RD_g_l06f4_storage
#define GLI_RD_g_l06f8          GLI_RD_g_l06f8_storage

extern long xSinusEffectDepthStart;     /* 0x0050401C */
#define GLI_RD_g_l401c xSinusEffectDepthStart
static long GLI_RD_g_l405c;   /* 0x0050405C */
static long GLI_RD_g_l4084;   /* 0x00504084 */

extern unsigned long GLI_pc_g_a3_xMirrorPlaneNormal[3];
extern unsigned long GLI_pc_g_xMirrorPlaneDistance;

void __cdecl GLI_vInitWaterplaneModule(void)
{

    GLI_RD_g_xMagic7244 = (float)(pow(2.0, 23.0) * 3.0);

    if (GLI_RD_g_bCosTableInit != 0) {
        static const unsigned __int64 kStepBits = ((unsigned __int64)0x3FB921FBUL << 32) | 0x60000000UL;
        const double kStep = *(const double *)&kStepBits;
        float *p_aTable = GLI_M_p2CosTable;
        int i;
        for (i = 0; i < 64; i++) {
            p_aTable[i] = (float)(2.0 * cos((double)i * kStep));
        }
    }
    GLI_RD_g_bCosTableInit = 0;

    GLI_M_WaterDepthColorFlags = 0;     /* 0x504080 */
    GLI_RD_g_l405c = 0;
    GLI_RD_g_l4084 = 0x20;
    GLI_M_pWaterDepthColorCoef[0] = 0xbf19999a;   /* 0x504070 */
    GLI_M_pWaterDepthColorCoef[1] = 0xbe99999a;   /* 0x504074 */
    GLI_M_pWaterDepthColorCoef[2] = 0xbecccccd;   /* 0x504078 */
    GLI_RD_g_l06ec = 0x3f333333;
    GLI_RD_g_l06f0 = 0x3fb33333;
    GLI_RD_g_l06f4 = 0xc0a00000;
    GLI_RD_g_l06f8 = 0x40e00000;
    GLI_pc_g_a3_xMirrorPlaneNormal[0] = 0;
    GLI_pc_g_a3_xMirrorPlaneNormal[2] = 0;
    GLI_pc_g_a3_xMirrorPlaneNormal[1] = 0x3f800000;
    GLI_pc_g_xMirrorPlaneDistance     = 0;
    GLI_M_stSinEffectAmp.xX = 1.0f;                   /* 0x5040D0 */
    *(long *)&GLI_M_stSinEffectAmp.xY = 0;            /* 0x5040D4 */
    *(long *)&GLI_M_stSinEffectAmp.xZ = 0;            /* 0x5040D8 */
    GLI_M_a3_lSinEffectFreq[0]  = 1;   /* 0x5042E0 */
    GLI_M_a3_lSinEffectFreq[1]  = 0;   /* 0x5042E4 */
    GLI_M_a3_lSinEffectFreq[2]  = 0;   /* 0x5042E8 */
    GLI_M_a3_lSinEffectBase[0] = 0;    /* 0x5042F0 */
    GLI_M_a3_lSinEffectBase[1] = 0;    /* 0x5042F4 */
    GLI_M_a3_lSinEffectBase[2] = 0;    /* 0x5042F8 */
    GLI_RD_g_l401c = 0x41200000;
    GLI_pc_g_cSinusEffectState = 0;
    g_cSinusEffectFlag = 0;   /* 0x00504088 */
}

/* 0x00423c00 */
void __cdecl GLI_fn_SinusEffect_vSetState(unsigned char v)
{
    GLI_pc_g_cSinusEffectState = v;
}

/* 0x00423c10 */
unsigned char __cdecl GLI_fn_SinusEffect_vGetState(void)
{
    return GLI_pc_g_cSinusEffectState;
}

/* 0x00423C20 */
void __cdecl GLI_fn_SinusEffect_vSetFlag(char _cFlag)
{
    g_cSinusEffectFlag = _cFlag;
}

/* 0x00423C30 */
char __cdecl GLI_fn_SinusEffect_vGetFlag(void)
{
    return g_cSinusEffectFlag;
}

/* 0x00423c40 */
char __cdecl GLI_fn_SinusEffect_cIsSecondViewportAffected(void)
{
    return (char)(g_cSinusEffectFlag & 0x01);
}

/* 0x00423C50 */
void __cdecl GLI_fn_SinusEffect_vSetFreq(long _lXFreq, long _lYFreq, long _lZFreq)
{
    GLI_M_a3_lSinEffectFreq[0] = _lXFreq;
    GLI_M_a3_lSinEffectFreq[1] = _lYFreq;
    GLI_M_a3_lSinEffectFreq[2] = _lZFreq;
}
#include "MTH/MTH3D.h"

/* 0x00423C70 */
void __cdecl GLI_fn_SinusEffect_vSetAmplitude(MTH3D_tdstVector *_p_stAmpVector)
{
    MTH3D_M_vCopyVector(&GLI_M_stSinEffectAmp, _p_stAmpVector);
}

void __cdecl GLI_vUpdateEffectData(unsigned long ulDeltaTime)
{

    MTH_tdxReal xFactor;
    float      *a3_xSinEffectBase = (float *)GLI_M_a3_lSinEffectBase;

    GLI_M_xCosPhaseCoef = xFactor = (float)ulDeltaTime * GLI_M_xCosPhaseTimeScale;
    a3_xSinEffectBase[0] += GLI_M_a3_lSinEffectFreq[0] * xFactor;
    a3_xSinEffectBase[1] += GLI_M_a3_lSinEffectFreq[1] * xFactor;
    a3_xSinEffectBase[2] += GLI_M_a3_lSinEffectFreq[2] * xFactor;
}

/* 0x00423E60 */
void __cdecl GLI_vSetSinusEffectOnRLIAmp(long xRed, long xGreen, long xBlue)
{
    GLI_M_a3_lSinRLIAmp[0] = xRed;
    GLI_M_a3_lSinRLIAmp[1] = xGreen;
    GLI_M_a3_lSinRLIAmp[2] = xBlue;
}

/* 0x00423E80 */
void __cdecl GLI_vSetSinusEffectOnRLIBase(long xRed, long xGreen, long xBlue)
{
    GLI_M_a3_lSinRLIBase[0] = xRed;
    GLI_M_a3_lSinRLIBase[1] = xGreen;
    GLI_M_a3_lSinRLIBase[2] = xBlue;
}

/* 0x00423EA0 */
void __cdecl GLI_vSetSinEffetBase(long xBase)
{
    GLI_M_lSinEffectBase = xBase;
}
extern long                a3_lSinEffectFreqSaved[3];
extern long                a3_xSinEffectBaseSaved[3];
extern MTH3D_tdstVector    stSinEffectAmpSaved;
extern MTH3D_tdstVector    stSinEffectVectorSaved;
extern MTH3D_tdstVector    stSinEffectVector;
extern long                xSinusEffectDepthStartSaved;
extern char                g_cSinusEffectStateSaved;
extern char                g_cSinusEffectFlagSaved;

/* 0x00423EB0 */
void __cdecl GLI_vSaveSinusContext(void)
{
    a3_lSinEffectFreqSaved[0] = GLI_M_a3_lSinEffectFreq[0];
    a3_lSinEffectFreqSaved[1] = GLI_M_a3_lSinEffectFreq[1];
    a3_lSinEffectFreqSaved[2] = GLI_M_a3_lSinEffectFreq[2];
    a3_xSinEffectBaseSaved[0] = GLI_M_a3_lSinEffectBase[0];
    a3_xSinEffectBaseSaved[1] = GLI_M_a3_lSinEffectBase[1];
    a3_xSinEffectBaseSaved[2] = GLI_M_a3_lSinEffectBase[2];
    stSinEffectAmpSaved = GLI_M_stSinEffectAmp;
    stSinEffectVectorSaved = stSinEffectVector;
    xSinusEffectDepthStartSaved = xSinusEffectDepthStart;
    g_cSinusEffectStateSaved = (char)GLI_pc_g_cSinusEffectState;
    g_cSinusEffectFlagSaved = g_cSinusEffectFlag;
}

/* 0x00423F60 */
void __cdecl GLI_vRestoreSinusContext(void)
{
    GLI_M_a3_lSinEffectFreq[0] = a3_lSinEffectFreqSaved[0];
    GLI_M_a3_lSinEffectFreq[1] = a3_lSinEffectFreqSaved[1];
    GLI_M_a3_lSinEffectFreq[2] = a3_lSinEffectFreqSaved[2];
    GLI_M_a3_lSinEffectBase[0] = a3_xSinEffectBaseSaved[0];
    GLI_M_a3_lSinEffectBase[1] = a3_xSinEffectBaseSaved[1];
    GLI_M_a3_lSinEffectBase[2] = a3_xSinEffectBaseSaved[2];
    GLI_M_stSinEffectAmp = stSinEffectAmpSaved;
    stSinEffectVector = stSinEffectVectorSaved;
    xSinusEffectDepthStart = xSinusEffectDepthStartSaved;
    GLI_pc_g_cSinusEffectState = (unsigned char)g_cSinusEffectStateSaved;
    g_cSinusEffectFlag = g_cSinusEffectFlagSaved;
}
