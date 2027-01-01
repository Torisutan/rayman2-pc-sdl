/*
 =======================================================================================
  Name        : DCBnk.c
  Description : Dreamcast levels: the disc's sound banks (RAYMAN2_DREAMCAST_LEVELS)

  A bank of the disc is BNK_n.DAT, its events, resources and the resources' arrays, and
  BNK_n.OSB, its samples. The first is laid out as the primary part of the PC's bank file
  (.bnm): the same events and arrays, the resources 100 bytes each where the PC's are 92 (the
  file name is longer). Measured on all 79 banks. So a bank becomes the PC's file in memory,
  and SND/sndldbin.c loads it as one.
  - Samples: the console's ADPCM, 4 bits, decoded to 16 bits here. The resource names its one
    by number (the file name's second byte, the first is 0).
  - Music: the disc's parts are the PC's .apm files under the same names (5947 of 5992 entries
    with the very size); those play. The parts the PC does not have (gs_a_stDCPart) are read
    from the disc and become samples in memory.
 =======================================================================================
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>

#include "SND/snddef.h"
#include "SND/sndres.h"
#include "SND/sndevent.h"
#include "SND/sndfile.h"
#include "SND/Specif/DCBnk.h"

#define C_szDCSoundFolder		"DCDATA/SOUND/"

/* BNK_n.DAT */
#define C_ulDCHeadSize			24		/* version, events (offset, number), resources (offset, number), size */
#define C_ulDCEventSize			32
#define C_ulDCResourceSize		100
/* the PC's bank file */
#define C_ulHeadSize			44
#define C_ulResourceSize		92
#define C_ulResourceUnion		24
#define C_ulSampleName			72		/* in a resource; the PC's name is 13 bytes */
#define C_ulSampleNameSize		13
#define C_ulDCSampleNumber		73
/* BNK_n.OSB: head, offsets of the programs; a program: its mark, the play control and start
   address words of the sound chip, loop start, loop end (the number of samples) */
#define C_ulOSBHeadSize			16
#define C_ulOSBProgramSize		12
/* the music files: their parts, each a RIFF file */
#define C_ulPartsHeadSize		16
#define C_ulPartSize			44
#define C_ulPartNameSize		34
#define C_ulSectorSize			2048

/* a reference to no element */
#define C_ulNoReference			0xFFFFFFFFUL
#define C_ulNoOffset			0xFFFFFFFFUL

/* the music the PC does not have, by the start of its name (lower case), and the file that holds
   it; NULL: a file of its own. The PC's names of two others */
typedef struct tdstDCPart_
{
	const char *szName;
	const char *szFile;
} tdstDCPart;

#define C_szDCLanguageFile		""		/* LANGUAGE/LANGUAGE.DCZ */

static const tdstDCPart gs_a_stDCPart[] =
{
	{ "gld", "GLOB_DISC.DCZ" },
	{ "cineglob", "CINE_GLOB_ADPCM.DCZ" },
	{ "liber_10", "LIBER_10_ADPCM.DCZ" },
	{ "jail10.", C_szDCLanguageFile },
	{ "jingst10", NULL },
	{ "winnst2", NULL },
	{ "silenst", NULL }
};
static const tdstDCPart gs_a_stDCRenamed[] =
{
	{ "na3122.wav", "NA312.2.apm" }
};

static char gs_szDCLanguage[32] = "ENGLISH";

/* an image that grows */
typedef struct tdstDCImage_
{
	unsigned char	*d_ucData;
	unsigned long	ulSize;
	unsigned long	ulMax;
} tdstDCImage;

static unsigned long fn_ulGet32(const unsigned char *_p_ucData)
{
	return (unsigned long)_p_ucData[0] | ((unsigned long)_p_ucData[1] << 8) | ((unsigned long)_p_ucData[2] << 16)
	       | ((unsigned long)_p_ucData[3] << 24);
}

static unsigned long fn_ulGet16(const unsigned char *_p_ucData)
{
	return (unsigned long)_p_ucData[0] | ((unsigned long)_p_ucData[1] << 8);
}

static void fn_vPut32(unsigned char *_p_ucData, unsigned long _ulValue)
{
	_p_ucData[0] = (unsigned char)_ulValue;
	_p_ucData[1] = (unsigned char)(_ulValue >> 8);
	_p_ucData[2] = (unsigned char)(_ulValue >> 16);
	_p_ucData[3] = (unsigned char)(_ulValue >> 24);
}

