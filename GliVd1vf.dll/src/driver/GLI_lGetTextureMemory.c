#include "GliVd1vf/GliVd1vf_State.h"

long GLI_lGetTextureMemory(void)
{
    long lMemory = 0;
    long lTmu;

    for (lTmu = 0; lTmu < GLI_g_lNbTMU; lTmu++)
        lMemory += grTexMaxAddress(lTmu) - grTexMinAddress(lTmu);
    return lMemory;
}
