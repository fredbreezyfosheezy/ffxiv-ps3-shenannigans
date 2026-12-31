#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>
#include <ppu-types.h>

#include <sysutil/video.h>
#include <lv2/systime.h>


#include "rsxutil.h"

#define GCM_LABEL_INDEX		255

videoResolution vResolution;
gcmContextData *context = NULL;

u32 curr_fb = 0;
u32 first_fb = 1;

u32 display_width;
u32 display_height;

u32 depth_pitch;
u32 depth_offset;
u32 *depth_buffer;

u32 color_pitch;
u32 color_offset[FRAME_BUFFER_COUNT];
u32 *color_buffer[FRAME_BUFFER_COUNT];

f32 aspect_ratio;

static u32 sResolutionIds[] = {
    VIDEO_RESOLUTION_720,
    VIDEO_RESOLUTION_480,
    VIDEO_RESOLUTION_576
};
static size_t RESOLUTION_ID_COUNT = sizeof(sResolutionIds)/sizeof(u32);

static u32 sLabelVal = 1;


static void waitFinish()
{
	rsxSetWriteBackendLabel(context,GCM_LABEL_INDEX,sLabelVal);

	rsxFlushBuffer(context);

	while(*(vu32*)gcmGetLabelAddress(GCM_LABEL_INDEX)!=sLabelVal)
		usleep(30);

	++sLabelVal;
}

static void waitRSXIdle()
{
	rsxSetWriteBackendLabel(context,GCM_LABEL_INDEX,sLabelVal);
	rsxSetWaitLabel(context,GCM_LABEL_INDEX,sLabelVal);

	++sLabelVal;

	waitFinish();
}

void initVideoConfiguration()
{
    s32 rval = 0;
    s32 resId = 0;

    for (size_t i=0;i < RESOLUTION_ID_COUNT;i++) {
        rval = videoGetResolutionAvailability(VIDEO_PRIMARY, sResolutionIds[i], VIDEO_ASPECT_AUTO, 0);
        if (rval != 1) continue;

        resId = sResolutionIds[i];
        rval = videoGetResolution(resId, &vResolution);
        if(!rval) break;
    }

    if(rval) {
        printf("Error: videoGetResolutionAvailability failed. No usable resolution.\n");
        exit(1);
    }

    videoConfiguration config = {
        (u8)resId,
        VIDEO_BUFFER_FORMAT_XRGB,
        VIDEO_ASPECT_AUTO,
        {0,0,0,0,0,0,0,0,0},
        (u32)vResolution.width*4
    };

    rval = videoConfigure(VIDEO_PRIMARY, &config, NULL, 0);
    if(rval) {
        printf("Error: videoConfigure failed.\n");
        exit(1);
    }

    videoState state;

    rval = videoGetState(VIDEO_PRIMARY, 0, &state);
    switch(state.displayMode.aspect) {
        case VIDEO_ASPECT_4_3:
            aspect_ratio = 4.0f/3.0f;
            break;
        case VIDEO_ASPECT_16_9:
            aspect_ratio = 16.0f/9.0f;
            break;
        default:
            printf("unknown aspect ratio %x\n", state.displayMode.aspect);
            aspect_ratio = 16.0f/9.0f;
            break;
    }

    display_height = vResolution.height;
    display_width = vResolution.width;
}

u32 scene_offset;

static void setTarget(u32 format, u32 target, u32 offset, u32 pitch, u32 depthFormat, u32 depthOffset, u32 depthPitch, u32 width, u32 height)
{
	gcmSurface sf;

	sf.colorFormat		= format;
	sf.colorTarget		= target;
	sf.colorLocation[0]	= GCM_LOCATION_RSX;
	sf.colorOffset[0]	= offset;
	sf.colorPitch[0]	= pitch;

	sf.colorLocation[1]	= GCM_LOCATION_RSX;
	sf.colorLocation[2]	= GCM_LOCATION_RSX;
	sf.colorLocation[3]	= GCM_LOCATION_RSX;
	sf.colorOffset[1]	= 0;
	sf.colorOffset[2]	= 0;
	sf.colorOffset[3]	= 0;
	sf.colorPitch[1]	= 64;
	sf.colorPitch[2]	= 64;
	sf.colorPitch[3]	= 64;

	sf.depthFormat		= depthFormat;
	sf.depthLocation	= GCM_LOCATION_RSX;
	sf.depthOffset		= depthOffset;
	sf.depthPitch		= depthPitch;

	sf.type				= GCM_SURFACE_TYPE_LINEAR;
	sf.antiAlias		= GCM_SURFACE_CENTER_1;

	sf.width			= width;
	sf.height			= height;
	sf.x				= 0;
	sf.y				= 0;

	rsxSetSurface(context,&sf);
}

void setRenderTarget(u32 index)
{
	setTarget(GCM_SURFACE_X8R8G8B8, GCM_SURFACE_TARGET_0, color_offset[index], color_pitch, GCM_SURFACE_ZETA_Z24S8, depth_offset, depth_pitch, display_width, display_height);
}

void setSceneTarget()
{
	setTarget(GCM_SURFACE_A8R8G8B8, GCM_SURFACE_TARGET_0, scene_offset, color_pitch, GCM_SURFACE_ZETA_Z24S8, depth_offset, depth_pitch, display_width, display_height);
}

void setPictureTarget(u32 offset, u32 pitch, u32 width, u32 height)
{
	setTarget(GCM_SURFACE_A8R8G8B8, GCM_SURFACE_TARGET_0, offset, pitch, GCM_SURFACE_ZETA_Z24S8, depth_offset, depth_pitch, width, height);
}

