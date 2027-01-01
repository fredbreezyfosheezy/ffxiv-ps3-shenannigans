// Runs the PS3 viewer without a PS3: the same main.cpp, compiled for a big-endian PowerPC and run in qemu-ppc64, with
// these stand-ins for the functions of the RSX. They draw slowly and exactly what they are told, so a wrong offset,
// matrix or state shows. What the shaders do is written out here by hand after map.vcg and map.fcg.
#include <map>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <algorithm>
#include <vector>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include "../rsxutil.h"
typedef float V[4];
gcmContextData *context; u32 curr_fb, display_width = 1280, display_height = 720, depth_pitch, depth_offset, *depth_buffer, color_pitch = 1280 * 4, color_offset[FRAME_BUFFER_COUNT], *color_buffer[FRAME_BUFFER_COUNT]; u32 scene_offset; f32 aspect_ratio = 16.f / 9;
static std::vector<float> depth;
static std::vector<u8> pool(260u << 20); static u32 used = 128;
static std::map<std::string, std::vector<float>> constant;
struct Attribute { u32 at; u8 stride, count, type; } static attribute[16];
static gcmTexture unit[16];
static struct { u32 cull, side, front, blend, test, ref, func, dfc, sfc, dfa, sfa, write, offset, ztest, mask; float factor, units, scale[4], shift[4]; int x, y, w, h; } state;
static struct { u32 at, pitch; int w, h; bool deep, screen, alpha; } target; // Where it is drawn to: how deep only, or colours; as large as the screen and with its depth; alpha kept
static long wrong;
static void check(bool ok, const char *what) { if (!ok && wrong++ < 10) printf("DESK wrong: %s\n", what); }
extern "C" { u8 mapVertexShader[4], nearVertexShader[4], mapFragmentShader[4], plainFragmentShader[4], edgedFragmentShader[4], nearFragmentShader[4], portraitFragmentShader[4], nearedgedFragmentShader[4], nearlayeredFragmentShader[4], domeVertexShader[4], domeFragmentShader[4], cloudVertexShader[4], cloudFragmentShader[4], mapShadeVertexShader[4], nearShadeVertexShader[4], mapShadeFragmentShader[4], plainShadeFragmentShader[4], edgedShadeFragmentShader[4], nearShadeFragmentShader[4], portraitShadeFragmentShader[4], nearedgedShadeFragmentShader[4], nearlayeredShadeFragmentShader[4], mapLampVertexShader[4], nearLampVertexShader[4], mapLampFragmentShader[4], plainLampFragmentShader[4], edgedLampFragmentShader[4], nearLampFragmentShader[4], portraitLampFragmentShader[4], nearedgedLampFragmentShader[4], nearlayeredLampFragmentShader[4], mapBothVertexShader[4], nearBothVertexShader[4], mapBothFragmentShader[4], plainBothFragmentShader[4], edgedBothFragmentShader[4], nearBothFragmentShader[4], portraitBothFragmentShader[4], nearedgedBothFragmentShader[4], nearlayeredBothFragmentShader[4], plainThinFragmentShader[4], edgedThinFragmentShader[4], mapThinFragmentShader[4], plainBoththinFragmentShader[4], edgedBoththinFragmentShader[4], mapBoththinFragmentShader[4], plainRichFragmentShader[4], edgedRichFragmentShader[4], mapRichFragmentShader[4], plainRichthinFragmentShader[4], edgedRichthinFragmentShader[4], mapRichthinFragmentShader[4], nearRichFragmentShader[4], portraitRichFragmentShader[4], nearedgedRichFragmentShader[4], nearlayeredRichFragmentShader[4], plainWholeFragmentShader[4], edgedWholeFragmentShader[4], mapWholeFragmentShader[4], plainWholethinFragmentShader[4], edgedWholethinFragmentShader[4], mapWholethinFragmentShader[4], nearWholeFragmentShader[4], portraitWholeFragmentShader[4], nearedgedWholeFragmentShader[4], nearlayeredWholeFragmentShader[4], creaseFragmentShader[4], layFragmentShader[4], castVertexShader[4], castFragmentShader[4], postVertexShader[4], smallFragmentShader[4], softFragmentShader[4], lensFragmentShader[4], moveVertexShader[4], moveFragmentShader[4], uiVertexShader[4], uiFragmentShader[4], glowVertexShader[4], glowFragmentShader[4];
enum { Given = 234u << 20 }; // What the console gives to a program that says it was made for system 1.92, as PSL1GHT's do
s32 gcmGetConfiguration(gcmConfiguration *c) { memset(c, 0, sizeof *c), c->localSize = Given; return 0; }
void *rsxMemalign(u32 a, u32 n) { used = (used + a - 1) & ~(a - 1); if (used + n > Given - 65536) return nullptr; void *p = &pool[used]; used += n; return p; }
void rsxFree(void *p) { u32 at = (u8 *)p - pool.data(); check(at < used, "free"); used = at; } // The viewer frees the last one only.
s32 gcmAddressToOffset(const void *p, u32 *o) { *o = (const u8 *)p - pool.data(); return 0; }
void rsxVertexProgramGetUCode(const rsxVertexProgram *, void **c, u32 *n) { static u8 u[64]; *c = u, *n = 64; }
void rsxFragmentProgramGetUCode(const rsxFragmentProgram *, void **c, u32 *n) { static u32 u[32]; *c = u, *n = 128; }
const u32 *rsxFragmentProgramGetConstOffsets(const rsxFragmentProgram *, const rsxProgramConst *c, u32 *n) { static const u32 at[4] = {32, 64, 96, 112}; const char *s = (const char *)c; *n = 1; return &at[!strcmp(s, "sunlight") ? 0 : !strcmp(s, "below") ? 1 : !strcmp(s, "rise") ? 2 : 3]; }
rsxProgramConst *rsxVertexProgramGetConst(const rsxVertexProgram *, const char *n) { return (rsxProgramConst *)strdup(n); }
s32 rsxFragmentProgramGetAttribIndex(const rsxFragmentProgram *, const char *n) { return !strcmp(n, "base") ? 0 : !strcmp(n, "second") ? 1 : !strcmp(n, "mask") ? 2 : !strcmp(n, "bump") ? 3 : !strcmp(n, "bump2") ? 4 : !strcmp(n, "shine") ? 5 : !strcmp(n, "cast") ? 6 : !strcmp(n, "bright") ? 7 : !strcmp(n, "folk") ? 8 : -1; }
void rsxSetVertexProgramParameter(gcmContextData *, const rsxVertexProgram *, const rsxProgramConst *c, const f32 *v) { constant[(const char *)c].assign(v, v + 4); }
extern const void *cornersNow, *programNow; void rsxLoadVertexProgram(gcmContextData *, const rsxVertexProgram *p, const void *) { cornersNow = p; }
rsxProgramConst *rsxFragmentProgramGetConst(const rsxFragmentProgram *, const char *n) { return (rsxProgramConst *)strdup(n); }
static std::map<std::string, std::vector<float>> held; // The light stands in the near programs, its halves the other way round. It is read from where the program lies.
void rsxLoadFragmentProgramLocation(gcmContextData *, const rsxFragmentProgram *f, u32 at, u32) {
	programNow = f; check(at % 64 == 0, "a fragment program begins at a multiple of 64");
	const char *const names[4] = {"sunlight", "below", "rise", "glowing"}; static const int places[4] = {32, 64, 96, 112};
	for (int i = 0; i < 4; i++) { std::vector<float> &h = held[names[i]]; h.resize(3); for (int k = 0; k < 3; k++) { u32 v; memcpy(&v, &pool[at + places[i] + 4 * k], 4); v = v >> 16 | v << 16; memcpy(&h[k], &v, 4); } }
}
void rsxSetZCullControl(gcmContextData *, u8, u8) {} void rsxSetZCullEnable(gcmContextData *, u32, u32) {}
void rsxLoadTexture(gcmContextData *, u8 i, const gcmTexture *t) { unit[i] = *t; check(!(t->offset & 127), "texture not on 128"); check(t->mipmap && t->width && t->height, "texture size"); }
void rsxTextureControl(gcmContextData *, u8, u32 on, u16, u16, u8) { check(on, "texture off"); }
void rsxTextureFilter(gcmContextData *, u8, u16, u8, u8, u8) {} void rsxTextureWrapMode(gcmContextData *, u8, u8, u8, u8, u8, u8, u8) {}
void rsxInvalidateVertexCache(gcmContextData *) {} void rsxInvalidateTextureCache(gcmContextData *, u32) {}
void rsxSetColorMask(gcmContextData *, u32 v) { state.mask = v; } void rsxSetColorMaskMrt(gcmContextData *, u32) {} void rsxSetShadeModel(gcmContextData *, u32) {}
void rsxSetViewport(gcmContextData *, u16, u16, u16, u16, f32, f32, const f32 *a, const f32 *b) { memcpy(state.scale, a, 16), memcpy(state.shift, b, 16); } void rsxSetScissor(gcmContextData *, u16 x, u16 y, u16 w, u16 h) { state.x = x, state.y = y, state.w = w, state.h = h; }
void rsxSetWriteBackendLabel(gcmContextData *, u8, u32) {} void rsxSetWaitLabel(gcmContextData *, u8, u32) {} void rsxSetViewportClip(gcmContextData *, u8, u16, u16) {}
void rsxSetDepthTestEnable(gcmContextData *, u32 v) { state.ztest = v; } void rsxSetDepthFunc(gcmContextData *, u32 f) { check(f == GCM_LEQUAL, "depth"); } void rsxSetDepthWriteEnable(gcmContextData *, u32 v) { state.write = v; }
void rsxSetFrontFace(gcmContextData *, u32 v) { state.front = v; } void rsxSetCullFace(gcmContextData *, u32 v) { state.side = v; } void rsxSetCullFaceEnable(gcmContextData *, u32 v) { state.cull = v; }
void rsxSetBlendEnable(gcmContextData *, u32 v) { state.blend = v; } void rsxSetBlendEquation(gcmContextData *, u16, u16) {} void rsxSetBlendFunc(gcmContextData *, u16 a, u16 b, u16 c, u16 d) { state.sfc = a, state.dfc = b, state.sfa = c, state.dfa = d; }
void rsxSetAlphaTestEnable(gcmContextData *, u32 v) { state.test = v; } void rsxSetAlphaFunc(gcmContextData *, u32 f, u32 r) { state.func = f, state.ref = r; }
void rsxSetPolygonOffsetFillEnable(gcmContextData *, u32 v) { state.offset = v; } void rsxSetPolygonOffset(gcmContextData *, f32 f, f32 u) { state.factor = f, state.units = u; }
static u32 clear; void rsxSetClearColor(gcmContextData *, u32 c) { clear = c; } void rsxSetClearDepthStencil(gcmContextData *, u32) {}
void rsxClearSurface(gcmContextData *, u32) {
	if (target.deep) { for (int y = state.y; y < state.y + state.h; y++) memset(&pool[target.at + y * target.pitch + 2 * state.x], 255, 2 * state.w); return; }
	for (u32 i = 0; i < display_width * display_height; i++) memcpy(&pool[target.at + 4 * i], &clear, 4); depth.assign(display_width * display_height, 2.f);
}
void rsxBindVertexArrayAttrib(gcmContextData *, u8 a, u16, u32 at, u8 stride, u8 n, u8 type, u8) { attribute[a] = {at, stride, n, type}; }
u32 ioPadSetActDirect(u32, padActParam *) { return 0; }
s32 ioPadInit(u32) { return 0; } s32 ioPadEnd() { return 0; } 
// With -DTHEN_FLY somebody walks, changes the map, flies, lands, goes to the next spot and quits.
s32 ioPadGetData(u32, padData *d) {
#ifdef THEN_FLY
    static int call = 0; call++;
    d->len = 24, d->ANA_L_H = d->ANA_R_H = d->ANA_R_V = 128, d->ANA_L_V = 0;
    // What is pressed, a letter for every four pictures, held for two of them: arrows U D L R, cross X, circle O, start S, triangle T, square Q, select E, R2 2. A dot is a pause.
    static const char usual[] = "RX.O.SDDDDDDDDDDX" "DRRRDRRRDRRR" "S" // Aims at somebody, Support Desk: the time, the weather, who he is
        "T2222O" "Q..XX..Q" "XXXXXXXOOOO" "E..E" "h1.....1.f2.." // The large map; flying, to the next spots, landing; talking; everything away; running on by himself, and the view behind him
        "SDDDDDDDDXDX....X...XX.OO" // Teleport, to the next map; whoever is near
        "SDDDDDDDDXXDX....SDDDDDDDDDXUX...." "SDDDDDDDDDDDXXDXDXXOO" // Teleport, to another place of it; back to where one comes in; Configuration
        "OOOOOO" "SDDDDDDDDDDDDXUX......"; // Out of any talk, for the levemete asks something; Exit Game
    // Another one can be given: DESK_SCRIPT. There h lets go of the stick, f pushes it forward again, A is R1 and 1 is L1.
    static const char *const script = getenv("DESK_SCRIPT") ? getenv("DESK_SCRIPT") : usual; static const int long_ = strlen(script); static bool halt = false;
    const int step = call / 4; char key = step < long_ && call % 4 < 2 ? script[step] : '.'; if (key == 'h' || key == 'f') halt = key == 'h', key = '.'; if (halt) d->ANA_L_V = 128;
    if (key != '.' && call % 4 == 0) printf("DESK %d: %c\n", call, key);
    if (step > long_ + 300) { printf("DESK wrong: the buttons are used up and it still runs\n"); fflush(stdout); _Exit(1); }
    (key == 'U' ? d->BTN_UP : key == 'D' ? d->BTN_DOWN : key == 'L' ? d->BTN_LEFT : key == 'R' ? d->BTN_RIGHT : key == 'X' ? d->BTN_CROSS : key == 'O' ? d->BTN_CIRCLE : key == 'S' ? d->BTN_START : key == 'T' ? d->BTN_TRIANGLE : key == 'Q' ? d->BTN_SQUARE : key == 'E' ? d->BTN_SELECT : key == 'A' ? d->BTN_R1 : key == '1' ? d->BTN_L1 : d->BTN_R2) = key != '.';
    return 0;
#else
    return -1;
#endif
}
s32 sysUtilRegisterCallback(s32, sysutilCallback, void *) { return 0; } s32 sysUtilUnregisterCallback(s32) { return 0; } s32 sysUtilCheckCallback() { return 0; }
void rsxFinish(gcmContextData *, u32) {} void rsxFlushBuffer(gcmContextData *) {} }
#include <time.h>
extern "C" s64 sysGetSystemTime() { static const bool real = getenv("DESK_REAL"); if (real) { timespec n; clock_gettime(CLOCK_MONOTONIC, &n); return n.tv_sec * 1000000ll + n.tv_nsec / 1000; } static s64 t; return t += getenv("DESK_SLOW") ? 8000 : 1000; }
void init_screen(void *, u32) { for (int i = 0; i < FRAME_BUFFER_COUNT; i++) color_buffer[i] = (u32 *)rsxMemalign(65536, 1280 * 768 * 4), gcmAddressToOffset(color_buffer[i], &color_offset[i]); gcmAddressToOffset(rsxMemalign(65536, 1280 * 768 * 4), &scene_offset); gcmAddressToOffset(rsxMemalign(65536, 1280 * 768 * 4), &depth_offset); }
void setRenderTarget(u32 i) { target = {color_offset[i], color_pitch, 1280, 720, false, true, false}; } void setSceneTarget() { target = {scene_offset, color_pitch, 1280, 720, false, true, true}; }
void setPictureTarget(u32 at, u32 pitch, u32 w, u32 h) { target = {at, pitch, int(w), int(h), false, false, true}; check(!(at & 63) && !(pitch & 63), "a picture to draw into"); } void setDepthTarget(u32 at, u32 pitch, u32 w, u32 h) { target = {at, pitch, int(w), int(h), true, false, false}; check(!(at & 63) && !(pitch & 63), "depth to draw into"); }
u32 waited = 0, eachFor = 1; bool rsxIdle() { return false; } long flips = 0; void flip() { curr_fb = (curr_fb + 1) % FRAME_BUFFER_COUNT, flips++; setRenderTarget(curr_fb); }
void setTiles(bool, bool) {}
static void read(const Attribute &a, u32 i, V out) {
	const u8 *p = &pool[a.at + i * a.stride];
	out[0] = out[1] = out[2] = 0, out[3] = 1;
	for (int k = 0; k < a.count; k++) {
		if (a.type == 4) out[k] = p[k] / 255.f;
		else if (a.type == 2) memcpy(&out[k], p + 4 * k, 4);
		else if (a.type == 1) { s16 v; memcpy(&v, p + 2 * k, 2); out[k] = v / 32767.f; }
		else if (a.type == 3) { u16 v; memcpy(&v, p + 2 * k, 2); int e = v >> 10 & 31, m = v & 1023; float f = !e ? ldexpf(m, -24) : ldexpf(m | 1024, e - 25); out[k] = v >> 15 ? -f : f; }
		else check(false, "kind of number");
	}
}
static void texel(gcmTexture t, float u, float v, float area, V out) { // Nearest point of the picture that suits. area: of a point, in the texture.
	int f = t.format & 0x1f; const int block = f == GCM_TEXTURE_FORMAT_DXT1 ? 8 : 16;
	for (float a = area * t.width * t.height; a > 2 && t.mipmap > 1 && f != GCM_TEXTURE_FORMAT_A8R8G8B8; a /= 4) { t.offset += ((t.width + 3) / 4) * ((t.height + 3) / 4) * block; t.width = t.width > 1 ? t.width / 2 : 1, t.height = t.height > 1 ? t.height / 2 : 1, t.mipmap--; }
	int x = int((u - floorf(u)) * t.width) % t.width, y = int((v - floorf(v)) * t.height) % t.height;
	if (f == GCM_TEXTURE_FORMAT_A8R8G8B8) { check(t.format & GCM_TEXTURE_FORMAT_LIN, "plain rows"); u32 c; memcpy(&c, &pool[t.offset + y * t.pitch + x * 4], 4); out[0] = (c >> 16 & 255) / 255.f, out[1] = (c >> 8 & 255) / 255.f, out[2] = (c & 255) / 255.f, out[3] = (c >> 24) / 255.f; return; }
	const int size = f == GCM_TEXTURE_FORMAT_DXT1 ? 8 : 16; const u8 *b = &pool[t.offset + ((y / 4) * ((t.width + 3) / 4) + x / 4) * size], *c = b + size - 8;
	const int i = c[4 + y % 4] >> x % 4 * 2 & 3, p = c[0] | c[1] << 8, q = c[2] | c[3] << 8; const bool four = size == 16 || p > q;
	const float w = i == 0 ? 1 : i == 1 ? 0 : four ? (i == 2 ? 2 / 3.f : 1 / 3.f) : .5f;
	const float P[3] = {(p >> 11) / 31.f, (p >> 5 & 63) / 63.f, (p & 31) / 31.f}, Q[3] = {(q >> 11) / 31.f, (q >> 5 & 63) / 63.f, (q & 31) / 31.f};
	for (int k = 0; k < 3; k++) out[k] = !four && i == 3 ? 0 : P[k] * w + Q[k] * (1 - w);
	out[3] = !four && i == 3 ? 0 : 1;
	if (f == GCM_TEXTURE_FORMAT_DXT23) out[3] = (b[(y % 4 * 4 + x % 4) / 2] >> x % 2 * 4 & 15) / 15.f;
	if (f == GCM_TEXTURE_FORMAT_DXT45) { u64 bits = 0; for (int j = 7; j > 1; j--) bits = bits << 8 | b[j]; const int j = bits >> 3 * (y % 4 * 4 + x % 4) & 7, A = b[0], B = b[1]; out[3] = (j == 0 ? A : j == 1 ? B : A > B ? ((8 - j) * A + (j - 1) * B) / 7.f : j == 6 ? 0 : j == 7 ? 255 : ((6 - j) * A + (j - 1) * B) / 5.f) / 255.f; }
	const u32 from = t.remap >> GCM_TEXTURE_REMAP_COLOR_G_SHIFT & 3; check(from == GCM_TEXTURE_REMAP_COLOR_G || (from == GCM_TEXTURE_REMAP_COLOR_A && f == GCM_TEXTURE_FORMAT_DXT45), "remap"); if (from == GCM_TEXTURE_REMAP_COLOR_A) out[1] = out[3];
}
const void *programNow, *cornersNow;
static int cornerKind() { const void *const all[4][2] = {{mapVertexShader, nearVertexShader}, {mapShadeVertexShader, nearShadeVertexShader}, {mapLampVertexShader, nearLampVertexShader}, {mapBothVertexShader, nearBothVertexShader}}; for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) if (cornersNow == all[i][k]) return 2 * i + k; return -1; }
static bool isNear() { return cornerKind() >= 0 && cornerKind() & 1; } static bool isShade() { return cornerKind() >= 0 && cornerKind() / 2 & 1; } static bool isLamp() { return cornerKind() >= 4; } static bool isMove() { return cornersNow == (const void *)moveVertexShader; } static bool isCast() { return cornersNow == (const void *)castVertexShader; } static bool isPost() { return cornersNow == (const void *)postVertexShader || isMove(); } static bool isOver() { return cornersNow == (const void *)uiVertexShader; } static bool isGlow() { return cornersNow == (const void *)glowVertexShader; }
struct Kind { bool near, shade, lamp, thin; int what; bool known, rich = false; }; // what: one picture, one and a mask, two and a mask
static Kind kindOf(const void *p) {
	const void *const portrait[] = {portraitFragmentShader, portraitShadeFragmentShader, portraitLampFragmentShader, portraitBothFragmentShader, portraitRichFragmentShader, portraitWholeFragmentShader};
	for (int i = 0; i < 6; i++) if (p == portrait[i]) return {true, i != 0 && i != 2, i == 2 || i == 3 || i == 5, false, 0, true, i >= 4};
	const void *const all[4][2][3] = {{{plainFragmentShader, edgedFragmentShader, mapFragmentShader}, {nearFragmentShader, nearedgedFragmentShader, nearlayeredFragmentShader}}, {{plainShadeFragmentShader, edgedShadeFragmentShader, mapShadeFragmentShader}, {nearShadeFragmentShader, nearedgedShadeFragmentShader, nearlayeredShadeFragmentShader}},
		{{plainLampFragmentShader, edgedLampFragmentShader, mapLampFragmentShader}, {nearLampFragmentShader, nearedgedLampFragmentShader, nearlayeredLampFragmentShader}}, {{plainBothFragmentShader, edgedBothFragmentShader, mapBothFragmentShader}, {nearBothFragmentShader, nearedgedBothFragmentShader, nearlayeredBothFragmentShader}}};
	const void *const thin[2][3] = {{plainThinFragmentShader, edgedThinFragmentShader, mapThinFragmentShader}, {plainBoththinFragmentShader, edgedBoththinFragmentShader, mapBoththinFragmentShader}};
	for (int v = 0; v < 4; v++) for (int n = 0; n < 2; n++) for (int k = 0; k < 3; k++) if (all[v][n][k] == p) return {n > 0, (v & 1) > 0, v > 1, false, k, true};
	for (int v = 0; v < 2; v++) for (int k = 0; k < 3; k++) if (thin[v][k] == p) return {false, true, v > 0, true, k, true};
	const void *const rich[2][3][3] = {{{plainRichFragmentShader, edgedRichFragmentShader, mapRichFragmentShader}, {nearRichFragmentShader, nearedgedRichFragmentShader, nearlayeredRichFragmentShader}, {plainRichthinFragmentShader, edgedRichthinFragmentShader, mapRichthinFragmentShader}},
		{{plainWholeFragmentShader, edgedWholeFragmentShader, mapWholeFragmentShader}, {nearWholeFragmentShader, nearedgedWholeFragmentShader, nearlayeredWholeFragmentShader}, {plainWholethinFragmentShader, edgedWholethinFragmentShader, mapWholethinFragmentShader}}};
	for (int v = 0; v < 2; v++) for (int n = 0; n < 3; n++) for (int k = 0; k < 3; k++) if (rich[v][n][k] == p) return {n == 1, true, v > 0, n == 2, k, true, true};
	return {};
}
static void point(const gcmTexture &t, float u, float v, bool mix, V out) { // Of a finished picture, held at its edges. Of the scene only every second point and row is there.
	static const bool whole = getenv("DESK_WHOLE"); const int skip = t.offset == scene_offset && !whole ? ~1 : ~0; float x = u * t.width - .5f, y = v * t.height - .5f; if (!mix) x = floorf(x + .5f), y = floorf(y + .5f); const int X = floorf(x), Y = floorf(y); const float fx = x - X, fy = y - Y; out[0] = out[1] = out[2] = out[3] = 0;
	for (int i = 0; i < 4; i++) { const float w = (i & 1 ? fx : 1 - fx) * (i & 2 ? fy : 1 - fy); if (w <= 0) continue; int a = X + (i & 1), b = Y + (i >> 1); a = (a < 0 ? 0 : a >= t.width ? t.width - 1 : a) & skip, b = (b < 0 ? 0 : b >= t.height ? t.height - 1 : b) & skip; u32 c; memcpy(&c, &pool[t.offset + b * t.pitch + 4 * a], 4); for (int k = 0; k < 4; k++) out[k] += w * (c >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255; }
}
static void mixed(const gcmTexture &t, float u, float v, V out) { // Of four points
	const float x = u * t.width - .5f, y = v * t.height - .5f; const int X = floorf(x), Y = floorf(y); out[0] = out[1] = out[2] = out[3] = 0;
	for (int i = 0; i < 4; i++) { const float w = (i & 1 ? x - X : 1 - x + X) * (i & 2 ? y - Y : 1 - y + Y); if (w <= 0) continue; int a = X + (i & 1), b = Y + (i >> 1); a = a < 0 ? 0 : a >= t.width ? t.width - 1 : a, b = b < 0 ? 0 : b >= t.height ? t.height - 1 : b; u32 c; memcpy(&c, &pool[t.offset + b * t.pitch + 4 * a], 4); for (int k = 0; k < 4; k++) out[k] += w * (c >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255; }
}
static float lamp(const gcmTexture &t, const float *at) { // lamp.fcg
	V c; const float low = floorf(at[1]), up = at[1] - low; mixed(t, ((at[0] < 0 ? 0 : at[0] > 1 ? 1 : at[0]) + low) * .25f, at[2], c); check(t.width == 512 && t.height == 128, "the picture of the lamps");
	float sum = 0; for (int k = 0; k < 4; k++) { const float w = 1 - fabsf(up * 3 - k); if (w > 0) sum += c[k] * w; } return sum;
}
static float lit(const gcmTexture &t, const float *at, bool thin) { // shade.fcg, with the comparing the chip does
	check(t.format == (GCM_TEXTURE_FORMAT_DEPTH16 | GCM_TEXTURE_FORMAT_LIN), "shadows are depths"); float u = at[0], v = at[1], sum = 0; if (thin || fmaxf(fabsf(u - .25f) * 4, fabsf(v - .5f) * 2) > .97f) u = fmaxf(u * .125f + .71875f, .5005f), v = v * .125f + .4375f;
	static const float off[4][2] = {{-.00036f, -.00024f}, {.00012f, -.00072f}, {.00036f, .00024f}, {-.00012f, .00072f}}, two[2][2] = {{-.0002f, -.0004f}, {.0002f, .0004f}}; const float ref = fminf(1, fmaxf(0, at[2]));
	for (int l = 0; l < (thin ? 2 : 4); l++) { const float *o = thin ? two[l] : off[l]; const float x = (u + o[0]) * t.width - .5f, y = (v + o[1]) * t.height - .5f; const int X = floorf(x), Y = floorf(y); for (int i = 0; i < 4; i++) { int a = X + (i & 1), b = Y + (i >> 1); a = a < 0 ? 0 : a >= t.width ? t.width - 1 : a, b = b < 0 ? 0 : b >= t.height ? t.height - 1 : b; u16 d; memcpy(&d, &pool[t.offset + b * t.pitch + 2 * a], 2); if (ref <= d / 65535.f) sum += (i & 1 ? x - X : 1 - x + X) * (i & 2 ? y - Y : 1 - y + Y); } }
	return sum * (thin ? .5f : .25f);
} 
static float looked(const gcmTexture &t, float u, float v, float ref) { // What the chip says of one look: four points compared, then mixed
	check(t.format == (GCM_TEXTURE_FORMAT_DEPTH16 | GCM_TEXTURE_FORMAT_LIN), "shadows are depths"); const float x = u * t.width - .5f, y = v * t.height - .5f; const int X = floorf(x), Y = floorf(y); float sum = 0; ref = fminf(1, fmaxf(0, ref));
	for (int i = 0; i < 4; i++) { int a = X + (i & 1), b = Y + (i >> 1); a = a < 0 ? 0 : a >= t.width ? t.width - 1 : a, b = b < 0 ? 0 : b >= t.height ? t.height - 1 : b; u16 d; memcpy(&d, &pool[t.offset + b * t.pitch + 2 * a], 2); if (ref <= d / 65535.f) sum += (i & 1 ? x - X : 1 - x + X) * (i & 2 ? y - Y : 1 - y + Y); } return sum;
}
static float litFine(const gcmTexture &t, const gcmTexture &folk, const float *at, bool thin) { // shade.fcg with RICH
	check(t.width == 3072 && (thin || folk.width == 1024), "the fine shadows"); const float px = at[0] - .25f, py = at[1] - .5f, far = fmaxf(fabsf(px) * 4, fabsf(py) * 2); float u = .5f + px * .222222f, v = .5f + py * .333333f; if (far > 2.9f) u = fmaxf(px * .074074f + .833333f, .667f), v = .5f + py * .111111f; else if (!thin && far < .97f) u = px * .666667f + .166667f, v = .5f + py;
	if (thin) return (looked(t, u - .00013f, v - .0004f, at[2]) + looked(t, u + .00013f, v + .0004f, at[2])) * .5f;
	static const float off[4][2] = {{-.00024f, -.00024f}, {.00008f, -.00072f}, {.00024f, .00024f}, {-.00008f, .00072f}}; float sum = 0; for (auto &o : off) sum += looked(t, u + o[0], v + o[1], at[2]) * .25f;
	return sum * (looked(folk, .5f + px * 4 - .0006f, .5f + py * 2 - .0003f, at[2]) + looked(folk, .5f + px * 4 + .0006f, .5f + py * 2 + .0003f, at[2])) * .5f;
}
static bool isDome() { return cornersNow == (const void *)domeVertexShader; } static bool isCloud() { return cornersNow == (const void *)cloudVertexShader; }
static const float *haloNow; static float clamp1(float f) { return f < 0 ? 0 : f > 1 ? 1 : f; }
struct Corner { V v[12]; }; // pos, at, lit, how, mist, and near: to the sun, to the sky, half way; then where in the sun's picture, and the light from there; then where among the lamps, and their light
static void raster(const Corner *c) {
	float s[3][3], q[3]; const int W = target.w;
	for (int i = 0; i < 3; i++) q[i] = 1 / c[i].v[0][3], s[i][0] = state.shift[0] + state.scale[0] * c[i].v[0][0] * q[i], s[i][1] = state.shift[1] + state.scale[1] * c[i].v[0][1] * q[i], s[i][2] = state.shift[2] + state.scale[2] * c[i].v[0][2] * q[i];
	const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
	if (area == 0) return;
	const bool ccw = area < 0; // y points down here
	if (state.cull && (ccw == (state.front == GCM_FRONTFACE_CCW)) == (state.side == GCM_CULL_FRONT)) return;
	const float slope = fmaxf(fabsf((s[1][2] - s[0][2]) * (s[2][1] - s[0][1]) - (s[2][2] - s[0][2]) * (s[1][1] - s[0][1])), fabsf((s[2][2] - s[0][2]) * (s[1][0] - s[0][0]) - (s[1][2] - s[0][2]) * (s[2][0] - s[0][0]))) / fabsf(area);
	static int box[4] = {0, 0, 9999, 9999}; static const bool boxed = getenv("DESK_BOX") && sscanf(getenv("DESK_BOX"), "%d,%d,%d,%d", box, box + 1, box + 2, box + 3); (void)boxed; // Only a part of the screen, to be quicker
	const float push = state.offset ? state.factor * slope + state.units / (target.deep ? 65536 : 16777216) : 0; static const bool whole = getenv("DESK_WHOLE"); const int every = target.screen && !whole ? 2 : 1, X0 = target.screen ? std::max(box[0], state.x) : state.x, Y0 = target.screen ? std::max(box[1], state.y) : state.y, X1 = std::min(target.screen ? box[2] : W, std::min(state.x + state.w, W)) - 1, Y1 = std::min(target.screen ? box[3] : target.h, std::min(state.y + state.h, target.h)) - 1;
	auto turn = [&](int k) { return fabsf(((c[1].v[1][k] - c[0].v[1][k]) * (c[2].v[1][k + 1] - c[0].v[1][k + 1]) - (c[2].v[1][k] - c[0].v[1][k]) * (c[1].v[1][k + 1] - c[0].v[1][k + 1])) * q[0] * q[1] * q[2] / area); };
	const float turn0 = turn(0), turn1 = turn(2);
	int x0 = fmaxf(X0, fminf(s[0][0], fminf(s[1][0], s[2][0]))), x1 = fminf(X1, fmaxf(s[0][0], fmaxf(s[1][0], s[2][0]))), y0 = fmaxf(Y0, fminf(s[0][1], fminf(s[1][1], s[2][1]))), y1 = fminf(Y1, fmaxf(s[0][1], fmaxf(s[1][1], s[2][1])));
	if (every == 2) y0 += y0 & 1, x0 += x0 & 1; // Pictures are saved at half the size, so only every second point and row counts.
	for (int y = y0; y <= y1; y += every) for (int x = x0; x <= x1; x += every) {
		const float px = x + .5f, py = y + .5f, a = ((s[1][0] - px) * (s[2][1] - py) - (s[2][0] - px) * (s[1][1] - py)) / area, b = ((s[2][0] - px) * (s[0][1] - py) - (s[0][0] - px) * (s[2][1] - py)) / area, d = 1 - a - b;
		if (const float rim = isPost() ? -1e-5f : 0; a < rim || b < rim || d < rim || (d == 0 && isOver())) continue; // What two triangles share belongs to one of them.
		const float z = a * s[0][2] + b * s[1][2] + d * s[2][2] + push;
		if (target.deep) { // cast.fcg
			if (z < 0 || z > 1) continue; u8 *const at = &pool[target.at + y * target.pitch + 2 * x]; u16 was; memcpy(&was, at, 2); const u16 is = z * 65535 + .5f; if (is > was) continue;
			if (state.test) { V t; const float u = a * c[0].v[1][0] + b * c[1].v[1][0] + d * c[2].v[1][0], v = a * c[0].v[1][1] + b * c[1].v[1][1] + d * c[2].v[1][1]; texel(unit[0], u, v, turn0, t); if (!(t[3] * 255 > state.ref)) continue; }
			memcpy(at, &is, 2); continue;
		}
		static float none; float &zb = target.screen ? depth[y * W + x] : none;
		if (state.ztest && (z > zb || z < 0)) continue;
		const float w = 1 / (a * q[0] + b * q[1] + d * q[2]), w3 = w * w * w; V v[12], t, e, m, o; const bool near = isNear(); const void *const p = programNow;
		for (int i = 1; i < 12; i++) for (int k = 0; k < 4; k++) v[i][k] = w * (a * q[0] * c[0].v[i][k] + b * q[1] * c[1].v[i][k] + d * q[2] * c[2].v[i][k]);
		auto at0 = [&](int u, V to) { texel(unit[u], v[1][0], v[1][1], turn0 * w3, to); };
		u32 &to = *(u32 *)&pool[target.at + y * target.pitch + 4 * x]; // One color more on top of what is there.
		auto put = [&](const float *o) {
			u32 out = 0; const float A = clamp1(o[3]); if (state.blend && state.sfc == GCM_ZERO) { check(state.dfc == GCM_SRC_COLOR && !(state.mask & GCM_COLOR_MASK_A), "how it is made darker"); out = to & 0xff000000; for (int k = 0; k < 3; k++) out |= u32((to >> (16 - 8 * k) & 255) * clamp1(o[k]) + .5f) << (16 - 8 * k); return out; }
			for (int k = 0; k < 3; k++) { float f = clamp1(o[k]), old = (to >> (16 - 8 * k) & 255) / 255.f; if (state.blend) f = fminf(1, f * A + old * (state.dfc == GCM_ONE ? 1 : 1 - A)); out |= u32(f * 255 + .5f) << (16 - 8 * k); }
			auto part = [&](u32 f) { check(f == GCM_ZERO || f == GCM_ONE || f == GCM_ONE_MINUS_SRC_ALPHA, "how alpha is mixed"); return f == GCM_ZERO ? 0 : f == GCM_ONE ? 1 : 1 - A; };
			const float old = (to >> 24) / 255.f, al = !target.alpha ? 1 : state.blend ? clamp1(A * part(state.sfa) + old * part(state.dfa)) : A; out |= u32(al * 255 + .5f) << 24;
			return out;
		};
		if (isPost()) { // small.fcg, soft.fcg, lens.fcg
			const float U = v[1][0], T = v[1][1], *s_ = v[2]; V a, b; auto pic = [&](int i, float dx, float dy, bool mix, float *q) { point(unit[i], U + dx * s_[0], T + dy * s_[1], mix, q); };
			if (p == smallFragmentShader) { o[0] = o[1] = o[2] = o[3] = 0; for (int i = 0; i < 4; i++) { pic(0, i & 1 ? 1 : -1, i & 2 ? 1 : -1, true, a); for (int k = 0; k < 3; k++) o[k] += a[k] * a[3] * .25f; o[3] += a[3] * .25f; } }
			else if (p == softFragmentShader) { static const float w[5][2] = {{0, .227f}, {1.3846f, .3162f}, {-1.3846f, .3162f}, {3.2308f, .0703f}, {-3.2308f, .0703f}}; o[0] = o[1] = o[2] = o[3] = 0; for (auto &g : w) { pic(0, g[0], g[0], true, a); for (int k = 0; k < 4; k++) o[k] += a[k] * g[1]; } }
			else if (p == layFragmentShader) {
				for (int k = 0; k < 4; k++) o[k] = 0;
				for (int i = 0; i < 4; i++) {
					mixed(unit[0], U + (i & 1 ? s_[0] : -s_[0]), T + (i & 2 ? s_[1] : -s_[1]), a);
					for (int k = 0; k < 4; k++) o[k] += a[k] * .25f;
				}
			}
			else if (p == creaseFragmentShader) { // Reads the depth of the screen, of which only every second point and row is there.
				check(unit[0].offset == depth_offset && unit[0].width == 1280, "the depth of the screen"); static const int skip = getenv("DESK_WHOLE") ? ~0 : ~1; const float *q_ = v[2];
				auto here = [&](float u, float w_) { int X = floorf(u * 1280), Y = floorf(w_ * 720); X = (X < 0 ? 0 : X > 1279 ? 1279 : X) & skip, Y = (Y < 0 ? 0 : Y > 719 ? 719 : Y) & skip; const float z = fminf(1, depth[Y * 1280 + X]); return 10 - 9.99983333f * z; };
				const float h = fmaxf(here(U, T), .0001f), sq = 1 / (h * h), rx = fminf(q_[0] * h * .36f, .025f), ry = fminf(q_[1] * h * .36f, .0444444f); static const float w[4][2] = {{1, .12f}, {.38f, .62f}, {-.28f, .96f}, {-.52f, .3f}}; float dark = 0;
				for (auto &g : w) {
					const float a = (here(U + rx * g[0], T + ry * g[1]) - h) * sq, b = (here(U - rx * g[0], T - ry * g[1]) - h) * sq;
					dark += clamp1((a + b) * clamp1(2 - 3 * fmaxf(fabsf(a), fabsf(b))) * 3.6f - .07f) * .25f;
				}
				const float left = clamp1((h - q_[3]) * 30) * q_[2]; o[0] = 1 - .78f * dark * left, o[1] = 1 - .72f * dark * left, o[2] = 1 - .62f * dark * left, o[3] = 1;
			}
			else if (p == moveFragmentShader) {
				static const float w[6][3] = {{-.5f, -.5f, -1.5f}, {-.3f, 1.5f, -.5f}, {-.1f, 0, 0}, {.1f, 0, 0}, {.3f, .5f, 1.5f}, {.5f, -1.5f, .5f}}; V m = {}; check(isMove(), "move with move");
				pic(0, 0, 0, false, a), pic(2, 0, 0, true, b); const float f = clamp1(a[3] * 1.02f - .02f) * s_[2], soft = clamp1(3.3333f * f); for (auto &g : w) { V q; point(unit[1], U + v[3][0] * g[0] + s_[0] * soft * g[1], T + v[3][1] * g[0] + s_[1] * soft * g[2], true, q); for (int k = 0; k < 3; k++) m[k] += q[k] / 6; }
				for (int k = 0; k < 3; k++) o[k] = m[k] + (b[k] / fmaxf(b[3], .02f) - m[k]) * clamp1(1.4286f * f - .4286f); o[3] = 1;
			}
			else { check(p == lensFragmentShader, "which program works on a picture"); V m = {}; static const float w[4][2] = {{-.5f, -1.5f}, {1.5f, -.5f}, {.5f, 1.5f}, {-1.5f, .5f}}; for (auto &g : w) { pic(1, g[0], g[1], true, a); for (int k = 0; k < 4; k++) m[k] += a[k] * .2f; } pic(0, 0, 0, false, a), pic(2, 0, 0, true, b); const float f = clamp1(a[3] * 1.02f - .02f) * s_[2]; for (int k = 0; k < 3; k++) { const float c = a[k] + (m[k] + a[k] * .2f - a[k]) * clamp1(3.3333f * f); o[k] = c + (b[k] / fmaxf(b[3], .02f) - c) * clamp1(1.4286f * f - .4286f); } o[3] = 1; }
			to = put(o); continue;
		}
		if (isOver()) { check(p == uiFragmentShader && !state.write && state.blend, "what lies over the picture"); const gcmTexture &pic = unit[0]; if ((pic.format & 0x1f) == GCM_TEXTURE_FORMAT_A8R8G8B8) mixed(pic, v[1][0], v[1][1], t); else texel(pic, v[1][0], v[1][1], 0, t); for (int k = 0; k < 4; k++) o[k] = t[k] * v[2][k]; to = put(o); continue; } // ui.fcg
		if (isGlow()) { check(p == glowFragmentShader && !state.write && state.blend && state.dfc == GCM_ONE, "the shine is laid over"); at0(0, t); for (int k = 0; k < 3; k++) o[k] = (t[k] + .35f) * v[2][k]; o[3] = t[3]; if (state.test && !(o[3] * 255 > state.ref)) continue; to = put(o); continue; } // glow.fcg
		if (isDome() || isCloud()) { // dome.fcg, cloud.fcg
			if (isDome()) { const float *H = haloNow, l = 1 / sqrtf(v[3][0] * v[3][0] + v[3][1] * v[3][1] + v[3][2] * v[3][2]), g = powf(clamp1((v[3][0] * v[4][0] + v[3][1] * v[4][1] + v[3][2] * v[4][2]) * l), H[3]); for (int k = 0; k < 3; k++) o[k] = v[2][k] + H[k] * g; o[3] = 1; }
			else { at0(0, t); texel(unit[3], v[1][2], v[1][3], turn1 * w3, m); const float n0 = m[0] - .5f + (t[0] - .5f) * v[3][3], n1 = m[1] - .5f + (t[1] - .5f) * v[3][3], g = clamp1((n0 * v[4][0] + n1 * v[4][1]) * 1.6f + .55f); for (int k = 0; k < 3; k++) o[k] = v[3][k] + v[2][k] * g; o[3] = clamp1(t[3] * v[2][3]); }
			to = put(o); if (state.write) zb = z; continue;
		}
		const Kind kind = kindOf(p); const bool layered = kind.what == 2, edged = kind.what > 0; const float sees = !kind.shade ? 1 : kind.rich ? litFine(unit[6], unit[8], v[8], kind.thin) : lit(unit[6], v[8], kind.thin), glim = kind.lamp ? lamp(unit[7], v[10]) : 0;
		at0(0, t); float edge = 1;
		if (edged) { texel(unit[2], v[1][2], v[1][3], turn1 * w3, m); edge = layered ? 1 + (m[0] - 1) * v[3][1] : m[0]; }
		const float part = layered ? v[3][0] * edge : 0;
		auto other = [&](int u, V to) { if (v[3][1] > .5f) at0(u, to); else texel(unit[u], v[1][2], v[1][3], turn1 * w3, to); };
		if (layered) { other(1, e); for (int k = 0; k < 3; k++) t[k] += (e[k] - t[k]) * part; }
		float seen[8] = {t[0], t[1], t[2], v[5][2], v[6][2]};
		if (near) { // near.fcg, nearedged.fcg, nearlayered.fcg
			V u, u2; at0(3, u); if (layered) { other(4, u2); for (int k = 0; k < 2; k++) u[k] += (u2[k] - u[k]) * part; }
			float n[3] = {(u[0] - .5f) * v[3][2], (u[1] - .5f) * v[3][2]}; n[2] = 1 - n[0] * n[0] - n[1] * n[1];
			const float face = kind.what ? 0 : clamp1(-v[3][1]), hair = clamp1(-v[3][1] - 1);
			n[2] += face * (sqrtf(fmaxf(.0001f, n[2])) - n[2]);
			auto along = [&](int i, float s) { return (n[0] * v[i][0] + n[1] * v[i][1] + n[2] * v[i][2]) * s; };
			const float skin = face - hair, sunny = clamp1(along(5, 1) + .06f*skin)*(1 - .54f*skin - .26f*hair);
			const float open = along(6, 1) * .5f + .5f; float g = 0, spark = 0;
			if (!kind.what) {
				V s; at0(5, s); const float *h = v[7];
				const float scale = 1 / sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2]), length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
				const float a = clamp1(along(7, scale / length)), fourth = a*a*a*a, eighth = fourth*fourth;
				const float strand = clamp1(1 - h[1]*h[1]*scale*scale);
				const float soft = .20f*eighth*(1-hair) + .48f*fourth*powf(strand, 8)*hair;
				const float hard = eighth*eighth, glint = hard*hard, eye = skin*clamp1(s[0] - s[2]);
				g = s[0]*(hard + face*(soft - hard))*(1-eye) + eye*.58f*s[1]*glint*glint*glint*glint*glint;
				const float x = v[1][0] - .44f - .18f*h[0]*scale, y = v[1][1] - .30f - .18f*h[1]*scale;
				spark = .2176f*clamp1(1 - 130*(x*x + y*y))*eye;
			}
			seen[5] = n[0], seen[6] = n[1], seen[7] = sunny;
			static const std::vector<float> &hs = held["sunlight"], &hb = held["below"], &hr = held["rise"], &hl = held["glowing"]; const float *S = hs.data(), *B = hb.data(), *R = hr.data(), *H = hl.data();
			for (int k = 0; k < 3; k++) t[k] = (t[k] + spark) * (B[k] + R[k] * open + S[k] * sunny * sees + (kind.lamp ? H[k] * glim * (.56f + .44f * open) : 0)) + S[k] * g * sees;
		}
		for (int k = 0; k < 3; k++) o[k] = t[k] * (v[2][k] + (near || !kind.shade ? 0 : v[9][k] * sees) + (near ? 0 : v[11][k] * glim)) + v[4][k];
		o[3] = clamp1(clamp1(t[3] * v[2][3] * edge + v[3][3]) * fmaxf(v[4][3], .02f));
		if (state.test && !(o[3] * 255 > state.ref)) continue;
		const u32 out = put(o);
		static const char *const pick = getenv("DESK_PICK"); static std::vector<int> picks; if (pick && picks.empty()) for (const char *q = pick; *q;) { char *e; picks.push_back(strtol(q, &e, 10)); q = *e ? e + 1 : e; }
		for (size_t i = 0; i + 1 < picks.size(); i += 2) if (x == picks[i] && y == picks[i + 1]) printf("PICK %d %d: %s, picture at %u, second %u, mask %u, tint %.2f %.2f %.2f, lit %.2f %.2f %.2f, picture colour %.2f %.2f %.2f %.2f, part %.2f %.2f, blend %d test %d, %.1f m, %.2f %.2f %.2f -> %06x; raw %.2f %.2f %.2f, plain to sun %.2f to sky %.2f, bump %.2f %.2f, sunny %.2f, bumps at %u %u\n", x, y, near ? "near" : "far", unit[0].offset, unit[1].offset, unit[2].offset, constant["tint"][0], constant["tint"][1], constant["tint"][2], v[2][0], v[2][1], v[2][2], t[0], t[1], t[2], t[3], v[3][0], v[3][1], state.blend, state.test, w, o[0], o[1], o[2], out & 0xffffff, seen[0], seen[1], seen[2], seen[3], seen[4], seen[5], seen[6], seen[7], unit[3].offset, unit[4].offset);
		to = out; if (state.write) zb = z;
	}
}
extern "C" void rsxDrawIndexArray(gcmContextData *, u8, u32 at, u32 n, u8 type, u8) {
	check(type == GCM_INDEX_TYPE_16B && !(at & 1) && n % 3 == 0, "indices"); static const bool none = getenv("DESK_NONE"); if (none) return; static const int every = getenv("DESK_EVERY") ? atoi(getenv("DESK_EVERY")) : 1; static const int only = getenv("DESK_ONLY") ? atoi(getenv("DESK_ONLY")) : -1; if (target.deep ? only >= 0 && (flips > only || flips < only - 34) : only >= 0 ? int(flips) != only : flips % every != every - 1) return; // Only the picture that is kept, and the shadows it needs.
	auto C = [&](const char *k) { return constant[k].data(); }; const float *r[4] = {C("r0"), C("r1"), C("r2"), C("r3")}, *sun = C("sun"), *kind = C("kind"), *tint = C("tint"), *sky = C("sky"); const bool near = isNear(); const float *const hz = C("haze"), *const we = C("west"), *const ea = C("east"), *const upNow = C("up"), *const S = C("sunlight"), *const B = C("below"), *const R = C("rise"), *const G = C("glow"), *const D_ = C("drift"), *const eyeNow = C("eye"), *const sizeNow = C("size"); haloNow = G; const void *const prog = programNow;
	const bool dome = isDome(), cloud = isCloud(), caster = isCast(), post = isPost(), shade = isShade(), over = isOver(), shimmer = isGlow(); const float *const cu = C("cut"), *const L[3] = {C("l0"), C("l1"), C("l2")}, *const st = C("step"), *const Gr[3] = {C("g0"), C("g1"), C("g2")}, *const La = C("lamp"); const bool hung = isLamp(), moving = isMove(); if (caster || post) check(caster ? prog == castFragmentShader && target.deep : !target.deep, "the right place for a picture"); else if (over) check(!target.deep && target.screen && prog == uiFragmentShader, "what lies over it goes to the screen"); else if (shimmer) check(!target.deep && target.screen && prog == glowFragmentShader, "the shine goes to the screen"); else { check(!target.deep && target.screen, "the world goes to the screen"); check(dome == (prog == domeFragmentShader) && cloud == (prog == cloudFragmentShader), "sky with sky"); if (!dome && !cloud) { const Kind w = kindOf(prog); check(w.known && near == w.near && shade == w.shade && isLamp() == w.lamp, "near with near, shadows with shadows, lamps with lamps"); check(w.what == 2 || (kind[0] == 0 && (w.what == 1 || kind[1] == 0 || (near && (kind[1] == -1 || kind[1] == -2)))), "program for the material"); } }
	std::map<u16, Corner> done;
	for (u32 i = 0; i < n; i += 3) {
		Corner t[3];
		for (int j = 0; j < 3; j++) {
			u16 k; memcpy(&k, &pool[at + 2 * (i + j)], 2); auto found = done.find(k);
			if (found == done.end()) { // map.vcg
				V p, nn, c, a; read(attribute[0], k, p), read(attribute[2], k, nn), read(attribute[3], k, c), read(attribute[8], k, a); p[3] = 1; Corner o = {};
				if (caster) { for (int x = 0; x < 3; x++) o.v[0][x] = L[x][0] * p[0] + L[x][1] * p[1] + L[x][2] * p[2] + L[x][3]; o.v[0][3] = 1, o.v[1][0] = a[0], o.v[1][1] = a[1]; t[j] = done.emplace(k, o).first->second; continue; } // cast.vcg
				if (over) { for (int x = 0; x < 3; x++) o.v[0][x] = p[x]; o.v[0][3] = 1; for (int x = 0; x < 4; x++) o.v[1][x] = a[x], o.v[2][x] = c[x]; t[j] = done.emplace(k, o).first->second; continue; } // ui.vcg
				if (shimmer) { V q = {0, 0, 0, 1}; for (int x = 0; x < 3; x++) q[x] = p[x] + (nn[x] * 2 - 1) * G[3]; for (int x = 0; x < 4; x++) o.v[0][x] = r[x][0] * q[0] + r[x][1] * q[1] + r[x][2] * q[2] + r[x][3]; float e[3] = {eyeNow[0] - p[0], eyeNow[1] - p[1], eyeNow[2] - p[2]}; const float l = 1 / sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]), edge = 1 - fabsf(((nn[0] * 2 - 1) * e[0] + (nn[1] * 2 - 1) * e[1] + (nn[2] * 2 - 1) * e[2]) * l); o.v[1][0] = a[0], o.v[1][1] = a[1]; for (int x = 0; x < 3; x++) o.v[2][x] = G[x] * (kind[0] + kind[1] * edge * edge); t[j] = done.emplace(k, o).first->second; continue; } // glow.vcg
				if (post) { o.v[0][0] = p[0], o.v[0][1] = p[1], o.v[0][2] = moving ? p[2] : 0, o.v[0][3] = 1, o.v[1][0] = p[0] * .5f + .5f, o.v[1][1] = .5f - .5f * p[1]; for (int x = 0; x < 4; x++) o.v[2][x] = st[x], o.v[3][x] = moving ? a[x] : 0; t[j] = done.emplace(k, o).first->second; continue; } // post.vcg
				for (int x = 0; x < 4; x++) o.v[0][x] = r[x][0] * p[0] + r[x][1] * p[1] + r[x][2] * p[2] + r[x][3];
				if (dome) { for (int x = 0; x < 4; x++) o.v[2][x] = c[x], o.v[3][x] = p[x], o.v[4][x] = sun[x]; t[j] = done.emplace(k, o).first->second; continue; } // dome.vcg
				if (cloud) { // cloud.vcg
					V b; read(attribute[9], k, b); const float *D = D_, M[3] = {nn[0] * 2 - 1, nn[1] * 2 - 1, nn[2] * 2 - 1}, B[3] = {b[0] * 2 - 1, b[1] * 2 - 1, b[2] * 2 - 1}, U[3] = {B[1] * M[2] - B[2] * M[1], B[2] * M[0] - B[0] * M[2], B[0] * M[1] - B[1] * M[0]};
					for (int x = 0; x < 4; x++) o.v[1][x] = a[x] + D[x], o.v[2][x] = tint[x], o.v[3][x] = G[x]; o.v[2][3] *= c[3]; o.v[4][0] = U[0] * sun[0] + U[1] * sun[1] + U[2] * sun[2], o.v[4][1] = B[0] * sun[0] + B[1] * sun[1] + B[2] * sun[2]; t[j] = done.emplace(k, o).first->second; continue;
				}
				o.v[1][0] = a[0], o.v[1][1] = a[1], o.v[1][2] = a[2], o.v[1][3] = a[3]; const float deep = o.v[0][3], share = hz[3] * powf(fmaxf(clamp1((deep - hz[0]) * hz[1]), 1e-5f), hz[2]); float end = near ? 0 : clamp1(deep * kind[2]); end *= end, end *= end, end *= end; const float left = (1 - share) * (1 - end), side = clamp1(o.v[0][0] / fmaxf(deep, 1) * .5f + .5f);
				const float *up = upNow, N[3] = {nn[0] * 2 - 1, nn[1] * 2 - 1, nn[2] * 2 - 1}; auto D = [](const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
				o.v[2][3] = c[3] * tint[3] * cu[0], o.v[3][0] = nn[3] * kind[0], o.v[3][1] = kind[1], o.v[3][2] = 0, o.v[3][3] = cu[1], o.v[4][3] = deep * cu[2] + cu[3]; if (shade) for (int x = 0; x < 3; x++) o.v[8][x] = D(L[x], p) + L[x][3];
				if (hung) { const float k = 1 - .7f / fmaxf(deep, 1.4f), q[3] = {o.v[0][0] * k, o.v[0][1] * k, deep * k}; for (int x = 0; x < 3; x++) o.v[10][x] = D(Gr[x], q) + Gr[x][3], o.v[11][x] = near ? 0 : c[x] * tint[x] * La[x] * left * (.78f + .22f * D(N, up)) * clamp1(La[3] - deep * .05f); }
				for (int x = 0; x < 3; x++) o.v[4][x] = sky[x] * share * (1 - end) + (near ? 0 : (we[x] + (ea[x] - we[x]) * side) * end);
				if (!near) { const float sunny = fmaxf(0, D(N, sun)), open = .5f + .5f * D(N, up); for (int x = 0; x < 3; x++) o.v[2][x] = (c[x] * tint[x] * (B[x] + R[x] * open + (shade ? 0 : S[x] * sunny)) + G[x]) * left, o.v[9][x] = c[x] * tint[x] * S[x] * sunny * left; }
				else { // near.vcg
					V b; read(attribute[9], k, b); const float *eye = eyeNow, *size = sizeNow, B[3] = {b[0] * 2 - 1, b[1] * 2 - 1, b[2] * 2 - 1}, side = b[3] * 2 - 1, U[3] = {(B[1] * N[2] - B[2] * N[1]) * side, (B[2] * N[0] - B[0] * N[2]) * side, (B[0] * N[1] - B[1] * N[0]) * side};
					float E[3], h[3]; for (int x = 0; x < 3; x++) E[x] = eye[x] - p[x] * size[x]; const float l = 1 / sqrtf(D(E, E)); for (int x = 0; x < 3; x++) h[x] = E[x] * l + sun[x];
					const float *to[3] = {sun, up, h}; for (int i = 0; i < 3; i++) o.v[5 + i][0] = D(U, to[i]), o.v[5 + i][1] = D(B, to[i]), o.v[5 + i][2] = D(N, to[i]), o.v[5 + i][3] = 0;
					for (int x = 0; x < 3; x++) o.v[2][x] = c[x] * tint[x] * (1 - share); o.v[3][2] = 2 * clamp1((30 - o.v[0][3]) * .08f);
				} found = done.emplace(k, o).first;
			}
			t[j] = found->second;
		}
		Corner out[4]; int m = 0; const float near = .1f;
		for (int j = 0; j < 3; j++) { const Corner &a = t[j], &b = t[(j + 1) % 3]; const float x = a.v[0][3], y = b.v[0][3]; if (x >= near) out[m++] = a; if ((x >= near) != (y >= near)) { const float k = (near - x) / (y - x); for (int g = 0; g < 12; g++) for (int h = 0; h < 4; h++) out[m].v[g][h] = a.v[g][h] + (b.v[g][h] - a.v[g][h]) * k; m++; } }
		for (int j = 2; j < m; j++) { Corner k[3] = {out[0], out[j - 1], out[j]}; raster(k); }
	}
}
struct End { ~End() { printf("DESK %ld things wrong, %.1f MB of video memory in use at the end\n", wrong, used / 1048576.); } } static end_;
