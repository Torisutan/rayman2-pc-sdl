/****************************************
 * U_script.c
 * The C runtime names of LDR/Specif/u_script.h the target's C library
 * lacks, with the Microsoft C runtime's behaviour.
 ****************************************/

#include "cpa_std.h"

#if defined(LINUX)

#include <ctype.h>
#include <stdarg.h>
#include "LDR/Specif/u_script.h"

/********************************************************************************************
 * Name: _itoa
 * Goal: integer to text in base iRadix (2..36); a sign only in base 10, other bases
 *       write the value's bits (unsigned), as the Microsoft C runtime
 ********************************************************************************************/
char *_itoa( int iValue, char *szString, int iRadix )
{
    char a_cDigits[33];
    char *pcDigit = a_cDigits;
    char *pcOut = szString;
    unsigned int uiValue;

    if ( iRadix == 10 && iValue < 0 )
    {
        *pcOut++ = '-';
        uiValue = 0u - (unsigned int)iValue;
    }
    else
        uiValue = (unsigned int)iValue;

    do
    {
        unsigned int uiDigit = uiValue % (unsigned int)iRadix;
        *pcDigit++ = (char)(uiDigit < 10 ? '0' + uiDigit : 'a' + uiDigit - 10);
        uiValue /= (unsigned int)iRadix;
    } while ( uiValue );

    while ( pcDigit != a_cDigits )
        *pcOut++ = *--pcDigit;
    *pcOut = '\0';
    return szString;
}

/********************************************************************************************
 * Name: _strupr
 * Goal: upper case in place, returns its argument
 ********************************************************************************************/
char *_strupr( char *szString )
{
    char *pcChar;

    for ( pcChar = szString; *pcChar; pcChar++ )
        *pcChar = (char)toupper( (unsigned char)*pcChar );
    return szString;
}

/********************************************************************************************
 * Name: _mkdir
 * Goal: create a directory (the system's mode mask applies, as the Microsoft C runtime
 *       creates a writable one)
 ********************************************************************************************/
int _mkdir( const char *szPath )
{
    return mkdir( szPath, 0777 );
}

/********************************************************************************************
 * Name: _snprintf
 * Goal: formatted print into at most ulCount characters; -1 when the text does not fit,
 *       as the Microsoft C runtime (the C library's snprintf returns the full length).
 *       Deviation: the cut text keeps its terminator.
 ********************************************************************************************/
int _snprintf( char *szBuffer, size_t ulCount, const char *szFormat, ... )
{
    va_list stArgs;
    int iLen;

    va_start( stArgs, szFormat );
    iLen = vsnprintf( szBuffer, ulCount, szFormat, stArgs );
    va_end( stArgs );
    return ( iLen < 0 || (size_t)iLen >= ulCount ) ? -1 : iLen;
}

#endif /* LINUX */
