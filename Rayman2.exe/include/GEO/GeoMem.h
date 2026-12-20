#pragma once

#include "GEO/MMGGEO.h"

#include "cpa_expt.h"

extern CPA_EXPORT void
GEO_xInitGEOError();

extern CPA_EXPORT void
GEO_xCreateMemoryChannel(unsigned char ucChannel,unsigned long ulSize);

extern CPA_EXPORT void
GEO_xSelectMemoryChannel(unsigned char ucChannel);

extern CPA_EXPORT void
GEO_xDeleteMemoryChannel(unsigned char ucChannel);