void setDepthTarget(u32 offset, u32 pitch, u32 width, u32 height)
{
	setTarget(GCM_SURFACE_R5G5B5, GCM_SURFACE_TARGET_NONE, 0, 64, GCM_SURFACE_ZETA_Z16, offset, pitch, width, height); // Five, six and five bits, whatever its name says: as many as the depth has, if there were colours.
}

static u32 color_size, depth_size;

void setTiles(bool on, bool pressed)
{
	enum { Depth = FRAME_BUFFER_COUNT, Scene };
	for (u32 i=0;i <= Scene;i++) {
		if (!on) { gcmUnbindTile(i); continue; }
		const bool depth = i == Depth;
		const s32 a = gcmSetTileInfo(i, GCM_LOCATION_RSX, depth ? depth_offset : i == Scene ? scene_offset : color_offset[i], depth ? depth_size : color_size, depth ? depth_pitch : color_pitch,
			depth && pressed ? GCM_COMPMODE_Z32_SEPSTENCIL : GCM_COMPMODE_DISABLED, 0, depth ? 2 : 0);
		const s32 b = gcmBindTile(i);
		if (a || b) printf("VIEW tile %u: %08x %08x\n", i, (u32)a, (u32)b);
	}
}

// At most 30 pictures a second. Only waiting in the main processor would show some for one turn of the screen and some for three,
// because the RSX does not take equally long for each. So a gate stands before the flip: the RSX goes through when it is 1 and
// shuts it behind itself, and the screen opens it again one turn before the picture has been there long enough.
#define GATE_LABEL_INDEX	252

u32 eachFor = 1;
static vu32 *gate = NULL;
static vu32 turns = 0, shut = 0;

static void turned(const u32 head)
{
	turns++;
	if (*gate) shut = 0;
	else if (++shut >= eachFor) shut = 0, *gate = 1;
}

void init_screen(void *host_addr,u32 size)
{
    u32 zs_depth = 4;
    u32 color_depth = 4;

	rsxInit(&context,DEFUALT_CB_SIZE,size,host_addr);

	initVideoConfiguration();

	waitRSXIdle();

	gcmSetFlipMode(GCM_FLIP_VSYNC);
	gate = (vu32*)gcmGetLabelAddress(GATE_LABEL_INDEX), *gate = 1;
	gcmSetVBlankHandler(turned);

	// As in PSL1GHT's sample rsxtest_tile. The part that finds hidden points early looks after squares of 64 points, so
	// there is room for whole ones.
	color_pitch = gcmGetTiledPitchSize(display_width*color_depth);
	depth_pitch = gcmGetTiledPitchSize(display_width*zs_depth);
	const u32 rows = (display_height + 63) & ~63u;
	auto whole = [](u32 v) { return (v + GCM_TILE_ALIGN_SIZE - 1) & ~u32(GCM_TILE_ALIGN_SIZE - 1); };
	color_size = whole(rows*color_pitch), depth_size = whole(rows*depth_pitch);

	for (u32 i=0;i < FRAME_BUFFER_COUNT;i++) {
		color_buffer[i] = (u32*)rsxMemalign(GCM_TILE_ALIGN_OFFSET,color_size);
		rsxAddressToOffset(color_buffer[i],&color_offset[i]);
		gcmSetDisplayBuffer(i,color_offset[i],color_pitch,display_width,display_height);
	}

	rsxAddressToOffset(rsxMemalign(GCM_TILE_ALIGN_OFFSET,color_size),&scene_offset);

	depth_buffer = (u32*)rsxMemalign(GCM_TILE_ALIGN_OFFSET, depth_size);
	rsxAddressToOffset(depth_buffer,&depth_offset);
	setTiles(true);
	gcmSetZcull(0, depth_offset, (display_width + 63) & ~63u, rows, 0, GCM_ZCULL_Z24S8, GCM_SURFACE_CENTER_1, GCM_ZCULL_LESS, GCM_ZCULL_LONES, GCM_SCULL_SFUNC_LESS, 1, 0xff);

}

// Three pictures in turn: one on the screen, one that waits for the screen, one that is being made. So a picture that
// comes a little late costs that little, and not a whole turn of the screen. The RSX may begin with the third as soon as
// the first has left the screen, which is when the flip before the last one is through. The main processor is never more
// than one picture ahead, which also keeps the three buffers of a bent body apart.
#define FRAME_LABEL_INDEX	254

static u32 made = 0;
u32 waited = 0;

// Whether the RSX is through with every picture it was given.
bool rsxIdle() { return made && *(vu32*)gcmGetLabelAddress(FRAME_LABEL_INDEX) == made; }

void flip()
{
	if (first_fb) *(vu32*)gcmGetLabelAddress(FRAME_LABEL_INDEX) = 0;
	else gcmSetWaitFlip(context);
	if (eachFor > 1 && turns) rsxSetWaitLabel(context,GATE_LABEL_INDEX,1), rsxSetWriteCommandLabel(context,GATE_LABEL_INDEX,0); // Not before the screen has been heard of once, or nobody would open it.
	gcmSetFlip(context,curr_fb);
	rsxSetWriteBackendLabel(context,FRAME_LABEL_INDEX,++made);
	rsxFlushBuffer(context);

	curr_fb = (curr_fb + 1) % FRAME_BUFFER_COUNT;
	setRenderTarget(curr_fb);

	first_fb = 0;
	const s64 before = sysGetSystemTime();
	while (made - *(vu32*)gcmGetLabelAddress(FRAME_LABEL_INDEX) > 1) usleep(60);
	waited += sysGetSystemTime() - before;
}
