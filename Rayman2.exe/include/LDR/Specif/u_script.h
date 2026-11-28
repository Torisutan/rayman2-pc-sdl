/****************************************
 * u_script.h
 * C runtime names of the targets without the Microsoft C runtime: the
 * names the shared code spells, one branch per target. Reached through
 * cpa_std.h. As the original engine's console headers: a name the target's
 * C library has is mapped to it (macro), a name it lacks is declared here
 * and implemented in LDR/Specif/U_script.c.
 ****************************************/

#ifndef _U_SCRIPT_H_
#define _U_SCRIPT_H_

#if defined(LINUX)

#include <strings.h>
#include <unistd.h>
#include <sys/stat.h>
#include <alloca.h>

/*----------------------------------------------------------------------------
 * names the C library has, same arguments and result
 *--------------------------------------------------------------------------*/
#define _stricmp( a, b )            strcasecmp( a, b )
#define _strnicmp( a, b, c )        strncasecmp( a, b, c )
#define _access( a, b )             access( a, b )
#define _chdir( a )                 chdir( a )
#define _getcwd( a, b )             getcwd( a, b )
#define _rmdir( a )                 rmdir( a )
#define _unlink( a )                unlink( a )
/* object-like: the structure (struct _stat) and the call (_stat(a, b)) share the name */
#define _stat                       stat
/* object-like: the shared code also declares it (extern void *_alloca(unsigned int)) */
#define _alloca                     __builtin_alloca

/*----------------------------------------------------------------------------
 * names the C library lacks (U_script.c)
 *--------------------------------------------------------------------------*/
extern char *_itoa( int iValue, char *szString, int iRadix );
extern char *_strupr( char *szString );
extern int _mkdir( const char *szPath );
extern int _snprintf( char *szBuffer, size_t ulCount, const char *szFormat, ... );

#endif /* LINUX */

#endif /*_U_SCRIPT_H_*/
