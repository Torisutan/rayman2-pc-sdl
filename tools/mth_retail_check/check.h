/* Shared by check.c (file I/O, control word) and forms.c (the position functions). */
#ifndef MTH_RETAIL_CHECK_H
#define MTH_RETAIL_CHECK_H

typedef unsigned int tduiWord; /* 32 bits on every target the tool builds */

typedef void (*tdfn_vForm)(const tduiWord *_p_uiIn, tduiWord *_p_uiOut);

typedef struct tdstForm_
{
    const char *szName;
    unsigned int uiIn;
    unsigned int uiOut;
    tdfn_vForm fn_vRun;
} tdstForm;

/* forms.c */
extern const tdstForm g_a_stForm[];
extern const unsigned int g_uiNbForms;
extern int fn_bInitForms(void);

#endif /* MTH_RETAIL_CHECK_H */
