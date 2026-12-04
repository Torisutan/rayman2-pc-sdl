#pragma once

typedef struct ZDX_tdstCollSet_ ZDX_tdstCollSet;

struct tdstEngineObject_;
void __cdecl fn_vCollSetAlloc(struct tdstEngineObject_ *p_stObject);
void __cdecl fn_vCollSetCopyClone(struct tdstEngineObject_ *_p_stObjectDest,
                                      struct tdstEngineObject_ *_p_stObjectSrc);
struct HIE_tdstSuperObject_;
struct POS_tdstCompletePosition_;
void __cdecl COL_fn_vNewStaticCollisionForCharacter(struct HIE_tdstSuperObject_ *_hCharacter,
                                                    struct HIE_tdstSuperObject_ *_hSector,
                                                    struct POS_tdstCompletePosition_ *_p_stStartMatrix,
                                                    struct POS_tdstCompletePosition_ *_p_stEndMatrix);
