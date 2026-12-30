/*
 * Draws a .zone pack to a picture without any graphics card, to check the pack and the materials.
 *
 *   cc -O2 -o look look.c -lm
 *   look PACK OUT.ppm X Y Z YAW PITCH [WIDTH HEIGHT] [plain|colour|alpha|blend|mask|normal]
 *
 * Angles are in degrees. Yaw 0 looks along +z, pitch above 0 looks up. The pack is big-endian (tools/pack.py).
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *pack;
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static float half(const uint8_t *p) {
	int v = u16(p), e = v >> 10 & 31, m = v & 1023;
	float f = e == 0 ? ldexpf((float)m, -24) : e == 31 ? 0 : ldexpf((float)(m | 1024), e - 25);
	return v >> 15 ? -f : f;
}

typedef struct { int w, h; uint8_t *rgba; } Level;
typedef struct { int n; Level at[12]; } Picture;
static Picture *pictures;

static void colours(const uint8_t *b, uint8_t c[4][4], int dxt1) {
	int a = b[0] | b[1] << 8, d = b[2] | b[3] << 8, v[2] = { a, d };
	for (int i = 0; i < 2; i++) {
		c[i][0] = (uint8_t)((v[i] >> 11) * 255 / 31), c[i][1] = (uint8_t)((v[i] >> 5 & 63) * 255 / 63), c[i][2] = (uint8_t)((v[i] & 31) * 255 / 31), c[i][3] = 255;
	}
	for (int k = 0; k < 4; k++) {
		if (a > d || !dxt1) c[2][k] = (uint8_t)((2 * c[0][k] + c[1][k]) / 3), c[3][k] = (uint8_t)((c[0][k] + 2 * c[1][k]) / 3);
		else c[2][k] = (uint8_t)((c[0][k] + c[1][k]) / 2), c[3][k] = 0;
	}
}

static Level decode(int code, const uint8_t *s, int w, int h) {
	Level l = { w, h, calloc((size_t)w * h, 4) };
	if (code == 8) {
		for (int i = 0; i < w * h; i++) l.rgba[4 * i] = s[4 * i + 2], l.rgba[4 * i + 1] = s[4 * i + 1], l.rgba[4 * i + 2] = s[4 * i], l.rgba[4 * i + 3] = s[4 * i + 3];
		return l;
	}
	for (int y = 0; y < h; y += 4) for (int x = 0; x < w; x += 4) {
		uint8_t c[4][4], a[16];
		memset(a, 255, 16);
		if (code == 3) for (int i = 0; i < 16; i++) a[i] = (uint8_t)((s[i / 2] >> (i % 2 * 4) & 15) * 17);
		if (code == 5) {
			int t[8] = { s[0], s[1] };
			for (int i = 1; i < 7; i++) t[i + 1] = s[0] > s[1] ? ((7 - i) * s[0] + i * s[1]) / 7 : i < 5 ? ((5 - i) * s[0] + i * s[1]) / 5 : i == 5 ? 0 : 255;
			uint64_t bits = 0;
			for (int i = 0; i < 6; i++) bits |= (uint64_t)s[2 + i] << 8 * i;
			for (int i = 0; i < 16; i++) a[i] = (uint8_t)t[bits >> 3 * i & 7];
		}
		if (code != 1) s += 8;
		colours(s, c, code == 1);
		for (int i = 0; i < 16; i++) {
			int px = x + i % 4, py = y + i / 4;
			if (px >= w || py >= h) continue;
			uint8_t *o = l.rgba + 4 * (py * w + px), *k = c[s[4 + i / 4] >> i % 4 * 2 & 3];
			memcpy(o, k, 4);
			if (code != 1) o[3] = a[i];
		}
		s += 8;
	}
	return l;
}

static void sample(int n, float u, float v, float width, float out[4]) {
	Picture *p = &pictures[n];
	float size = width * (float)p->at[0].w;
	int m = size > 1 ? (int)(log2f(size) + .5f) : 0;
	Level *l = &p->at[m < p->n ? m : p->n - 1];
	u = (u - floorf(u)) * l->w - .5f, v = (v - floorf(v)) * l->h - .5f;
	int x = (int)floorf(u), y = (int)floorf(v);
	float a = u - x, b = v - y;
	for (int k = 0; k < 4; k++) {
#define T(i, j) l->rgba[4 * (((y + (j) + l->h) % l->h) * l->w + (x + (i) + l->w) % l->w) + k]
		out[k] = (T(0, 0) * (1 - a) * (1 - b) + T(1, 0) * a * (1 - b) + T(0, 1) * (1 - a) * b + T(1, 1) * a * b) / 255;
	}
}

enum { BLEND = 1, TEST = 2, TWOSIDED = 4, ADD = 8, SHADEONLY = 16, WATER = 32 };
typedef struct { float p[4], a[17]; } Corner; /* place on screen; uv 6, colour 4, normal 3, blend 4 */
static int W = 960, H = 540;
static float *depth, *image, eye[3], view[3][3], focal;
static const char *mode = "plain";
static long drawn;
static float turned; /* below 0 for a place that mirrors its model */

