#include "GliVd1vf/GliVd1vf_State.h"

#define GLI_C_xInterpolationHigh 0.98f
#define GLI_C_xInterpolationLow  0.02f
#define GLI_C_xInterpolationBias (-49152.0f)

unsigned long GLI_InterpolatePackedColor(unsigned long ulColor1, unsigned long ulColor2, float xT)
{
    unsigned char ucBits;
    unsigned long ulColor, ulSum;

    if (xT >= GLI_C_xInterpolationHigh) return ulColor2;
    if (xT <= GLI_C_xInterpolationLow) return ulColor1;

    xT -= GLI_C_xInterpolationBias;
    ucBits = *(unsigned char *)&xT;

    ulColor = ulColor2;
    if ((ucBits & 0x80) == 0) ulColor = ulColor1;
    ulSum = (ulColor >> 1) & 0x7f7f7f7f;
    ulColor = ulColor2;
    if ((ucBits & 0x40) == 0) ulColor = ulColor1;
    ulSum += (ulColor >> 2) & 0x3f3f3f3f;
    ulColor = ulColor2;
    if ((ucBits & 0x20) == 0) ulColor = ulColor1;
    ulSum += (ulColor >> 3) & 0x1f1f1f1f;
    ulColor = ulColor2;
    if ((ucBits & 0x10) == 0) ulColor = ulColor1;
    ulSum += (ulColor >> 4) & 0x0f0f0f0f;
    ulColor = ulColor2;
    if ((ucBits & 0x08) == 0) ulColor = ulColor1;
    ulSum += (ulColor >> 5) & 0x07070707;
    ulColor = ulColor2;
    if ((ucBits & 0x04) == 0) ulColor = ulColor1;
    ulSum += (ulColor >> 6) & 0x03030303;

    if ((ucBits & 0x02) != 0)
        ulColor = (ulColor2 >> 7) & 0x01010101;
    else
        ulColor = (ulColor1 >> 7) & 0x01010101;
    return ulSum + ulColor;
}
