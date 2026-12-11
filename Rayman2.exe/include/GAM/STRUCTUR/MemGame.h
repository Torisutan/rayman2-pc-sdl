#ifndef __MemGame_H__
#define __MemGame_H__

enum e_ucGameStaticBlocks
{
 E_ucFirstMemoryBlock = 0,
 E_ucFirstFixMemoryBlock    = E_ucFirstMemoryBlock,
	E_ucGameFixMemory          = E_ucFirstFixMemoryBlock,

 E_ucLastFixMemoryBlock     = E_ucGameFixMemory,

 E_ucFirstLevelMemoryBlock,
 E_ucGameLevelMemory       = E_ucFirstLevelMemoryBlock,

 E_ucLastLevelMemoryBlock  = E_ucGameLevelMemory,

 E_ucLastMemoryBlock = E_ucLastLevelMemoryBlock,
	E_ucGameMaxBlocksNb
};

#endif
