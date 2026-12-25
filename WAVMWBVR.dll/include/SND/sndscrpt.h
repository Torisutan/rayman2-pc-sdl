#ifndef _SND_SCRIPT_H_
#define _SND_SCRIPT_H_

void SND_fn_vUnRegisterEvent(char *_szCompleteSectionName);
void SND_fn_vUnRegisterEventByPtr(SND_tdstBlockEvent *_pEvent);
void SND_fn_vUnRegisterAllEvents(void);

void SND_fn_vCollectReleasedEvents(void);
SCR_tdst_Link_Table* SND_fn_pGetSoundEventLinkTable(void);

#endif
