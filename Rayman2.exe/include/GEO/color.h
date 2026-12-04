#ifndef __GEO_COLOR_H
#define __GEO_COLOR_H

#include "MTH/MTH_types.h"
#include "GEO/GEO_types.h"

#define GLI_tdstColor GEO_tdstColor

typedef MTH_tdxReal GEO_tdxColorValue ;

struct GEO_tdstColor_
{
  GEO_tdxColorValue xR ;
  GEO_tdxColorValue xG ;
  GEO_tdxColorValue xB ;
  GEO_tdxColorValue xA ;
};

#endif
