#ifndef MTH_DEF_H
#define MTH_DEF_H

/* =========== x87 precision =============== */
/* The original's compiler keeps float intermediates on the x87 stack at 53 bits and rounds only at
 * stores; today's compilers round every intermediate to float (SSE, or /fp:precise on x87). The
 * forms whose original code keeps an intermediate on the stack therefore compute it in double
 * (MTH_tdxStackReal, MTH_M_xStack: MTH/MTH_flt.h). */

/* =========== a float's bits as an integer =============== */
/* The counterpart of MTH_M_xInterpretLongAsFloat (MTH_flt.h), an lvalue: the original reads the
 * bits through a long *, which takes 8 bytes on x86_64 Linux */
#define MTH_M_lInterpretFloatAsLong(a)  (*((int*)&(a)))
#define MTH_M_ulInterpretFloatAsLong(a) (*((unsigned int*)&(a)))

#define MTH_CALL

/* =========== SSE2 =============== */
/* x86 whose floats are computed on SSE2: every x86 target of this fork (MTH/MTH3dopt.h,
 * MTH/Specif/PC_Vector.c). The others take the C forms beside it. */
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && (_M_IX86_FP >= 2))
#define MTH_C_SSE2
#endif

#endif
