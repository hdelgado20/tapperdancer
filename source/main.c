// Tapper Dancer: juega niveles exportados por el editor web (chart.json + song.wav)
#include <3ds.h>
#include <citro2d.h>
#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SONGS 32
#define MAX_NOTES 4096
#define NBUF 4
#define BUF_BYTES 8192
#define SPEED 160.0f
#define RY 200.0f
#define PERF_WIN 0.045f
#define GREAT_WIN 0.09f
#define OK_WIN 0.14f
#define PW 80
#define PH 70
#define CX(l) (140.0f + (l) * 50.0f)

enum { S_MENU, S_PLAY, S_PAUSE, S_END };
typedef struct { float t; int l; bool done; } Note;

static const int PX[4] = {20, 120, 120, 220};  // pads táctiles: izquierda, abajo, arriba, derecha
static const int PY[4] = {85, 160, 10, 85};
static const u32 LKEY[4] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT};
static const int BASE[3] = {300, 200, 100};

static Note notes[MAX_NOTES];
static int nNotes, state = S_MENU, sel, nSongs, combo, maxC, cnt[4], jtJ, audioOK;
static u32 score;
static float songT, lastT, flashT[4], jtT;
static char names[MAX_SONGS][64];

static FILE* wf;
static u32 wRate, wLeft;
static int wCh;
static ndspWaveBuf wb[NBUF];
static s16* bufs[NBUF];

static u32 lc(int l) {
	static const u8 R[4] = {255, 255, 62, 64}, G[4] = {79, 210, 224, 184}, B[4] = {163, 63, 111, 255};
	return C2D_Color32(R[l], G[l], B[l], 255);
}

static u32 jc(int j) {
	return j == 3 ? C2D_Color32(255, 90, 90, 255) : lc(j == 0 ? 1 : j == 1 ? 2 : 3);
}

// ---------- audio (WAV PCM16 en streaming con NDSP) ----------

