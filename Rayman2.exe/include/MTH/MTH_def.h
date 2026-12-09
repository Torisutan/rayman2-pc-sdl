#ifndef MTH_DEF_H
#define MTH_DEF_H

#define MTH_OPTIMIZE

#ifdef MTH_NO_OPTIMIZE
#pragma message ("*** MTH : Warning MTH_OPTMIZE has been removed!")
#undef MTH_OPTIMIZE
#endif

#ifdef MTH_LOW

#ifdef MTH_MEDIUM
#pragma message ("*** MTH : Precision conflict ! MTH_MEDIUM Disable")
#undef MTH_MEDIUM
#endif

#ifdef MTH_HIGH
#pragma message ("*** MTH : Precision conflict ! MTH_HIGH Disable")
#undef MTH_HIGH
#endif

#pragma message ("*** MTH : Precision set to MTH_LOW")
#define MTH_PrecisionFound

#endif

#ifdef MTH_MEDIUM

#ifdef MTH_LOW
#pragma message ("*** MTH : Precision conflict ! MTH_LOW Disable")
#undef MTH_LOW
#endif

#ifdef MTH_HIGH
#pragma message ("*** MTH : Precision conflict ! MTH_HIGH Disable")
#undef MTH_HIGH
#endif

#pragma message ("*** MTH : Precision set to MTH_MEDIUM")
#define MTH_PrecisionFound

#endif

#ifdef MTH_HIGH

#ifdef MTH_LOW
#pragma message ("*** MTH : Precision conflict ! MTH_LOW Disable")
#undef MTH_LOW
#endif

#ifdef MTH_MEDIUM
#pragma message ("*** MTH : Precision conflict ! MTH_MEDIUM Disable")
#undef MTH_MEDIUM
#endif

#pragma message ("*** MTH : Precision set to MTH_HIGH")
#define MTH_PrecisionFound

#endif

#ifndef  MTH_PrecisionFound

#define MTH_MEDIUM

#endif

#define MTH_UNKOWN_DEV

#ifdef _MSC_VER
#ifndef VISUAL
#define VISUAL
#endif
#endif

#ifdef VISUAL
#undef MTH_UNKOWN_DEV
#define MTH_PC_DEV
#endif
#ifdef WATCOM
#undef MTH_UNKOWN_DEV
#define MTH_PC_DEV
#endif

#if defined(U64)
#undef MTH_UNKOWN_DEV
#undef  MTH_PC_DEV
#define MTH_U64_DEV
#endif

#if defined(NITRO)
#undef MTH_UNKOWN_DEV
#undef MTH_PC_DEV
#define MTH_NITRO_DEV
#endif

/* Detect the fork's targets without x86 inline assembly (docs/PLAN.md, platform macros);
 * MTH_C_DEV from the makefile selects the C branch on x86 too */
#if defined(MTH_C_DEV) || defined(WIN64) || defined(LINUX) || defined(OSX) || defined(PSP) || defined(WIIU)
#undef MTH_UNKOWN_DEV
#undef MTH_PC_DEV
#undef MTH_C_DEV
#define MTH_C_DEV
#endif /* MTH_C_DEV || WIN64 || LINUX || OSX || PSP || WIIU */

#ifdef MTH_UNKOWN_DEV
#pragma message ("*** MTH : !! ALERT !! Alien Target Machine Found (Unkown Target) !")
#pragma message ("***  VISUAL NOR WATCOM NOR U64 is defined ! Check your makefile please !")
#define MTH_RealIsFloat
#define NO_ASSEMBLY_IN_GLI
#endif

#ifdef MTH_NITRO_DEV
#undef MTH_RealIsFloat
#define MTH_RealIsFixed19_12
#define NO_ASSEMBLY_IN_GLI
#endif

#ifdef MTH_U64_DEV
#define MTH_RealIsFloat
#define NO_ASSEMBLY_IN_GLI
#if defined(MTH_RealIsFloat) && !defined(ACTIVE_EDITOR)
	#define OPTIMIZED_FOR_PC_FLOATS
#ifndef CODEWARRIOR_GCC
	#define OPTIMIZED_FOR_U64_ASM
#endif
#endif

#endif

#ifdef MTH_PC_DEV

#define MTH_RealIsFloat

	#define OPTIMIZED_FOR_PC_FLOATS

	#define OPTIMIZED_FOR_PC_FLOATS_WITH_ASM

#define NO_ASSEMBLY_IN_GLI
#endif

/* =========== MTH_C_DEV =============== */
/* The PC float code in its C branch: targets without x86 inline assembly */
#ifdef MTH_C_DEV
#define MTH_RealIsFloat
#define OPTIMIZED_FOR_PC_FLOATS
#define NO_ASSEMBLY_IN_GLI
/* the other modules' x86 inline assembly sites, as NO_ASSEMBLY_IN_GLI */
#define NO_ASSEMBLY_IN_AI
#define NO_ASSEMBLY_IN_SNA
#define NO_ASSEMBLY_IN_SND
#endif /* MTH_C_DEV */

/* =========== x87 precision on the other compilers =============== */
/* The retail compilers (MSVC 5.0 and 6.0) keep float intermediates on the x87 stack at 53 bits
 * and round only at stores; the others round every intermediate to float (SSE, or /fp:precise
 * on x87). With OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 the shared forms whose retail code keeps
 * every intermediate on the stack compute them in double (docs/PLAN.md, platform macros) */
#if !defined(_MSC_VER) || _MSC_VER > 1200
#if defined(MTH_PC_DEV) || defined(MTH_C_DEV)
#define OPTIMIZED_FOR_PC_FLOATS_LIKE_X87
#endif /* MTH_PC_DEV || MTH_C_DEV */
#endif /* !_MSC_VER || _MSC_VER > 1200 */

/* =========== a float's bits as an integer =============== */
/* The counterpart of MTH_M_xInterpretLongAsFloat (MTH_flt.h), an lvalue: the original reads the
 * bits through a long *, which takes 8 bytes on x86_64 Linux */
#if defined(LINUX)
#define MTH_M_lInterpretFloatAsLong(a)  (*((int*)&(a)))
#define MTH_M_ulInterpretFloatAsLong(a) (*((unsigned int*)&(a)))
#else /* LINUX */
#define MTH_M_lInterpretFloatAsLong(a)  (*((long*)&(a)))
#define MTH_M_ulInterpretFloatAsLong(a) (*((unsigned long*)&(a)))
#endif /* LINUX */

#ifdef MTH_PC_FINAL
#define MTH_RealIsFloat
#endif

#define MTH_CALL

#endif
