#include "POS/POS_types.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/light.h"

#define GLI_PC_M_ulBits(f)        (MTH_M_ulInterpretFloatAsLong(f))
#define GLI_PC_ulFloatBit22       0x400000ul
#define GLI_PC_ulByteMask         0xfful

void __cdecl GLI_vSerialComputeVertexColorIndexedNoAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount, short *psIdx)
{
    short        *psEnd;
    float         fBaseR;
    float         fBaseG;
    float         fBaseB;
    float         fBaseA;
    unsigned long ulAlpha;
    int           iOff;
    float         fR;
    float         fG;
    float         fB;
    unsigned long ulR;
    unsigned long ulG;
    unsigned long ulB;

    psEnd  = psIdx + sCount;
    fBaseR = p_stThis->GLI_stColorsAdd.xR - -24576.0f;
    fBaseG = p_stThis->GLI_stColorsAdd.xG - -24576.0f;
    fBaseB = p_stThis->GLI_stColorsAdd.xB - -24576.0f;
    fBaseA = p_stThis->GLI_stColorsAdd.xA - -24576.0f;
    if ((GLI_PC_M_ulBits(fBaseA) & GLI_PC_ulFloatBit22) == 0ul) {
        ulAlpha = 0ul;
    }
    else {
        if (((GLI_PC_M_ulBits(fBaseA) >> 8) & GLI_PC_ulByteMask) == 0ul) {
            ulAlpha = GLI_PC_M_ulBits(fBaseA) & GLI_PC_ulByteMask;
        }
        else {
            ulAlpha = GLI_PC_ulByteMask;
        }
    }

    for (; psIdx < psEnd; psIdx++) {
        iOff = *psIdx;
        fR = p_stThis->GLI_aDEF_stColorsRLID[iOff].xR * p_stThis->GLI_stColorsMul.xR + fBaseR;
        fG = p_stThis->GLI_aDEF_stColorsRLID[iOff].xG * p_stThis->GLI_stColorsMul.xG + fBaseG;
        fB = p_stThis->GLI_aDEF_stColorsRLID[iOff].xB * p_stThis->GLI_stColorsMul.xB + fBaseB;

        if ((GLI_PC_M_ulBits(fB) & GLI_PC_ulFloatBit22) == 0ul) {
            ulB = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fB) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulB = GLI_PC_M_ulBits(fB) & GLI_PC_ulByteMask;
            }
            else {
                ulB = GLI_PC_ulByteMask;
            }
        }
        if ((GLI_PC_M_ulBits(fR) & GLI_PC_ulFloatBit22) == 0ul) {
            ulR = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fR) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulR = (GLI_PC_M_ulBits(fR) & GLI_PC_ulByteMask) << 16;
            }
            else {
                ulR = (GLI_PC_ulByteMask << 16);
            }
        }
        if ((GLI_PC_M_ulBits(fG) & GLI_PC_ulFloatBit22) == 0ul) {
            ulG = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fG) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulG = (GLI_PC_M_ulBits(fG) & GLI_PC_ulByteMask) << 8;
            }
            else {
                ulG = (GLI_PC_ulByteMask << 8);
            }
        }
        p_stThis->GLI_ScreenPoint[iOff].ulPackedColor = (ulAlpha << 24) | ulB | ulG | ulR;
    }
}