/* _ulSize bytes of a file from _ulOffset on, 0 for the rest of it; to free() */
static unsigned char *fn_p_ucReadPart(const char *_szPath, unsigned long _ulOffset, unsigned long _ulSize, unsigned long *_p_ulSize)
{
	tdhSndFile hFile;
	unsigned char *d_ucData = NULL;
	unsigned long ulFile;

	hFile = SND_fn_hOpenFileReadSnd((char *)_szPath);
	if (hFile == OPENFILESND_FAILED)
		return NULL;
	ulFile = SND_fn_dwGetSizeFileSnd(hFile);
	if (ulFile != 0xFFFFFFFFUL && _ulOffset < ulFile)
	{
		if (_ulSize == 0 || _ulSize > ulFile - _ulOffset)
			_ulSize = ulFile - _ulOffset;
		d_ucData = (unsigned char *)malloc(_ulSize);
		SND_fn_dwSeekFileSnd(hFile, _ulOffset, SEEKFILESND_BEGIN);
		if (d_ucData != NULL && SND_fn_dwReadFileSnd(hFile, _ulSize, d_ucData) != _ulSize)
		{
			free(d_ucData);
			d_ucData = NULL;
		}
		*_p_ulSize = _ulSize;
	}
	SND_fn_vCloseFileSnd(hFile);
	return d_ucData;
}

/* room for _ulSize bytes behind the image, at a multiple of 4: their offset */
static unsigned long fn_ulGrow(tdstDCImage *_p_stImage, unsigned long _ulSize)
{
	unsigned char *d_ucGrown;
	unsigned long ulOffset = (_p_stImage->ulSize + 3) & ~3UL;
	unsigned long ulMax;

	if (_ulSize > 0x10000000UL || ulOffset + _ulSize > 0x10000000UL)
		return C_ulNoOffset;
	if (ulOffset + _ulSize > _p_stImage->ulMax)
	{
		ulMax = 2 * _p_stImage->ulMax > ulOffset + _ulSize ? 2 * _p_stImage->ulMax : ulOffset + _ulSize;
		d_ucGrown = (unsigned char *)realloc(_p_stImage->d_ucData, ulMax);
		if (d_ucGrown == NULL)
			return C_ulNoOffset;
		_p_stImage->d_ucData = d_ucGrown;
		_p_stImage->ulMax = ulMax;
	}
	memset(_p_stImage->d_ucData + _p_stImage->ulSize, 0, ulOffset + _ulSize - _p_stImage->ulSize);
	_p_stImage->ulSize = ulOffset + _ulSize;
	return ulOffset;
}

/* The sound chip's ADPCM: _ulNbSamples of 4 bits, the low half of a byte first. The bytes lie
   _ulStride apart (a channel), the samples _ulStep bytes */
static void fn_vDecode(const unsigned char *_p_ucFrom, unsigned char *_p_ucTo, unsigned long _ulNbSamples, unsigned long _ulStride,
                       unsigned long _ulStep)
{
	static const int a_iScale[8] = { 230, 230, 230, 230, 307, 409, 512, 614 };
	unsigned long ulSample;
	int iSample = 0;
	int iStep = 127;
	int iCode;
	int iDelta;

	for (ulSample = 0; ulSample < _ulNbSamples; ulSample++)
	{
		iCode = _p_ucFrom[(ulSample >> 1) * _ulStride] >> (4 * (ulSample & 1));
		iDelta = (iStep * (2 * (iCode & 7) + 1)) >> 3;
		if (iDelta > 32767)
			iDelta = 32767;
		iSample += (iCode & 8) ? -iDelta : iDelta;
		if (iSample > 32767)
			iSample = 32767;
		else if (iSample < -32768)
			iSample = -32768;
		iStep = (iStep * a_iScale[iCode & 7]) >> 8;
		if (iStep < 127)
			iStep = 127;
		else if (iStep > 24576)
			iStep = 24576;
		_p_ucTo[0] = (unsigned char)iSample;
		_p_ucTo[1] = (unsigned char)(iSample >> 8);
		_p_ucTo += _ulStep;
	}
}

