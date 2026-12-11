#include "GliVd1vf/GliVd1vf_State.h"

GrLOD_t GLI_xGetLod(long lSize)
{
    if (lSize == 256) return GR_LOD_256;
    if (lSize == 128) return GR_LOD_128;
    if (lSize == 64)  return GR_LOD_64;
    if (lSize == 32)  return GR_LOD_32;
    if (lSize == 16)  return GR_LOD_16;
    if (lSize == 8)   return GR_LOD_8;
    if (lSize == 4)   return GR_LOD_4;
    if (lSize == 2)   return GR_LOD_2;
    if (lSize == 1)   return GR_LOD_1;
    return GR_LOD_256;
}
