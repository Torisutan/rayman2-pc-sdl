/****************************************
 * U_files.c
 * The file calls of LDR/Specif/u_files.h: Windows paths of the shared code
 * on the target's file system.
 ****************************************/

#include "cpa_std.h"

#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include "LDR/Specif/u_files.h"
#if defined(PS4)
#include "PS4/ps4_platform.h"
#endif /* PS4 */

/* the C library's own calls (u_files.h puts the target's in their place) */
#undef fopen
#undef remove

/********************************************************************************************
 * Name: fn_bFindName
 * Goal: the name in the folder szDir that equals szName but for case: copied over
 *       szName (same length); 0 when there is none
 ********************************************************************************************/
static int fn_bFindName( const char *szDir, char *szName )
{
    DIR *p_stDir = opendir( szDir );
    struct dirent *p_stEntry;
    int bFound = 0;

    if ( p_stDir == NULL )
        return 0;
    while ( !bFound && ( p_stEntry = readdir( p_stDir ) ) != NULL )
    {
        if ( strcasecmp( p_stEntry->d_name, szName ) == 0 )
        {
            memcpy( szName, p_stEntry->d_name, strlen( szName ) );
            bFound = 1;
        }
    }
    closedir( p_stDir );
    return bFound;
}

/********************************************************************************************
 * Name: LDR_fn_szSystemPath
 * Goal: a Windows path as the target knows it (u_files.h)
 ********************************************************************************************/
char *LDR_fn_szSystemPath( const char *szPath, char *szSystem )
{
    char szDir[LDR_C_lMaxPath];
    char *pcName;
    char *pcEnd;
    size_t ulLen = 0;
    struct stat stStat;

#if defined(PS4)
    /* On PS4, if chdir(gameRoot) succeeded then relative paths resolve naturally against
       the current working directory (preserving _chdir + _findfirst in save/options code).
       Only prepend PS4_fn_szGetGameRoot() if chdir failed in the sandbox. */
    if ( !PS4_fn_bHasWorkingChdir() && szPath[0] != '/' && szPath[0] != '\\' )
    {
        const char *szRoot = PS4_fn_szGetGameRoot();
        const char *szRel = szPath;

        if ( szRel[0] == '.' && (szRel[1] == '/' || szRel[1] == '\\') )
            szRel += 2;
        else if ( szRel[0] == '.' && szRel[1] == '\0' )
            szRel += 1;

        if ( szRoot != NULL && szRoot[0] != '\0' )
        {
            size_t ulRootLen = strlen( szRoot );
            if ( ulRootLen < LDR_C_lMaxPath - 2 )
            {
                memcpy( szSystem, szRoot, ulRootLen );
                ulLen = ulRootLen;
                if ( szRel[0] != '\0' && szSystem[ulLen - 1] != '/' )
                    szSystem[ulLen++] = '/';
            }
            for ( ; *szRel != '\0' && ulLen < LDR_C_lMaxPath - 1; szRel++ )
                szSystem[ulLen++] = (char)( *szRel == '\\' ? '/' : *szRel );
            szSystem[ulLen] = '\0';
        }
        else
        {
            for ( ulLen = 0; szPath[ulLen] != '\0' && ulLen < LDR_C_lMaxPath - 1; ulLen++ )
                szSystem[ulLen] = (char)( szPath[ulLen] == '\\' ? '/' : szPath[ulLen] );
            szSystem[ulLen] = '\0';
        }
    }
    else
#endif /* PS4 */
    {
        for ( ulLen = 0; szPath[ulLen] != '\0' && ulLen < LDR_C_lMaxPath - 1; ulLen++ )
            szSystem[ulLen] = (char)( szPath[ulLen] == '\\' ? '/' : szPath[ulLen] );
        szSystem[ulLen] = '\0';
    }

    /* each name in turn: as written when it exists, else the folder's name of that case */
    pcName = szSystem;
    while ( *pcName == '/' )
        pcName++;
    while ( *pcName != '\0' )
    {
        char cEnd;

        pcEnd = strchr( pcName, '/' );
        if ( pcEnd == NULL )
            pcEnd = pcName + strlen( pcName );
        cEnd = *pcEnd;
        *pcEnd = '\0';
        if ( strcmp( pcName, "." ) != 0 && strcmp( pcName, ".." ) != 0
#if defined(PS4)
          && stat( szSystem, &stStat ) != 0
#else
          && lstat( szSystem, &stStat ) != 0
#endif /* PS4 */
           )
        {
            int bFound;

            if ( pcName == szSystem )
                strcpy( szDir, "." );
            else
            {
                memcpy( szDir, szSystem, (size_t)( pcName - szSystem ) );
                szDir[pcName - szSystem] = '\0';
            }
            bFound = fn_bFindName( szDir, pcName );
            *pcEnd = cEnd;
            if ( !bFound )
                break;
        }
        else
            *pcEnd = cEnd;
        pcName = pcEnd;
        while ( *pcName == '/' )
            pcName++;
    }
    return szSystem;
}

/********************************************************************************************
 * Name: LDR_fn_p_stOpenFile
 * Goal: fopen on a Windows path. The mode is the C library's ('t' is ignored there:
 *       a text file keeps its line ends)
 ********************************************************************************************/
FILE *LDR_fn_p_stOpenFile( const char *szName, const char *szMode )
{
    char szSystem[LDR_C_lMaxPath];

    return fopen( LDR_fn_szSystemPath( szName, szSystem ), szMode );
}

/********************************************************************************************
 * Name: LDR_fn_iRemoveFile
 * Goal: remove on a Windows path
 ********************************************************************************************/
int LDR_fn_iRemoveFile( const char *szName )
{
    char szSystem[LDR_C_lMaxPath];

    return remove( LDR_fn_szSystemPath( szName, szSystem ) );
}