/* Sample _ulNumber of the .OSB, decoded behind the image; *_p_ulSize its size in bytes */
static unsigned long fn_ulSample(tdstDCImage *_p_stImage, const unsigned char *_p_ucOSB, unsigned long _ulOSBSize, unsigned long _ulNumber,
                                 unsigned long *_p_ulSize)
{
	unsigned long ulProgram;
	unsigned long ulStart;
	unsigned long ulNbSamples;
	unsigned long ulOffset;

	if (_ulOSBSize < C_ulOSBHeadSize || _ulNumber >= fn_ulGet32(_p_ucOSB + 12) || _ulNumber >= (_ulOSBSize - C_ulOSBHeadSize) / 4)
		return C_ulNoOffset;
	ulProgram = fn_ulGet32(_p_ucOSB + C_ulOSBHeadSize + 4 * _ulNumber);
	if (ulProgram > _ulOSBSize || _ulOSBSize - ulProgram < C_ulOSBProgramSize || memcmp(_p_ucOSB + ulProgram, "SOSP", 4) != 0)
		return C_ulNoOffset;
	ulStart = ((fn_ulGet16(_p_ucOSB + ulProgram + 4) & 0x7F) << 16) | fn_ulGet16(_p_ucOSB + ulProgram + 6);
	ulNbSamples = fn_ulGet16(_p_ucOSB + ulProgram + 10);
	/* the format's two bits: 2 ADPCM (every sample of the disc) */
	if (((fn_ulGet16(_p_ucOSB + ulProgram + 4) >> 7) & 3) != 2 || ulStart > _ulOSBSize || (ulNbSamples + 1) / 2 > _ulOSBSize - ulStart)
		return C_ulNoOffset;
	ulOffset = fn_ulGrow(_p_stImage, 2 * ulNbSamples);
	if (ulOffset != C_ulNoOffset)
		fn_vDecode(_p_ucOSB + ulStart, _p_stImage->d_ucData + ulOffset, ulNbSamples, 1, 2);
	*_p_ulSize = 2 * ulNbSamples;
	return ulOffset;
}

/* A part of a music file: its RIFF file, to free() */
static unsigned char *fn_p_ucMusicPart(const char *_szPath, const char *_szName, unsigned long *_p_ulSize)
{
	unsigned char a_ucHead[C_ulPartsHeadSize];
	unsigned char *d_ucParts;
	unsigned char *d_ucPart = NULL;
	const unsigned char *p_ucPart;
	tdhSndFile hFile;
	unsigned long ulNbParts = 0;
	unsigned long ulPart;
	unsigned long ulSize;

	hFile = SND_fn_hOpenFileReadSnd((char *)_szPath);
	if (hFile == OPENFILESND_FAILED)
		return NULL;
	if (SND_fn_dwReadFileSnd(hFile, C_ulPartsHeadSize, a_ucHead) == C_ulPartsHeadSize)
		ulNbParts = fn_ulGet32(a_ucHead + 8);
	SND_fn_vCloseFileSnd(hFile);
	if (ulNbParts == 0 || ulNbParts > 0x1000)
		return NULL;
	d_ucParts = fn_p_ucReadPart(_szPath, C_ulPartsHeadSize, ulNbParts * C_ulPartSize, &ulSize);
	if (d_ucParts == NULL)
		return NULL;
	for (ulPart = 0; d_ucPart == NULL && ulPart < ulSize / C_ulPartSize; ulPart++)
	{
		p_ucPart = d_ucParts + ulPart * C_ulPartSize;
		if (SDL_strncasecmp((const char *)p_ucPart + 10, _szName, C_ulPartNameSize) == 0 && fn_ulGet32(p_ucPart) < 0x200000UL)
			d_ucPart = fn_p_ucReadPart(_szPath, fn_ulGet32(p_ucPart) * C_ulSectorSize, fn_ulGet32(p_ucPart + 4), _p_ulSize);
	}
	free(d_ucParts);
	return d_ucPart;
}

/* A music part of the disc behind the image, 16 bits; the resource becomes a sample in memory. 0:
   the PC's file plays (or the part is not there) */
