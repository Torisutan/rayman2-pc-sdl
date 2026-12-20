#if !defined(M_DEFINE_DSGVAR_INIT_TYPE)
#error You should define M_DEFINE_DSGVAR_INIT_TYPE accordingly before including this file !
#endif

#define DEFAULT_DSGVAR_INIT_TYPE_ENTRY 2

	M_DEFINE_DSGVAR_INIT_TYPE("ChargementMap"		,"MapLoaded"	,OTI_MapLoaded)
	M_DEFINE_DSGVAR_INIT_TYPE("ReinitialiseLaMap"   ,"ReinitTheMap"	,OTI_ReinitTheMap)
	M_DEFINE_DSGVAR_INIT_TYPE("JoueurMort"			,"PlayerDead"	,OTI_PlayerDead)
	M_DEFINE_DSGVAR_INIT_TYPE("LancementJeu"		,"GameStart"	,OTI_WhenGameStart)

#if defined(M_DEFINE_DSGVAR_INIT_TYPE)
#undef M_DEFINE_DSGVAR_INIT_TYPE
#endif
