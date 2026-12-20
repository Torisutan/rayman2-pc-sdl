#if !defined(__CONV_CST_H__)
#define __CONV_CST_H__

#define ULTRA_ABLE 1
#define NOT_ULTRA_ABLE 0

#define STRING1_TO_CHAR(str1) ((char) (*((char *)str1)))

#if !defined(U64) && !defined(NITRO)
#define C_MAX_NB_PARAM 8
#else
	#if defined(AI_EXCLUDE_NEVER_USED) && defined(FINAL_VERSION)
		#define C_MAX_NB_PARAM 1
	#else
#define C_MAX_NB_PARAM 6
	#endif
#endif

#define C_ACTION_PARAM		"A"

#define C_LONG_PARAM		"L"

#define C_VECTOR_PARAM		"V"

#define C_REAL_PARAM		"X"

#endif
