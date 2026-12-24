#ifndef MTH_DEF_H
#define MTH_DEF_H

#define MTH_OPTIMIZE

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
#pragma message ("***  VISUAL is not defined ! Check your makefile please !")
#define MTH_RealIsFloat
#define NO_ASSEMBLY_IN_GLI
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

#define MTH_CALL

#endif
