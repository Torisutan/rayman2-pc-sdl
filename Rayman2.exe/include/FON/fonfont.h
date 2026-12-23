#ifndef __FONFONT_H__
#define __FONFONT_H__

#include "cpa_expt.h"
#include "RND/RND_Main.h"

#undef EXTERN
#undef extern
#if !defined(FON_MainFile)
#define EXTERN extern
#else
#define EXTERN
#endif

#ifdef  __cplusplus
extern "C" {
#endif

#define FON_C_HandleOffsetForCommonLanguage 20000

typedef struct stLanguage_
{
  char **d_pTextsArray;
  unsigned short uwMaxNumberOfTexts;
  unsigned short uwNumberOfTexts;
} tdstLanguage;

typedef struct FON_tdstGeneral_
{
  unsigned long ulElapsedTime;
  RND_tdxHandleToRandomIndex hRandomHandle;

  unsigned short uwNumberOfLanguages;
  tdstLanguage *d_sLanguageArray;
  tdstLanguage *p_stCommonLanguage ;

#if defined(U64) || defined(NITRO)
  unsigned long ulIndexOfFirstControllerPakText;
#endif
} FON_tdstGeneral;

EXTERN FON_tdstGeneral FON_g_stGeneral;

#ifdef  __cplusplus
}
#endif

#endif