void __cdecl GLI_vSerialComputeVertexColor2NoAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount)
{
    float         fBaseR;
    float         fBaseG;
    float         fBaseB;
    float         fBaseA;
    unsigned long ulAlpha;
    float         fR;
    float         fG;
    float         fB;
    unsigned long ulR;
    unsigned long ulG;
    unsigned long ulB;
    GEO_tdstColor *p_stCol;
    GLI_tdstAligned2DVector *p_stOut;
    short         sLeft;

    fBaseR = p_stThis->GLI_stColorsAdd.xR - -24576.0f;
    fBaseG = p_stThis->GLI_stColorsAdd.xG - -24576.0f;
    fBaseB = p_stThis->GLI_stColorsAdd.xB - -24576.0f;
    fBaseA = p_stThis->GLI_stColorsAdd.xA - -24576.0f;
    if ((GLI_PC_M_ulBits(fBaseA) & GLI_PC_ulFloatBit22) == 0ul) {
        ulAlpha = 0ul;
    }
    else {
        if (((GLI_PC_M_ulBits(fBaseA) >> 8) & GLI_PC_ulByteMask) == 0ul) {
            ulAlpha = GLI_PC_M_ulBits(fBaseA) & GLI_PC_ulByteMask;
        }
        else {
            ulAlpha = GLI_PC_ulByteMask;
        }
    }

    p_stCol = p_stThis->GLI_aDEF_stColorsRLID;
    p_stOut = p_stThis->GLI_ScreenPoint;
    sLeft = sCount;
    while (sLeft != 0) {
        fR = p_stCol->xR * p_stThis->GLI_stColorsMul.xR + fBaseR;
        fG = p_stCol->xG * p_stThis->GLI_stColorsMul.xG + fBaseG;
        fB = p_stCol->xB * p_stThis->GLI_stColorsMul.xB + fBaseB;

        if ((GLI_PC_M_ulBits(fB) & GLI_PC_ulFloatBit22) == 0ul) {
            ulB = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fB) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulB = GLI_PC_M_ulBits(fB) & GLI_PC_ulByteMask;
            }
            else {
                ulB = GLI_PC_ulByteMask;
            }
        }
        if ((GLI_PC_M_ulBits(fR) & GLI_PC_ulFloatBit22) == 0ul) {
            ulR = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fR) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulR = (GLI_PC_M_ulBits(fR) & GLI_PC_ulByteMask) << 16;
            }
            else {
                ulR = (GLI_PC_ulByteMask << 16);
            }
        }
        if ((GLI_PC_M_ulBits(fG) & GLI_PC_ulFloatBit22) == 0ul) {
            ulG = 0ul;
        }
        else {
            if (((GLI_PC_M_ulBits(fG) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulG = (GLI_PC_M_ulBits(fG) & GLI_PC_ulByteMask) << 8;
            }
            else {
                ulG = (GLI_PC_ulByteMask << 8);
            }
        }
        p_stOut->ulPackedColor = (ulAlpha << 24) | ulB | ulG | ulR;

        p_stCol++;
        p_stOut++;
        sLeft--;
    }
}

void __cdecl GLI_vSerialComputeVertexColorIndexedAlpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount, short *psIdx)
{
    float         fBaseR;
    float         fBaseG;
    float         fBaseB;
    float         fBaseA;
    int           iOff;
    short         sLeft;
    unsigned long ulOut;
    float         fR;
    float         fG;
    float         fB;
    float         fA;

    fBaseR = p_stThis->GLI_stColorsAdd.xR - -24576.0f;
    fBaseG = p_stThis->GLI_stColorsAdd.xG - -24576.0f;
    fBaseB = p_stThis->GLI_stColorsAdd.xB - -24576.0f;
    fBaseA = p_stThis->GLI_stColorsAdd.xA - -24576.0f;

    sLeft = sCount;
    while (sLeft != 0) {
        iOff = *psIdx;
        fR = p_stThis->GLI_aDEF_stColorsRLID[iOff].xR * p_stThis->GLI_stColorsMul.xR + fBaseR;
        fG = p_stThis->GLI_aDEF_stColorsRLID[iOff].xG * p_stThis->GLI_stColorsMul.xG + fBaseG;
        fB = p_stThis->GLI_aDEF_stColorsRLID[iOff].xB * p_stThis->GLI_stColorsMul.xB + fBaseB;
        fA = p_stThis->GLI_aDEF_stColorsRLID[iOff].xA * p_stThis->GLI_stColorsMul.xA + fBaseA;

        ulOut = 0ul;
        if ((GLI_PC_M_ulBits(fB) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fB) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulOut = GLI_PC_M_ulBits(fB) & GLI_PC_ulByteMask;
            }
            else {
                ulOut = GLI_PC_ulByteMask;
            }
        }
        if ((GLI_PC_M_ulBits(fR) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fR) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulOut = ulOut | ((GLI_PC_M_ulBits(fR) & GLI_PC_ulByteMask) << 16);
            }
            else {
                ulOut = ulOut | (GLI_PC_ulByteMask << 16);
            }
        }
        if ((GLI_PC_M_ulBits(fG) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fG) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulOut = ulOut | ((GLI_PC_M_ulBits(fG) & GLI_PC_ulByteMask) << 8);
            }
            else {
                ulOut = ulOut | (GLI_PC_ulByteMask << 8);
            }
        }
        if ((GLI_PC_M_ulBits(fA) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fA) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                ulOut = ulOut | (GLI_PC_M_ulBits(fA) << 24);
            }
            else {
                ulOut = ulOut | (GLI_PC_ulByteMask << 24);
            }
        }
        p_stThis->GLI_ScreenPoint[iOff].ulPackedColor = ulOut;
        psIdx++;
        sLeft--;
    }
}