static unsigned char fn_bPartOfDisc(tdstDCImage *_p_stImage, unsigned long _ulResource, const char *_szName)
{
	char szPath[128];
	const tdstDCPart *p_stPart = NULL;
	unsigned char *d_ucRiff;
	unsigned char *p_ucUnion;
	unsigned long ulPart;
	unsigned long ulSize = 0;
	unsigned long ulAt;
	unsigned long ulFormat = 0;
	unsigned long ulData = 0;
	unsigned long ulDataSize = 0;
	unsigned long ulNbChannels;
	unsigned long ulChannel;
	unsigned long ulFreq;
	unsigned long ulOffset;
	unsigned char bADPCM;

	for (ulPart = 0; p_stPart == NULL && ulPart < sizeof(gs_a_stDCPart) / sizeof(gs_a_stDCPart[0]); ulPart++)
	{
		if (SDL_strncasecmp(_szName, gs_a_stDCPart[ulPart].szName, strlen(gs_a_stDCPart[ulPart].szName)) == 0)
			p_stPart = &gs_a_stDCPart[ulPart];
	}
	if (p_stPart == NULL)
		return 0;
	if (p_stPart->szFile == NULL)
	{
		SDL_snprintf(szPath, sizeof(szPath), C_szDCSoundFolder "MUSIC/%s", _szName);
		SDL_strupr(szPath + sizeof(C_szDCSoundFolder "MUSIC/") - 1);
		d_ucRiff = fn_p_ucReadPart(szPath, 0, 0, &ulSize);
	}
	else
	{
		if (p_stPart->szFile[0] == '\0')
			SDL_snprintf(szPath, sizeof(szPath), C_szDCSoundFolder "MUSIC/%s/%s.DCZ", gs_szDCLanguage, gs_szDCLanguage);
		else
			SDL_snprintf(szPath, sizeof(szPath), C_szDCSoundFolder "MUSIC/%s", p_stPart->szFile);
		d_ucRiff = fn_p_ucMusicPart(szPath, _szName, &ulSize);
	}
	if (d_ucRiff == NULL)
	{
		SDL_Log("DCBnk: no music part %s", _szName);
		return 0;
	}
	/* the chunks of the RIFF file */
	for (ulAt = 12; ulAt + 8 <= ulSize && ulData == 0; ulAt += 8 + ((fn_ulGet32(d_ucRiff + ulAt + 4) + 1) & ~1UL))
	{
		if (memcmp(d_ucRiff + ulAt, "fmt ", 4) == 0 && ulAt + 24 <= ulSize)
			ulFormat = ulAt + 8;
		else if (memcmp(d_ucRiff + ulAt, "data", 4) == 0)
		{
			ulData = ulAt + 8;
			ulDataSize = fn_ulGet32(d_ucRiff + ulAt + 4);
		}
		if (fn_ulGet32(d_ucRiff + ulAt + 4) > ulSize)
			break;
	}
	ulNbChannels = ulFormat ? fn_ulGet16(d_ucRiff + ulFormat + 2) : 0;
	if (ulData == 0 || ulNbChannels < 1 || ulNbChannels > 2)
	{
		free(d_ucRiff);
		return 0;
	}
	ulFreq = fn_ulGet32(d_ucRiff + ulFormat + 4);
	if (ulDataSize > ulSize - ulData)
		ulDataSize = ulSize - ulData;
	ulDataSize -= ulDataSize % (2 * ulNbChannels);
	/* 16 bits, or the sound chip's ADPCM (format 0, 4 bits), a byte of each channel in turn */
	bADPCM = (unsigned char)(fn_ulGet16(d_ucRiff + ulFormat + 14) == 4);
	ulOffset = fn_ulGrow(_p_stImage, bADPCM ? 4 * ulDataSize : ulDataSize);
	if (ulOffset != C_ulNoOffset)
	{
		if (bADPCM)
		{
			for (ulChannel = 0; ulChannel < ulNbChannels; ulChannel++)
				fn_vDecode(d_ucRiff + ulData + ulChannel, _p_stImage->d_ucData + ulOffset + 2 * ulChannel, 2 * ulDataSize / ulNbChannels,
				           ulNbChannels, 2 * ulNbChannels);
			ulDataSize *= 4;
		}
		else
			memcpy(_p_stImage->d_ucData + ulOffset, d_ucRiff + ulData, ulDataSize);
		p_ucUnion = _p_stImage->d_ucData + _ulResource + C_ulResourceUnion;
		fn_vPut32(_p_stImage->d_ucData + _ulResource + 8, 1);				/* eStorage: in the bank */
		fn_vPut32(_p_stImage->d_ucData + _ulResource + 12, ulDataSize);
		fn_vPut32(_p_stImage->d_ucData + _ulResource + 16, ulOffset);		/* from the image's start, moved below */
		fn_vPut32(p_ucUnion + 20, 0);										/* bStream */
		fn_vPut32(p_ucUnion + 28, 0);										/* ulStartLoop, pc_ulLoopLength */
		fn_vPut32(p_ucUnion + 32, ulDataSize);
		fn_vPut32(p_ucUnion + 36, ulFreq);
		fn_vPut32(p_ucUnion + 40, 16 | (ulNbChannels << 16));
		fn_vPut32(p_ucUnion + 44, SAMPLE_PCM);
	}
	free(d_ucRiff);
	return (unsigned char)(ulOffset != C_ulNoOffset);
}