static Corner between(const Corner *a, const Corner *b, float t) {
	Corner c;
	for (int i = 0; i < 4; i++) c.p[i] = a->p[i] + (b->p[i] - a->p[i]) * t;
	for (int i = 0; i < 17; i++) c.a[i] = a->a[i] + (b->a[i] - a->a[i]) * t;
	return c;
}

static void triangle(Corner *t, const uint8_t *mat) {
	int flags = u16(mat), first = (int16_t)u16(mat + 4), second = (int16_t)u16(mat + 6), shade = (int16_t)u16(mat + 8);
	float ref = u16(mat + 2) / 255.f, s[3][2], q[3];
	for (int i = 0; i < 3; i++) q[i] = 1 / t[i].p[2], s[i][0] = W / 2.f + focal * t[i].p[0] * q[i], s[i][1] = H / 2.f - focal * t[i].p[1] * q[i];
	float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
	if (area == 0 || (area * turned > 0 && !(flags & TWOSIDED))) return;
	drawn++;
	int x0 = W, x1 = 0, y0 = H, y1 = 0;
	for (int i = 0; i < 3; i++) {
		x0 = fminf(x0, floorf(s[i][0])), x1 = fmaxf(x1, ceilf(s[i][0])), y0 = fminf(y0, floorf(s[i][1])), y1 = fmaxf(y1, ceilf(s[i][1]));
	}
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > W) x1 = W;
	if (y1 > H) y1 = H;
	/* How much of a texture one screen point covers, one number for the whole triangle. */
	float ua = fabsf((t[1].a[0] - t[0].a[0]) * (t[2].a[1] - t[0].a[1]) - (t[2].a[0] - t[0].a[0]) * (t[1].a[1] - t[0].a[1]));
	float width = sqrtf(ua / fabsf(area));
	for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
		float px = x + .5f, py = y + .5f, w[3];
		w[0] = ((s[1][0] - px) * (s[2][1] - py) - (s[2][0] - px) * (s[1][1] - py)) / area;
		w[1] = ((s[2][0] - px) * (s[0][1] - py) - (s[0][0] - px) * (s[2][1] - py)) / area;
		w[2] = 1 - w[0] - w[1];
		if (w[0] < 0 || w[1] < 0 || w[2] < 0) continue;
		float z = 1 / (w[0] * q[0] + w[1] * q[1] + w[2] * q[2]), a[17], c[4] = { 1, 1, 1, 1 }, e[4];
		if (z >= depth[y * W + x] - (flags & BLEND ? .02f : 0) * (flags & BLEND ? -1 : 1)) continue;
		for (int i = 0; i < 17; i++) a[i] = z * (w[0] * q[0] * t[0].a[i] + w[1] * q[1] * t[1].a[i] + w[2] * q[2] * t[2].a[i]);
		if (first >= 0) sample(first, a[0], a[1], width, c);
		/* The mask breaks up the edge between two layers, or of a layer over others. */
		float mask = .5f, cover = a[9];
		if (shade >= 0) sample(shade, a[2], a[3], width, e), mask = e[0];
		if (flags & SHADEONLY) c[0] = c[1] = c[2] = 0, c[3] = shade >= 0 ? mask : c[3];
		else if (shade >= 0) cover *= mask;
		if (second >= 0) {
			float mix = shade >= 0 ? a[13] * mask : a[13];
			sample(second, a[0], a[1], width, e);
			for (int k = 0; k < 3; k++) c[k] += (e[k] - c[k]) * mix;
		}
		if (flags & WATER) c[0] = .12f, c[1] = .22f, c[2] = .25f, c[3] = .75f;
		for (int k = 0; k < 4; k++) c[k] *= f32(mat + 12 + 4 * k);
		if (flags & TEST && c[3] <= ref) continue;
		float n[3] = { a[10], a[11], a[12] }, size = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-6f;
		float light = .55f + .45f * (.5f + .5f * (n[0] * .4f + n[1] * .8f + n[2] * .45f) / size);
		for (int k = 0; k < 3; k++) c[k] *= a[6 + k] * 1.6f * light;
		if (!strcmp(mode, "colour")) c[0] = a[6], c[1] = a[7], c[2] = a[8];
		if (!strcmp(mode, "alpha")) c[0] = c[1] = c[2] = a[9];
		if (!strcmp(mode, "blend")) c[0] = a[13], c[1] = a[14], c[2] = a[15];
		if (!strcmp(mode, "mask")) c[0] = c[1] = c[2] = mask;
		if (!strcmp(mode, "normal")) for (int k = 0; k < 3; k++) c[k] = .5f + .5f * n[k] / size;
		float *o = image + 3 * (y * W + x), k = flags & BLEND ? c[3] * cover : 1;
		if (k < 0) k = 0;
		if (k > 1) k = 1;
		for (int i = 0; i < 3; i++) o[i] = flags & ADD ? o[i] + c[i] * k : o[i] * (1 - k) + c[i] * k;
		if (!(flags & BLEND)) depth[y * W + x] = z;
	}
}