void __cdecl GLI_vSerialComputeVertexColor2Alpha(GLI_tdstInternalGlobalValuesFor3dEngine *p_stThis, short sCount)
{
    float         fBaseR;
    float         fBaseG;
    float         fBaseB;
    float         fBaseA;
    GEO_tdstColor *p_stCol;
    GLI_tdstAligned2DVector *p_stOut;
    short         sLeft;
    float         fR;
    float         fG;
    float         fB;
    float         fA;

    fBaseR = p_stThis->GLI_stColorsAdd.xR - -24576.0f;
    fBaseG = p_stThis->GLI_stColorsAdd.xG - -24576.0f;
    fBaseB = p_stThis->GLI_stColorsAdd.xB - -24576.0f;
    fBaseA = p_stThis->GLI_stColorsAdd.xA - -24576.0f;

    p_stOut = p_stThis->GLI_ScreenPoint;
    p_stCol = p_stThis->GLI_aDEF_stColorsRLID;
    sLeft = sCount;
    while (sLeft != 0) {
        p_stOut->ulPackedColor = 0;
        fR = p_stCol->xR * p_stThis->GLI_stColorsMul.xR + fBaseR;
        fG = p_stCol->xG * p_stThis->GLI_stColorsMul.xG + fBaseG;
        fB = p_stCol->xB * p_stThis->GLI_stColorsMul.xB + fBaseB;
        fA = p_stCol->xA * p_stThis->GLI_stColorsMul.xA + fBaseA;

        if ((GLI_PC_M_ulBits(fB) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fB) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | (GLI_PC_M_ulBits(fB) & GLI_PC_ulByteMask);
            }
            else {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | GLI_PC_ulByteMask;
            }
        }
        if ((GLI_PC_M_ulBits(fR) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fR) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | ((GLI_PC_M_ulBits(fR) & GLI_PC_ulByteMask) << 16);
            }
            else {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | (GLI_PC_ulByteMask << 16);
            }
        }
        if ((GLI_PC_M_ulBits(fG) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fG) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | ((GLI_PC_M_ulBits(fG) & GLI_PC_ulByteMask) << 8);
            }
            else {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | (GLI_PC_ulByteMask << 8);
            }
        }
        if ((GLI_PC_M_ulBits(fA) & GLI_PC_ulFloatBit22) != 0ul) {
            if (((GLI_PC_M_ulBits(fA) >> 8) & GLI_PC_ulByteMask) == 0ul) {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | (GLI_PC_M_ulBits(fA) << 24);
            }
            else {
                p_stOut->ulPackedColor = p_stOut->ulPackedColor | (GLI_PC_ulByteMask << 24);
            }
        }
        p_stCol++;
        p_stOut++;
        sLeft--;
    }
}