/* A reference to an element of a bank of the disc */
static void fn_vReference(unsigned char *_p_ucReference)
{
	unsigned long ulReference = fn_ulGet32(_p_ucReference);

	if (ulReference != C_ulNoReference)
		fn_vPut32(_p_ucReference, ulReference + ((unsigned long)SND_C_lDCBank << 16));
}

/* The references of an event */
static void fn_vEventReferences(unsigned char *_p_ucEvent)
{
	switch (fn_ulGet32(_p_ucEvent + 4))
	{
	case EVT_SON_PLAY:
	case EVT_SON_STOP:
	case EVT_SON_PITCH:
	case EVT_SON_VOLUME:
	case EVT_SON_PAN:
	case EVT_SON_EXTRA:
		fn_vReference(_p_ucEvent + 8);
		break;
	case EVT_SON_STOP_N_GO:
	case EVT_SON_STOP_N_GO_CROSSFADE:
		fn_vReference(_p_ucEvent + 8);
		fn_vReference(_p_ucEvent + 12);
		break;
	default:
		break;
	}
}

/* The references of a resource's array, whose elements are 32-bit ones of the PC's layout; 0 when it
   leaves the arrays */
static unsigned char fn_bArrayReferences(const unsigned char *_p_ucResource, unsigned char *_p_ucArrays, unsigned long _ulArraysSize)
{
	const unsigned char *p_ucUnion = _p_ucResource + C_ulResourceUnion;
	unsigned long ulOffset = fn_ulGet32(_p_ucResource + 16);
	unsigned long ulNbElements;
	unsigned long ulElementSize;
	unsigned long ulReference = 0;
	unsigned long ulOutro = C_ulNoOffset;
	unsigned long ulElement;

	switch (fn_ulGet32(_p_ucResource + 4))
	{
	case TYPE_SEQUENCE:
		ulNbElements = fn_ulGet32(p_ucUnion + 16);
		ulElementSize = 16;
		ulReference = 12;
		break;
	case TYPE_SWITCH:
	case TYPE_SWITCH_OLD:
		ulNbElements = fn_ulGet32(p_ucUnion + 8);
		ulElementSize = 8;
		break;
	case TYPE_SPLIT:
		ulNbElements = fn_ulGet32(p_ucUnion);
		ulElementSize = 36;
		break;
	case TYPE_THEME:
		ulNbElements = fn_ulGet32(p_ucUnion + 12);
		ulElementSize = 24;
		ulOutro = fn_ulGet32(p_ucUnion + 16);
		break;
	case TYPE_RANDOM:
		ulNbElements = fn_ulGet32(p_ucUnion);
		ulElementSize = 12;
		break;
	default:
		return 0;
	}
	if (ulOffset > _ulArraysSize || ulNbElements > (_ulArraysSize - ulOffset) / ulElementSize)
		return 0;
	for (ulElement = 0; ulElement < ulNbElements; ulElement++)
		fn_vReference(_p_ucArrays + ulOffset + ulElement * ulElementSize + ulReference);
	if (ulOutro != C_ulNoOffset)
	{
		if (ulOutro > _ulArraysSize - ulOffset || _ulArraysSize - ulOffset - ulOutro < 12)
			return 0;
		fn_vReference(_p_ucArrays + ulOffset + ulOutro);
	}
	return 1;
}

/* The PC's file of a music part: its name, .apm for .wav */
static void fn_vMusicName(unsigned char *_p_ucTo, const char *_szName)
{
	char *p_cPoint;
	unsigned long ulPart;

	memset(_p_ucTo, 0, C_ulSampleNameSize);
	for (ulPart = 0; ulPart < sizeof(gs_a_stDCRenamed) / sizeof(gs_a_stDCRenamed[0]); ulPart++)
	{
		if (SDL_strcasecmp(_szName, gs_a_stDCRenamed[ulPart].szName) == 0)
		{
			SDL_strlcpy((char *)_p_ucTo, gs_a_stDCRenamed[ulPart].szFile, C_ulSampleNameSize);
			return;
		}
	}
	SDL_strlcpy((char *)_p_ucTo, _szName, C_ulSampleNameSize);
	p_cPoint = strrchr((char *)_p_ucTo, '.');
	if (p_cPoint != NULL && SDL_strcasecmp(p_cPoint, ".wav") == 0)
		memcpy(p_cPoint, ".apm", 4);
}

