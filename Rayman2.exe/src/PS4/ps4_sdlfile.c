/*
 =======================================================================================
  Name        : ps4_sdlfile.c
  Description : the SDL calls for whole files and folders that shared code uses
                (GLI/GLI_skins.c), on the C library
 =======================================================================================
 */
#if defined(PS4)

#include <dirent.h>
#include <SDL3/SDL.h>

/* the package's own folder */
const char *SDL_GetBasePath(void)
{
    return "/app0/";
}

/* The whole file, with a 0 behind it; NULL: it cannot be read. Freed by the caller. */
void *SDL_LoadFile(const char *_szFile, size_t *_p_ulSize)
{
    FILE *p_stFile = fopen(_szFile, "rb");
    char *d_cData = NULL;
    long  lSize = -1;

    if ( _p_ulSize != NULL )
        *_p_ulSize = 0;
    if ( p_stFile == NULL )
        return NULL;
    if ( fseek(p_stFile, 0, SEEK_END) == 0 && (lSize = ftell(p_stFile)) >= 0 && fseek(p_stFile, 0, SEEK_SET) == 0 )
        d_cData = (char *)malloc((size_t)lSize + 1);
    if ( d_cData != NULL && fread(d_cData, 1, (size_t)lSize, p_stFile) != (size_t)lSize )
    {
        free(d_cData);
        d_cData = NULL;
    }
    fclose(p_stFile);
    if ( d_cData == NULL )
        return NULL;
    d_cData[lSize] = '\0';
    if ( _p_ulSize != NULL )
        *_p_ulSize = (size_t)lSize;
    return d_cData;
}

/* Whether the name is one of the pattern's: a name, or * and an ending */
static bool fn_bMatches(const char *_szName, const char *_szPattern, SDL_GlobFlags _ulFlags)
{
    if ( _szPattern[0] == '*' )
    {
        size_t ulName = strlen(_szName), ulEnd = strlen(++_szPattern);

        if ( ulName < ulEnd )
            return false;
        _szName += ulName - ulEnd;
    }
    return ((_ulFlags & SDL_GLOB_CASEINSENSITIVE) != 0 ? strcasecmp(_szName, _szPattern) : strcmp(_szName, _szPattern)) == 0;
}

/* The names in a folder that match, a NULL behind them; NULL: no such folder. One block, freed by the caller. */
char **SDL_GlobDirectory(const char *_szFolder, const char *_szPattern, SDL_GlobFlags _ulFlags, int *_p_iCount)
{
    DIR           *p_stDir = opendir(_szFolder);
    struct dirent *p_stEntry;
    char         **d_szName, *pcText;
    size_t         ulText = 0;
    int            iNb = 0, i = 0;

    if ( _p_iCount != NULL )
        *_p_iCount = 0;
    if ( p_stDir == NULL )
        return NULL;
    while ( (p_stEntry = readdir(p_stDir)) != NULL )
    {
        if ( !fn_bMatches(p_stEntry->d_name, _szPattern, _ulFlags) )
            continue;
        ulText += strlen(p_stEntry->d_name) + 1;
        iNb++;
    }
    d_szName = (char **)malloc(((size_t)iNb + 1) * sizeof(char *) + ulText);
    if ( d_szName != NULL )
    {
        pcText = (char *)(d_szName + iNb + 1);
        rewinddir(p_stDir);
        while ( i < iNb && (p_stEntry = readdir(p_stDir)) != NULL )
        {
            size_t ulLen = strlen(p_stEntry->d_name) + 1;

            if ( !fn_bMatches(p_stEntry->d_name, _szPattern, _ulFlags) )
                continue;
            if ( ulLen > ulText )
                break;      /* the folder has changed in between */
            d_szName[i++] = (char *)memcpy(pcText, p_stEntry->d_name, ulLen);
            pcText += ulLen;
            ulText -= ulLen;
        }
        d_szName[i] = NULL;
        if ( _p_iCount != NULL )
            *_p_iCount = i;
    }
    closedir(p_stDir);
    return d_szName;
}

#endif /* PS4 */