static void clipped(Corner *t, const uint8_t *mat) {
	const float near = .1f;
	Corner out[4];
	int n = 0;
	for (int i = 0; i < 3; i++) {
		Corner *a = &t[i], *b = &t[(i + 1) % 3];
		if (a->p[2] >= near) out[n++] = *a;
		if ((a->p[2] >= near) != (b->p[2] >= near)) out[n++] = between(a, b, (near - a->p[2]) / (b->p[2] - a->p[2]));
	}
	for (int i = 2; i < n; i++) {
		Corner k[3] = { out[0], out[i - 1], out[i] };
		triangle(k, mat);
	}
}

int main(int c, char **v) {
	if (c < 8) return fprintf(stderr, "look PACK OUT.ppm X Y Z YAW PITCH [WIDTH HEIGHT] [plain|colour|alpha|blend|mask|normal]\n"), 1;
	FILE *f = fopen(v[1], "rb");
	if (!f) return perror(v[1]), 1;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	rewind(f);
	pack = malloc((size_t)size);
	if (fread(pack, 1, (size_t)size, f) != (size_t)size || memcmp(pack, "XZN1", 4) || u32(pack + 56) != size) return fprintf(stderr, "not a whole pack\n"), 1;
	fclose(f);
	for (int i = 0; i < 3; i++) eye[i] = strtof(v[3 + i], 0);
	float yaw = strtof(v[6], 0) * .0174533f, pitch = strtof(v[7], 0) * .0174533f;
	if (c > 9) W = atoi(v[8]), H = atoi(v[9]);
	if (c > 10) mode = v[10];
	focal = H / 2.f / tanf(.5f * 60 * .0174533f);
	float forward[3] = { sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch) }, right[3] = { -cosf(yaw), 0, sinf(yaw) };
	for (int i = 0; i < 3; i++) view[0][i] = right[i], view[2][i] = forward[i];
	view[1][0] = right[1] * forward[2] - right[2] * forward[1], view[1][1] = right[2] * forward[0] - right[0] * forward[2], view[1][2] = right[0] * forward[1] - right[1] * forward[0];
	depth = malloc(sizeof(float) * W * H), image = malloc(sizeof(float) * 3 * W * H);
	for (int i = 0; i < W * H; i++) depth[i] = 1e9f, image[3 * i] = .05f, image[3 * i + 1] = .06f, image[3 * i + 2] = .09f;

	uint32_t textures = u32(pack + 4), places = u32(pack + 20);
	const uint8_t *at[8];
	for (int i = 0; i < 8; i++) at[i] = pack + u32(pack + 24 + 4 * i);
	pictures = calloc(textures, sizeof *pictures);
	for (uint32_t i = 0; i < textures; i++) {
		const uint8_t *t = at[0] + 16 * i, *s = at[7] + u32(t + 8);
		int w = u16(t + 2), h = u16(t + 4);
		for (int m = 0; m < t[1] && m < 12; m++) {
			pictures[i].at[pictures[i].n++] = decode(t[0], s, w, h);
			s += t[0] == 8 ? w * h * 4 : (w + 3) / 4 * ((h + 3) / 4) * (t[0] == 1 ? 8 : 16);
			w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1;
		}
	}
	for (int pass = 0; pass < 2; pass++) for (uint32_t i = 0; i < places; i++) {
		const uint8_t *p = at[4] + 68 * i, *m = at[3] + 40 * u32(p);
		float r = f32(p + 16), d[3], k = 0;
		for (int j = 0; j < 3; j++) d[j] = f32(p + 4 + 4 * j) - eye[j], k += d[j] * view[2][j];
		if (k < -r) continue;
		const uint8_t *q0 = p + 20;
#define M(a, b) f32(q0 + 16 * (a) + 4 * (b))
		turned = M(0, 0) * (M(1, 1) * M(2, 2) - M(1, 2) * M(2, 1)) - M(0, 1) * (M(1, 0) * M(2, 2) - M(1, 2) * M(2, 0)) + M(0, 2) * (M(1, 0) * M(2, 1) - M(1, 1) * M(2, 0));
#undef M
		for (uint32_t j = 0; j < u32(m + 4); j++) {
			const uint8_t *mesh = at[2] + 24 * (u32(m) + j), *mat = at[1] + 32 * u32(mesh), *vs = at[5] + u32(mesh + 8), *is = at[6] + u32(mesh + 12);
			if ((u16(mat) & BLEND) != pass) continue;
			uint32_t n = u32(mesh + 4);
			Corner *vt = malloc(sizeof(Corner) * n);
			for (uint32_t q = 0; q < n; q++) {
				const uint8_t *s = vs + 32 * q;
				float o[3], g[3], nn[3];
				for (int x = 0; x < 3; x++) o[x] = f32(m + 8 + 4 * x) + f32(m + 20 + 4 * x) * ((int16_t)u16(s + 2 * x) / 32767.f);
				for (int x = 0; x < 3; x++) {
					const uint8_t *row = p + 20 + 16 * x;
					g[x] = f32(row) * o[0] + f32(row + 4) * o[1] + f32(row + 8) * o[2] + f32(row + 12) - eye[x];
					nn[x] = f32(row) * (s[8] / 127.5f - 1) + f32(row + 4) * (s[9] / 127.5f - 1) + f32(row + 8) * (s[10] / 127.5f - 1);
				}
				for (int x = 0; x < 3; x++) vt[q].p[x] = view[x][0] * g[0] + view[x][1] * g[1] + view[x][2] * g[2];
				for (int x = 0; x < 6; x++) vt[q].a[x] = half(s + 16 + 2 * x);
				for (int x = 0; x < 4; x++) vt[q].a[6 + x] = s[12 + x] / 255.f, vt[q].a[13 + x] = s[28 + x] / 255.f;
				for (int x = 0; x < 3; x++) vt[q].a[10 + x] = nn[x];
			}
			for (uint32_t q = 0; q + 2 < u32(mesh + 16); q += 3) {
				Corner t[3] = { vt[u16(is + 2 * q)], vt[u16(is + 2 * q + 2)], vt[u16(is + 2 * q + 4)] };
				clipped(t, mat);
			}
			free(vt);
		}
	}
	f = fopen(v[2], "wb");
	fprintf(f, "P6\n%d %d\n255\n", W, H);
	for (int i = 0; i < 3 * W * H; i++) fputc((int)(255 * fminf(1, fmaxf(0, image[i]))), f);
	fclose(f);
	printf("%ld triangles drawn\n", drawn);
	return 0;
}