/* Sample resources of the built primary part: their data behind it */
static unsigned char fn_bSamples(tdstDCImage *_p_stImage, const unsigned char *_p_ucDCResources, unsigned long _ulResources,
                                 unsigned long _ulNbResources, const unsigned char *_p_ucOSB, unsigned long _ulOSBSize)
{
	unsigned long a_ulOffset[0x100];
	unsigned long a_ulSize[0x100];
	char szName[C_ulSampleNameSize];
	const unsigned char *p_ucFrom;
	unsigned char *p_ucTo;
	unsigned long ulResource;
	unsigned long ulTo;
	unsigned long ulNumber;
	unsigned long ulSamples = _p_stImage->ulSize;
	unsigned long ulSize;

	for (ulNumber = 0; ulNumber < 0x100; ulNumber++)
		a_ulOffset[ulNumber] = C_ulNoOffset;
	for (ulResource = 0; ulResource < _ulNbResources; ulResource++)
	{
		p_ucFrom = _p_ucDCResources + ulResource * C_ulDCResourceSize;
		ulTo = _ulResources + ulResource * C_ulResourceSize;
		if (fn_ulGet32(p_ucFrom + 4) != TYPE_SAMPLE)
			continue;
		if (fn_ulGet32(p_ucFrom + C_ulResourceUnion + 44) == SAMPLE_ADPCM)
		{
			memcpy(szName, p_ucFrom + C_ulSampleName, C_ulSampleNameSize - 1);
			szName[C_ulSampleNameSize - 1] = '\0';
			fn_vMusicName(_p_stImage->d_ucData + ulTo + C_ulSampleName, szName);
			if (fn_bPartOfDisc(_p_stImage, ulTo, szName))
			{
				p_ucTo = _p_stImage->d_ucData + ulTo + 16;
				fn_vPut32(p_ucTo, fn_ulGet32(p_ucTo) - ulSamples);
			}
			continue;
		}
		ulNumber = p_ucFrom[C_ulDCSampleNumber];
		if (a_ulOffset[ulNumber] == C_ulNoOffset)
			a_ulOffset[ulNumber] = fn_ulSample(_p_stImage, _p_ucOSB, _ulOSBSize, ulNumber, &a_ulSize[ulNumber]);
		if (a_ulOffset[ulNumber] == C_ulNoOffset)
			return 0;
		p_ucTo = _p_stImage->d_ucData + ulTo;
		ulSize = fn_ulGet32(p_ucFrom + 12);
		fn_vPut32(p_ucTo + 12, ulSize < a_ulSize[ulNumber] ? ulSize : a_ulSize[ulNumber]);
		fn_vPut32(p_ucTo + 16, a_ulOffset[ulNumber] - ulSamples);
	}
	return 1;
}

