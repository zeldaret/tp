// TODO: Refactor all extern "C" so you aren't fixing this at link time xD
#include "dolphin/types.h"
#include "rainfall/render/rf/renderer.h"

extern "C" {

bool g_rfSkipDLTevColorReg1 = false;

// Refactor as clean Rainfall feature

void rfDLTexImageAddr(u32 texIdx, u32 bpData)
{
	(void)texIdx;
	(void)bpData;
}

void rfDLTexImageDims(u32 texIdx, u16 width, u16 height, u8 format)
{
	(void)texIdx;
	(void)width;
	(void)height;
	(void)format;
}

// TODO: Refactor as clean Rainfall features OR move to their respective repository

bool pcMirrorModeIsActive(void)
{
	return rainfall::renderer::isMirrorModeEnabled();
}

}

bool pcFreecamIsEnabled(void)
{
	return false;
}

bool pcFreecamIsMenuFocused(void)
{
	return false;
}
