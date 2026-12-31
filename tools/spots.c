/*
 * Finds places in a .zone pack where one can stand: a floor underfoot that faces up, room overhead and all around.
 *
 *   cc -O2 -o spots spots.c -lm
 *   spots PACK [HOW MANY]          prints  x y z yaw  (eyes 1.6 above the floor, facing the longest view), widest first
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
typedef struct { float a[3], u[3], v[3]; } Tri;
static Tri *tri;
static size_t count;

/* How far a ray goes until it meets something, and whether it meets the front of it. */
static float ray(const float *o, const float *d, int *front) {
	float best = 1e9f;
	for (size_t i = 0; i < count; i++) {
		const Tri *t = &tri[i];
		float p[3] = { d[1] * t->v[2] - d[2] * t->v[1], d[2] * t->v[0] - d[0] * t->v[2], d[0] * t->v[1] - d[1] * t->v[0] };
		float det = t->u[0] * p[0] + t->u[1] * p[1] + t->u[2] * p[2];
		if (fabsf(det) < 1e-9f) continue;
		float s[3] = { o[0] - t->a[0], o[1] - t->a[1], o[2] - t->a[2] }, a = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) / det;
		if (a < 0 || a > 1) continue;
		float q[3] = { s[1] * t->u[2] - s[2] * t->u[1], s[2] * t->u[0] - s[0] * t->u[2], s[0] * t->u[1] - s[1] * t->u[0] }, b = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) / det;
		if (b < 0 || a + b > 1) continue;
		float k = (t->v[0] * q[0] + t->v[1] * q[1] + t->v[2] * q[2]) / det;
		if (k > 1e-3f && k < best) best = k, *front = det > 0;
	}
	return best;
}

typedef struct { float at[3], yaw, score; } Spot;
static int wider(const void *a, const void *b) { float d = ((const Spot *)b)->score - ((const Spot *)a)->score; return d > 0 ? 1 : d < 0 ? -1 : 0; }

int main(int c, char **v) {
	FILE *f = c > 1 ? fopen(v[1], "rb") : 0;
	if (!f) return fprintf(stderr, "spots PACK [HOW MANY]\n"), 1;
	fseek(f, 0, SEEK_END);
	size_t size = (size_t)ftell(f), room = 0;
	rewind(f);
	uint8_t *pack = malloc(size);
	if (fread(pack, 1, size, f) != size || memcmp(pack, "XZN1", 4)) return fprintf(stderr, "not a pack\n"), 1;
	fclose(f);
	const uint8_t *at[8];
	for (int i = 0; i < 8; i++) at[i] = pack + u32(pack + 24 + 4 * i);
	uint32_t places = u32(pack + 20);
	for (uint32_t i = 0; i < places; i++) {
		const uint8_t *p = at[4] + 68 * i, *m = at[3] + 40 * u32(p);
		for (uint32_t j = 0; j < u32(m + 4); j++) {
			const uint8_t *mesh = at[2] + 24 * (u32(m) + j), *mat = at[1] + 32 * u32(mesh), *vs = at[5] + u32(mesh + 8), *is = at[6] + u32(mesh + 12);
			if (u16(mat) & 1) continue;
			for (uint32_t q = 0; q + 2 < u32(mesh + 16); q += 3) {
				float w[3][3];
				for (int k = 0; k < 3; k++) {
					const uint8_t *s = vs + 32 * u16(is + 2 * (q + k));
					float o[3];
					for (int x = 0; x < 3; x++) o[x] = f32(m + 8 + 4 * x) + f32(m + 20 + 4 * x) * ((int16_t)u16(s + 2 * x) / 32767.f);
					for (int x = 0; x < 3; x++) w[k][x] = f32(p + 20 + 16 * x) * o[0] + f32(p + 24 + 16 * x) * o[1] + f32(p + 28 + 16 * x) * o[2] + f32(p + 32 + 16 * x);
				}
				if (count == room) tri = realloc(tri, sizeof *tri * (room = room ? room * 2 : 1 << 20));
				for (int x = 0; x < 3; x++) tri[count].a[x] = w[0][x], tri[count].u[x] = w[1][x] - w[0][x], tri[count].v[x] = w[2][x] - w[0][x];
				count++;
			}
		}
	}
	int want = c > 2 ? atoi(v[2]) : 8, tries = 260, n = 0;
	Spot *spot = calloc((size_t)tries, sizeof *spot);
	srand(7);
	for (int t = 0; t < tries; t++) {
		const uint8_t *p = at[4] + 68 * ((uint32_t)rand() % places);
		float o[3] = { f32(p + 4) + rand() % 9 - 4, f32(p + 8) + 2, f32(p + 12) + rand() % 9 - 4 }, down[3] = { 0, -1, 0 }, up[3] = { 0, 1, 0 };
		int front;
		float floor_ = ray(o, down, &front);
		if (floor_ > 12 || !front) continue;
		o[1] += 1.6f - floor_;
		if (ray(o, up, &front) < 1.5f || (ray(o, up, &front) < 1e8f && !front)) continue;
		float sum = 0, longest = 0, near = 1e9f, yaw = 0;
		int inside = 1, open = 0;
		for (int k = 0; k < 12 && inside; k++) {
			float a = k * .5235988f, d[3] = { sinf(a), 0, cosf(a) }, r = ray(o, d, &front);
			if (r < 1e8f && !front) inside = 0;
			if (r > 400 && ++open > 2) inside = 0; /* Not at the edge of the world. */
			if (r > 400) continue;
			sum += r > 120 ? 120 : r;
			if (r < near) near = r;
			if (r > longest) longest = r, yaw = k * 30.f;
		}
		if (!inside || near < 1.2f) continue;
		spot[n++] = (Spot){ { o[0], o[1], o[2] }, yaw, sum / 12 };
	}
	qsort(spot, (size_t)n, sizeof *spot, wider);
	for (int i = 0; i < n && i < want; i++) printf("%.1f %.1f %.1f %.0f  open %.1f\n", spot[i].at[0], spot[i].at[1], spot[i].at[2], spot[i].yaw, spot[i].score);
	fprintf(stderr, "%zu triangles, %d places to stand\n", count, n);
	return n == 0;
}
