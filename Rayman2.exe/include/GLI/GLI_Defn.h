#ifndef __GLI_DEFN_MIRROR_H__
#define __GLI_DEFN_MIRROR_H__

#define GLI_C_lIsNotWired							4
#define GLI_C_lIsNotDrawingSuperObjectBoundingVolume 2048
#define GLI_C_lCameraIsUnderWater					131072
#define GLI_C_lNotHideWhatIsUnderWater				0x100000

#define ISI_tdxColorCompFac 256.f
#define ISI_tdxColorCompMax 32767
#define ISI_tdxColorCompMin -32768

typedef short ISI_tdxColorComp;

typedef struct ISI_tdstColor_
{
  ISI_tdxColorComp xRed;
  ISI_tdxColorComp xGreen;
  ISI_tdxColorComp xBlue;
  ISI_tdxColorComp xAlpha;
}ISI_tdstColor;

#endif
