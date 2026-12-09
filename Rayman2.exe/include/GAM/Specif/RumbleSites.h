/*
 =======================================================================================
  Name        : RumbleSites.h
  Description : Gamepad rumble: where the Dreamcast scripts call the vibration request, at
                the PC's places (RAYMAN2_RUMBLE, GAM/Specif/Rumble.c; included there only)

  Generated from the Dreamcast data and a dump of the PC trees (numbers only). Per site: the
  model, the script (intelligence, reflex or macro), behaviour or macro index, rule, fix or
  level, the PC tree's node count, the node the call goes before, its depth, and its
  argument nodes (depth below the call, node type, value in PC numbering).
 =======================================================================================
 */
/* generated: the vibration calls of the Dreamcast scripts at their PC places */
static const GAM_tdstRumbleNode gs_a_stRumbleNode[] =
{
    { 1, 12, 0x0000002D }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x00000028 }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x00000032 }, { 1, 12, 0x00000003 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x00000032 }, { 1, 12, 0x00000001 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x00000032 }, { 1, 12, 0x00000007 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000006 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x00000032 }, { 1, 12, 0x00000007 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000002D }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000001E }, { 1, 3, 0x00000013 }, { 2, 2, 0x00000002 }, { 3, 2, 0x00000001 }, { 4, 13, 0x3F800000 }, { 4, 2, 0x00000003 }, { 5, 11, 0x00000023 }, { 5, 13, 0x44BB8000 }, { 3, 13, 0x40E00000 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x00000028 }, { 1, 12, 0x00000001 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000004F }, { 1, 12, 0x00000007 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000004F }, { 1, 12, 0x00000007 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000000 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000003 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000002D }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000002D }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000003 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000002 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x00000028 }, { 1, 12, 0x00000005 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x00000028 }, { 1, 12, 0x00000003 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000001E }, { 1, 12, 0x00000004 }, { 1, 12, 0x00000000 },
    { 1, 12, 0x0000003C }, { 1, 12, 0x00000001 }, { 1, 12, 0x00000001 },
    { 1, 12, 0x0000000F }, { 1, 12, 0x00000007 }, { 1, 12, 0x00000000 },
};
static const GAM_tdstRumbleSite gs_a_stRumbleSite[] =
{
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 4, 0, 1, 254, 35, 2, 0, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 4, 0, 1, 254, 73, 5, 3, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 4, 0, 1, 254, 104, 4, 6, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 4, 0, 1, 254, 121, 2, 9, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 14, 0, 1, 699, 420, 2, 12, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 14, 0, 1, 699, 575, 2, 15, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 14, 0, 1, 699, 653, 2, 18, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 17, 0, 1, 30, 19, 3, 21, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 21, 0, 1, 105, 30, 3, 24, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 23, 0, 1, 78, 57, 3, 27, 10 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 25, 0, 1, 50, 0, 1, 37, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 39, 0, 1, 112, 3, 2, 40, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleIntel, 39, 0, 1, 112, 98, 1, 43, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleMacro, 7, 0, 1, 49, 0, 1, 46, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleMacro, 30, 0, 1, 13, 4, 2, 49, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleMacro, 38, 0, 1, 17, 13, 2, 52, 3 },
    { "YLT_RaymanModel", GAM_C_ucRumbleMacro, 61, 0, 1, 26, 10, 1, 55, 3 },
    { "GRP_Toile_Trampoline", GAM_C_ucRumbleIntel, 0, 0, 0, 70, 23, 2, 58, 3 },
    { "MIC_Obus_Complexe", GAM_C_ucRumbleIntel, 5, 0, 0, 179, 0, 1, 61, 3 },
    { "MIC_Obus_Complexe", GAM_C_ucRumbleIntel, 11, 0, 0, 108, 59, 2, 64, 3 },
    { "MIC_Obus_Complexe", GAM_C_ucRumbleMacro, 7, 0, 0, 32, 12, 2, 67, 3 },
    { "MIC_Obus_Complexe", GAM_C_ucRumbleMacro, 8, 0, 0, 11, 2, 1, 70, 3 },
    { "MIC_Obus_Complexe", GAM_C_ucRumbleMacro, 19, 0, 0, 190, 101, 4, 73, 3 },
    { "SUN_Rhop_MK1", GAM_C_ucRumbleReflex, 2, 0, 0, 43, 0, 1, 76, 3 },
};