static u32 le32(const u8* p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

static bool wav_open(const char* path) {
	u8 h[12], c[8], f[16];
	wf = fopen(path, "rb");
	if (!wf) return false;
	if (fread(h, 1, 12, wf) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) goto fail;
	while (fread(c, 1, 8, wf) == 8) {
		u32 sz = le32(c + 4), pad = sz & 1;
		if (!memcmp(c, "fmt ", 4)) {
			if (sz < 16 || fread(f, 1, 16, wf) != 16) goto fail;
			if ((f[0] | f[1] << 8) != 1 || (f[14] | f[15] << 8) != 16) goto fail;  // solo PCM 16 bits
			wCh = f[2] | f[3] << 8;
			wRate = le32(f + 4);
			if (wCh != 1 && wCh != 2) goto fail;
			fseek(wf, sz - 16 + pad, SEEK_CUR);
		} else if (!memcmp(c, "data", 4)) {
			wLeft = sz;
			return true;
		} else {
			fseek(wf, sz + pad, SEEK_CUR);
		}
	}
fail:
	fclose(wf);
	wf = NULL;
	return false;
}

static void feed(int i) {
	if (!wLeft) return;
	u32 want = wLeft < BUF_BYTES ? wLeft : BUF_BYTES;
	size_t n = fread(bufs[i], 1, want, wf);
	if (!n) { wLeft = 0; return; }
	wLeft -= n;
	wb[i].data_vaddr = bufs[i];
	wb[i].nsamples = n / (2 * wCh);
	DSP_FlushDataCache(bufs[i], n);
	ndspChnWaveBufAdd(0, &wb[i]);
}

static void audio_stop(void) {
	if (audioOK) ndspChnWaveBufClear(0);
	if (wf) { fclose(wf); wf = NULL; }
}

static void audio_start(const char* path) {
	audio_stop();
	if (!audioOK || !wav_open(path)) return;
	ndspChnReset(0);
	ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
	ndspChnSetRate(0, wRate);
	ndspChnSetFormat(0, wCh == 2 ? NDSP_FORMAT_STEREO_PCM16 : NDSP_FORMAT_MONO_PCM16);
	ndspChnSetPaused(0, false);
	for (int i = 0; i < NBUF; i++) {
		memset(&wb[i], 0, sizeof wb[i]);
		feed(i);
	}
}

static void feed_audio(void) {
	if (!wf) return;
	for (int i = 0; i < NBUF; i++)
		if (wb[i].status == NDSP_WBUF_DONE) feed(i);
}

// ---------- canciones y chart ----------

static void scan_songs(void) {
	DIR* d = opendir("sdmc:/tapper-dancer");
	if (!d) return;
	struct dirent* e;
	while (nSongs < MAX_SONGS && (e = readdir(d))) {
		char p[192];
		if (e->d_name[0] == '.') continue;
		snprintf(p, sizeof p, "sdmc:/tapper-dancer/%s/chart.json", e->d_name);
		FILE* f = fopen(p, "rb");
		if (f) {
			fclose(f);
			snprintf(names[nSongs++], sizeof names[0], "%s", e->d_name);
		}
	}
	closedir(d);
}

// Lee {"notes":[{"t":1.23,"l":0},...]} tal como lo exporta el editor web
static bool load_chart(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long sz = ftell(f);
	rewind(f);
	char* txt = malloc(sz + 1);
	if (!txt) { fclose(f); return false; }
	size_t r = fread(txt, 1, sz, f);
	txt[r] = 0;
	fclose(f);
	nNotes = 0;
	lastT = 0;
	char* p = strstr(txt, "\"notes\"");
	while (p && nNotes < MAX_NOTES) {
		char* tp = strstr(p, "\"t\":");
		if (!tp) break;
		char* lp = strstr(tp, "\"l\":");
		if (!lp) break;
		int l = (int)strtol(lp + 4, NULL, 10);
		if (l >= 0 && l < 4) {
			notes[nNotes].t = strtof(tp + 4, NULL);
			notes[nNotes].l = l;
			notes[nNotes].done = false;
			if (notes[nNotes].t > lastT) lastT = notes[nNotes].t;
			nNotes++;
		}
		p = lp + 4;
	}
	free(txt);
	return nNotes > 0;
}

static void start_song(int i) {
	char p[192];
	snprintf(p, sizeof p, "sdmc:/tapper-dancer/%s/chart.json", names[i]);
	if (!load_chart(p)) return;
	snprintf(p, sizeof p, "sdmc:/tapper-dancer/%s/song.wav", names[i]);
	audio_start(p);  // sin song.wav el nivel corre en silencio
	songT = 0;
	score = 0;
	combo = maxC = 0;
	memset(cnt, 0, sizeof cnt);
	state = S_PLAY;
}

static void toggle_pause(void) {
	state = state == S_PLAY ? S_PAUSE : S_PLAY;
	if (audioOK) ndspChnSetPaused(0, state == S_PAUSE);
}

// ---------- juego ----------

static void judge(int j) {
	cnt[j]++;
	if (j == 3) {
		combo = 0;
	} else {
		combo++;
		if (combo > maxC) maxC = combo;
		score += BASE[j] * (1 + (combo / 10 < 3 ? combo / 10 : 3));
	}
	jtJ = j;
	jtT = 0.4f;
}

static void press(int l) {
	flashT[l] = 1.0f;
	if (state != S_PLAY) return;
	int b = -1;
	float best = 9.0f;
	for (int i = 0; i < nNotes; i++) {
		if (notes[i].done || notes[i].l != l) continue;
		float d = notes[i].t - songT;
		if (d < 0) d = -d;
		if (d < best) { best = d; b = i; }
	}
	if (b < 0 || best > OK_WIN) return;
	notes[b].done = true;
	judge(best <= PERF_WIN ? 0 : best <= GREAT_WIN ? 1 : 2);
}

static void update(void) {
	for (int i = 0; i < nNotes; i++)
		if (!notes[i].done && notes[i].t < songT - OK_WIN) {
			notes[i].done = true;
			judge(3);
		}
	if (songT > lastT + 1.5f) {
		audio_stop();
		state = S_END;
	}
}

// ---------- dibujo (sin fuentes: dígitos de 7 segmentos) ----------

static void digit(float x, float y, int d, u32 c) {
	static const u8 M[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
	const float w = 12, h = 20, t = 3, vl = (h - 3 * t) / 2, my = t + vl;
	const float sx[7] = {t, w - t, w - t, t, 0, 0, t};
	const float sy[7] = {0, t, my + t, h - t, my + t, t, my};
	const float sw[7] = {w - 2 * t, t, t, w - 2 * t, t, t, w - 2 * t};
	const float sh[7] = {t, vl, vl, t, vl, vl, t};
	for (int s = 0; s < 7; s++)
		if ((M[d] >> s) & 1) C2D_DrawRectSolid(x + sx[s], y + sy[s], 0, sw[s], sh[s], c);
}

static void num(float x, float y, unsigned n, int digits, u32 c) {
	for (int i = digits - 1; i >= 0; i--) {
		digit(x + i * 16.0f, y, n % 10, c);
		n /= 10;
	}
}

static void draw_top(void) {
	const u32 white = C2D_Color32(255, 255, 255, 255);
	if (state == S_MENU) {
		if (!nSongs) C2D_DrawRectSolid(60, 100, 0, 280, 24, jc(3));
		int first = sel > 3 ? sel - 3 : 0;
		for (int i = 0; i < 7 && first + i < nSongs; i++) {
			int k = first + i;
			C2D_DrawRectSolid(60, 16 + i * 30, 0, 280, 24, k == sel ? lc(0) : C2D_Color32(40, 36, 62, 255));
			num(70, 18 + i * 30, k + 1, 2, white);
		}
		return;
	}
	for (int l = 0; l < 4; l++) C2D_DrawRectSolid(CX(l) - 24, 0, 0, 48, 240, C2D_Color32(24, 20, 44, 255));
	if (state != S_END)
		for (int i = 0; i < nNotes; i++) {
			float y = RY - (notes[i].t - songT) * SPEED;
			if (notes[i].done || y < -20 || y > 260) continue;
			C2D_DrawCircleSolid(CX(notes[i].l), y, 0, 18, lc(notes[i].l));
		}
	for (int l = 0; l < 4; l++) {
		C2D_DrawCircleSolid(CX(l), RY, 0, 21, flashT[l] > 0 ? lc(l) : C2D_Color32(70, 66, 96, 255));
		C2D_DrawCircleSolid(CX(l), RY, 0, 17, C2D_Color32(12, 11, 28, 255));
	}
	if (jtT > 0) C2D_DrawRectSolid(150, 150, 0, 100, 10, jc(jtJ));
	num(4, 6, score, 7, white);
	num(326, 6, combo, 4, white);
	if (state == S_PAUSE) {
		C2D_DrawRectSolid(180, 100, 0, 14, 40, white);
		C2D_DrawRectSolid(206, 100, 0, 14, 40, white);
	}
	if (state == S_END) {
		int tot = cnt[0] + cnt[1] + cnt[2] + cnt[3];
		unsigned pct = tot ? (unsigned)((cnt[0] + cnt[1] * 0.7f + cnt[2] * 0.4f) * 100 / tot) : 0;
		C2D_DrawRectSolid(0, 0, 0, 400, 240, C2D_Color32(8, 6, 18, 220));
		num(150, 40, pct, 3, white);
		for (int j = 0; j < 4; j++)
			C2D_DrawRectSolid(100, 110 + j * 22, 0, tot ? 200.0f * cnt[j] / tot : 0, 14, jc(j));
	}
}

static void draw_bottom(const int* lp) {
	for (int l = 0; l < 4; l++) {
		C2D_DrawRectSolid(PX[l], PY[l], 0, PW, PH, lc(l));
		if (!lp[l]) C2D_DrawRectSolid(PX[l] + 6, PY[l] + 6, 0, PW - 12, PH - 12, C2D_Color32(24, 22, 36, 255));
	}
	if (state == S_MENU && nSongs) num(144, 110, sel + 1, 2, C2D_Color32(255, 255, 255, 255));
}

static int pad_at(int x, int y) {
	for (int l = 0; l < 4; l++)
		if (x >= PX[l] && x < PX[l] + PW && y >= PY[l] && y < PY[l] + PH) return l;
	return -1;
}

// ---------- bucle principal ----------

int main(void) {
	gfxInitDefault();
	C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
	C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
	C2D_Prepare();
	C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
	C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

	audioOK = R_SUCCEEDED(ndspInit());
	if (audioOK) ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	for (int i = 0; i < NBUF; i++) bufs[i] = linearAlloc(BUF_BYTES);
	scan_songs();

	u64 last = osGetTime();
	int touchPrev = -1;
	while (aptMainLoop()) {
		hidScanInput();
		u32 kd = hidKeysDown(), kh = hidKeysHeld();
		touchPosition tp;
		hidTouchRead(&tp);
		int tl = (kh & KEY_TOUCH) ? pad_at(tp.px, tp.py) : -1;
		int tap = (tl >= 0 && tl != touchPrev) ? tl : -1;
		touchPrev = tl;
		int lp[4];
		for (int l = 0; l < 4; l++) lp[l] = (kd & LKEY[l]) || tap == l;

		u64 now = osGetTime();
		float dt = (now - last) / 1000.0f;
		last = now;
		if (dt > 0.1f) dt = 0.1f;
		if (state == S_PLAY) songT += dt;
		for (int l = 0; l < 4; l++)
			if (flashT[l] > 0) flashT[l] -= dt * 6;
		if (jtT > 0) jtT -= dt;
		feed_audio();

		if (state == S_MENU) {
			int n = nSongs ? nSongs : 1;
			if (lp[2]) sel = (sel + n - 1) % n;
			if (lp[1]) sel = (sel + 1) % n;
			if (nSongs && ((kd & KEY_A) || lp[3])) start_song(sel);
		} else if (state == S_END) {
			if (kd & (KEY_A | KEY_START)) state = S_MENU;
		} else {
			if (kd & KEY_B) {
				audio_stop();
				state = S_MENU;
			} else if (kd & KEY_START) {
				toggle_pause();
			} else if (state == S_PLAY) {
				for (int l = 0; l < 4; l++)
					if (lp[l]) press(l);
				update();
			}
		}

		C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
		C2D_TargetClear(top, C2D_Color32(12, 11, 28, 255));
		C2D_SceneBegin(top);
		draw_top();
		C2D_TargetClear(bot, C2D_Color32(11, 11, 17, 255));
		C2D_SceneBegin(bot);
		draw_bottom(lp);
		C3D_FrameEnd(0);
	}

	audio_stop();
	if (audioOK) ndspExit();
	C2D_Fini();
	C3D_Fini();
	gfxExit();
	return 0;
}
