#ifndef _SIFTYPES_H_
#define _SIFTYPES_H_

#ifdef __cplusplus
extern "C" {
#endif

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
#define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
#define CPA_EXPORT __declspec(dllexport)
#else
#define CPA_EXPORT
#endif

typedef enum _SIF_eInfoTypeId
{
	ENVIRONMENT_INFO,
	MATERIAL_INFO,
	NB_INFO_TYPES,
} SIF_eInfoTypeId;

#ifdef __cplusplus
}
#endif

#endif
