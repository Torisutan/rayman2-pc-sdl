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
#include <stdint.h>
#include <time.h>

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
#define _close( a )                 close( a )
/* object-like: the shared code also declares it (extern void *_alloca(unsigned int)) */
#define _alloca                     __builtin_alloca

/*----------------------------------------------------------------------------
 * names the C library lacks (U_script.c)
 *--------------------------------------------------------------------------*/
extern char *_itoa( int iValue, char *szString, int iRadix );
extern char *_strupr( char *szString );
extern int _mkdir( const char *szPath );
extern int _snprintf( char *szBuffer, size_t ulCount, const char *szFormat, ... );

/* io.h / fcntl.h: low-level files with the Microsoft flag values (U_script.c maps them) */
#define _O_RDONLY                   0x0000
#define _O_WRONLY                   0x0001
#define _O_RDWR                     0x0002
#define _O_APPEND                   0x0008
#define _O_CREAT                    0x0100
#define _O_TRUNC                    0x0200
#define _O_EXCL                     0x0400
#define _O_TEXT                     0x4000
#define _O_BINARY                   0x8000

extern int _open( const char *szPath, int iFlags, ... );
extern long _filelength( int iHandle );

/* io.h: file search and the read-only attribute */
#define _A_NORMAL                   0x00
#define _A_RDONLY                   0x01
#define _A_SUBDIR                   0x10
#define _S_IREAD                    0x0100
#define _S_IWRITE                   0x0080

struct _finddata_t
{
    unsigned        attrib;
    time_t          time_create;
    time_t          time_access;
    time_t          time_write;
    unsigned long   size;
    char            name[260];
};

extern intptr_t _findfirst( const char *szPattern, struct _finddata_t *p_stFind );
extern int _findnext( intptr_t hFind, struct _finddata_t *p_stFind );
extern int _findclose( intptr_t hFind );
extern int _chmod( const char *szPath, int iMode );

#endif /* LINUX */

#endif /*_U_SCRIPT_H_*/
