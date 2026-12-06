#ifndef GAM_STRUCTUR_SPECIF_ELEM_3D_H
#define GAM_STRUCTUR_SPECIF_ELEM_3D_H

typedef struct tdstElement3d_
{

	unsigned short wElement : 15;
	unsigned short bf1ActiveStatus : 1;
	unsigned char ucChannelNumber;
	tdeTypeOfElement eTypeOfElement;
	unsigned char ucTransparency;
} tdstElement3d;

#endif