unsigned char *SND_fn_p_ucDCBankImage(long _lBank, unsigned long *_p_ulSize)
{
	char szPath[128];
	tdstDCImage stImage = { NULL, 0, 0 };
	unsigned char *d_ucDAT;
	unsigned char *d_ucOSB;
	unsigned char *p_ucHead;
	unsigned long ulDATSize = 0;
	unsigned long ulOSBSize = 0;
	unsigned long ulNbEvents;
	unsigned long ulDCResources;
	unsigned long ulNbResources;
	unsigned long ulDCArrays = 0;
	unsigned long ulEnd;
	unsigned long ulResources = 0;
	unsigned long ulArrays = 0;
	unsigned long ulSamples;
	unsigned long ulIndex;
	unsigned char bOk = 0;

	_lBank -= SND_C_lDCBank;
	SDL_snprintf(szPath, sizeof(szPath), C_szDCSoundFolder "BANKS/BNK_%ld.DAT", _lBank);
	d_ucDAT = fn_p_ucReadPart(szPath, 0, 0, &ulDATSize);
	SDL_snprintf(szPath, sizeof(szPath), C_szDCSoundFolder "BANKS/BNK_%ld.OSB", _lBank);
	d_ucOSB = fn_p_ucReadPart(szPath, 0, 0, &ulOSBSize);
	if (d_ucDAT != NULL && d_ucOSB != NULL && ulDATSize >= C_ulDCHeadSize && ulOSBSize >= 4 && memcmp(d_ucOSB, "SOSB", 4) == 0)
	{
		ulNbEvents = fn_ulGet32(d_ucDAT + 8);
		ulDCResources = fn_ulGet32(d_ucDAT + 12);
		ulNbResources = fn_ulGet32(d_ucDAT + 16);
		ulEnd = fn_ulGet32(d_ucDAT + 20);
		/* the files' order: head, events, resources, arrays; an element's number is 16 bits */
		if (ulNbEvents <= 0x10000UL && ulNbResources <= 0x10000UL && fn_ulGet32(d_ucDAT + 4) == C_ulDCHeadSize
		    && ulDCResources == C_ulDCHeadSize + ulNbEvents * C_ulDCEventSize && ulEnd <= ulDATSize
		    && ulDCResources + ulNbResources * C_ulDCResourceSize <= ulEnd)
		{
			ulDCArrays = ulDCResources + ulNbResources * C_ulDCResourceSize;
			ulResources = C_ulHeadSize + ulNbEvents * C_ulDCEventSize;
			ulArrays = ulResources + ulNbResources * C_ulResourceSize;
			bOk = (unsigned char)(fn_ulGrow(&stImage, ulArrays + ulEnd - ulDCArrays) == 0);
		}
		if (bOk)
		{
			memcpy(stImage.d_ucData + C_ulHeadSize, d_ucDAT + C_ulDCHeadSize, ulNbEvents * C_ulDCEventSize);
			memcpy(stImage.d_ucData + ulArrays, d_ucDAT + ulDCArrays, ulEnd - ulDCArrays);
			for (ulIndex = 0; ulIndex < ulNbEvents; ulIndex++)
				fn_vEventReferences(stImage.d_ucData + C_ulHeadSize + ulIndex * C_ulDCEventSize);
			for (ulIndex = 0; ulIndex < ulNbResources; ulIndex++)
			{
				p_ucHead = stImage.d_ucData + ulResources + ulIndex * C_ulResourceSize;
				memcpy(p_ucHead, d_ucDAT + ulDCResources + ulIndex * C_ulDCResourceSize, C_ulSampleName);
				if (fn_ulGet32(p_ucHead + 4) != TYPE_SAMPLE
				    && !fn_bArrayReferences(p_ucHead, stImage.d_ucData + ulArrays, ulEnd - ulDCArrays))
					bOk = 0;
			}
			/* the samples start at a multiple of 4 */
			bOk = (unsigned char)(bOk && fn_ulGrow(&stImage, 0) != C_ulNoOffset);
			ulSamples = stImage.ulSize;
			bOk = (unsigned char)(bOk && fn_bSamples(&stImage, d_ucDAT + ulDCResources, ulResources, ulNbResources, d_ucOSB, ulOSBSize));
			if (bOk)
			{
				p_ucHead = stImage.d_ucData;
				fn_vPut32(p_ucHead + 4, C_ulHeadSize);
				fn_vPut32(p_ucHead + 8, ulNbEvents);
				fn_vPut32(p_ucHead + 12, ulResources);
				fn_vPut32(p_ucHead + 16, ulNbResources);
				/* MPEG and MIDI none, the samples, then ADPCM and streams none */
				fn_vPut32(p_ucHead + 20, ulSamples);
				fn_vPut32(p_ucHead + 24, ulSamples);
				fn_vPut32(p_ucHead + 28, ulSamples);
				fn_vPut32(p_ucHead + 32, stImage.ulSize);
				fn_vPut32(p_ucHead + 36, stImage.ulSize);
				fn_vPut32(p_ucHead + 40, stImage.ulSize);
			}
		}
	}
	free(d_ucDAT);
	free(d_ucOSB);
	if (!bOk)
	{
		SDL_Log("DCBnk: bank %ld cannot be read", _lBank);
		free(stImage.d_ucData);
		return NULL;
	}
	*_p_ulSize = stImage.ulSize;
	return stImage.d_ucData;
}

void SND_fn_vSetDCLanguage(const char *_szLanguage)
{
	SDL_strlcpy(gs_szDCLanguage, _szLanguage, sizeof(gs_szDCLanguage));
}
