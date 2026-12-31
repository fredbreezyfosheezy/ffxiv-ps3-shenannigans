#ifndef __RSXUTIL_H__
#define __RSXUTIL_H__

#include <ppu-types.h>
#include <rsx/rsx.h>
#include "local.h"


#define DEFUALT_CB_SIZE						0x200000		// 512Kb default command buffer size
#define HOST_STATE_CB_SIZE					0x10000		// 64Kb state command buffer size (used for resetting certain default states)
#define HOST_ADDR_ALIGNMENT					(1024*1024)
#define HOSTBUFFER_SIZE				        (32*1024*1024)

#define FRAME_BUFFER_COUNT					3

extern gcmContextData *context;
// Waits until the RSX has done all it was given. rsxFinish takes a number and looks for it; with the number of the time
// before it finds that one at once and does not wait at all.
static void waitRsx(){static u32 turn=1;rsxFinish(context,++turn);}

extern u32 curr_fb;

extern u32 display_width;
extern u32 display_height;

extern u32 depth_pitch;
extern u32 depth_offset;
extern u32 *depth_buffer;

extern u32 color_pitch;
extern u32 color_offset[FRAME_BUFFER_COUNT];
extern u32 *color_buffer[FRAME_BUFFER_COUNT];

extern f32 aspect_ratio;

void setRenderTarget(u32 index);
// Draws somewhere else: into a picture of 8 bits a colour, or, with color -1, only how deep things are, 16 bits each. Both lie in the
// memory of the RSX and their rows follow each other in a whole number of 64 bytes. A picture borrows the depth of the screen,
// which should not be looked at or written then.
void setPictureTarget(u32 offset, u32 pitch, u32 width, u32 height);
void setDepthTarget(u32 offset, u32 pitch, u32 width, u32 height);
// The picture before it is finished, as large as the screen, with alpha. For setTiles it is one more of its buffers.
extern u32 scene_offset;
void setSceneTarget();
void init_screen(void *host_addr,u32 size);
void flip();
// Which of the two waits for the other: whether the RSX has nothing left to do, and for how many millionths of a second flip() has
// waited for it.
bool rsxIdle();
// For how many turns of the screen a picture stays at least: 1 is up to 60 pictures a second, 2 is up to 30.
extern u32 eachFor;
extern u32 waited;
// The RSX's own help with what is hidden, and memory laid out in tiles, which it reads faster. On from the start. Can be
// turned off to see what they are worth. Only between two pictures, after waitRsx().
// pressed: whether the RSX may keep the depth in a shorter form, which it reads and writes faster, but which nothing else can read.
void setTiles(bool on, bool pressed = true);

#endif
