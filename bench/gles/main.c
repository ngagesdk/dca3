/* gta3glbench - Hybrid Rasteroid OpenGL ES 1.0 benchmark for the GTA III port.
 *
 * Renders a procedurally generated city (box buildings on a ground plane)
 * at five scene sizes and three render modes, then a pure fill-rate test,
 * and logs frame rates to E:\gta3gl.txt (C:\ if there is no memory card).
 * Everything is integer: GL_SHORT vertices, GLfixed matrices, no floats.
 * No sleeping inside timed loops: on Symbian even User::After(0) waits for
 * the next 15.6 ms tick, which rounded the first results to 64/n fps.
 * The run takes about 40 seconds and exits by itself; C or right soft quits.
 *
 * Window/EGL glue comes from the toolchain's gles sample (ngage_window.cpp).
 */
#include <EGL/egl.h>
#include <GLES/gl.h>
#include <stdio.h>
#include <sys/time.h>
#include <sys/reent.h>
#include "ngage_window.h"

#define FX(x) ((GLfixed)((x) * 65536.0 + ((x) >= 0 ? 0.5 : -0.5)))   /* literals only: folded at compile time */

/* ---- scene: shared with the NRenderer bench (../common/city.c) ------------ */
#include "city.h"
#define MAX_BLD   CITY_MAX_BLD
#define IDX_PER   CITY_IDX_PER
#define TRIS_PER  CITY_TRIS_PER
#define g_pos     city_pos
#define g_uv      city_uv
#define g_idx     city_idx
static GLushort g_tex[64 * 64];        /* RGB565 */

static FILE *g_log;
static int   g_running = 1;
static int   g_focus = 1;

static void logline(const char *s)
{
	if(g_log) { fputs(s, g_log); fflush(g_log); }
}

static long long now_us(void)
{
	struct timeval tv;
	gettimeofday(&tv, 0);
	return (long long)tv.tv_sec * 1000000LL + tv.tv_usec;
}

/* ---- benchmark ---------------------------------------------------------- */
enum { MODE_FLAT, MODE_TEX_FAST, MODE_TEX_NICE, MODE_COUNT };
static const char *k_mode_name[MODE_COUNT] = { "flat ", "tex/fast", "tex/nice" };

static void pump_events(void)
{
	ngage_event ev;
	while(ngage_window_poll(&ev)) {
		if(ev.type == NGAGE_EVENT_KEY_DOWN && (ev.key == NGAGE_KEY_CLEAR || ev.key == NGAGE_KEY_SOFTRIGHT)) g_running = 0;
		else if(ev.type == NGAGE_EVENT_FOCUS_LOST) g_focus = 0;
		else if(ev.type == NGAGE_EVENT_FOCUS_GAINED) g_focus = 1;
	}
}

static void set_mode(int mode)
{
	if(mode == MODE_FLAT) {
		glDisable(GL_TEXTURE_2D);
		glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		glShadeModel(GL_FLAT);
		glColor4x(FX(0.55), FX(0.55), FX(0.6), FX(1));
	} else {
		glEnable(GL_TEXTURE_2D);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glShadeModel(GL_FLAT);
		glColor4x(FX(1), FX(1), FX(1), FX(1));
		glHint(GL_PERSPECTIVE_CORRECTION_HINT, mode == MODE_TEX_FAST ? GL_FASTEST : GL_NICEST);
	}
}

static void set_city_camera(GLfixed yaw_deg)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	/* near 4, 60 degree vertical FOV, 176:208 aspect, far 900 */
	glFrustumx(-FX(1.954), FX(1.954), -FX(2.309), FX(2.309), FX(4), FX(900));
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glRotatex(-FX(72), FX(1), 0, 0);          /* Z-up world, camera pitched 18 deg down */
	glTranslatex(0, FX(260), -FX(70));         /* city centre 260 ahead, camera 70 up */
	glRotatex(yaw_deg, 0, 0, FX(1));
}

/* Renders until >= 2 s of measured time; returns frames*10/s and frames. */
static void run_city(EGLDisplay d, EGLSurface s, int buildings, int mode)
{
	char line[128];
	long long t0 = 0, t1 = 0;
	int frames = 0, warm = 8, idx_count = buildings * IDX_PER + 6;
	GLfixed yaw = 0;
	set_mode(mode);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	while(g_running) {
		pump_events();
		if(!g_focus) { ngage_window_yield(100000); t0 = 0; warm = 8; frames = 0; continue; }
		set_city_camera(yaw);
		yaw += FX(1.5);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		/* ground first without depth (as in the NRenderer bench), then buildings */
		glDisable(GL_DEPTH_TEST);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, &g_idx[MAX_BLD * IDX_PER]);
		glEnable(GL_DEPTH_TEST);
		glDrawElements(GL_TRIANGLES, buildings * IDX_PER, GL_UNSIGNED_SHORT, g_idx);
		eglSwapBuffers(d, s);
		if(warm > 0) { if(--warm == 0) t0 = now_us(); continue; }
		frames++;
		t1 = now_us();
		if(t1 - t0 >= 2000000) break;
	}
	ngage_window_yield(1000);   /* outside the timed loop: a Symbian sleep always lasts until the next 15.6 ms tick */
	if(frames > 0 && t1 > t0) {
		long long us = t1 - t0;
		long fps10 = (long)((long long)frames * 10000000LL / us);
		long tris = buildings * TRIS_PER + 2;
		long ktps = (long)((long long)frames * tris * 1000LL / us);   /* k tris/s submitted */
		sprintf(line, "%3d bld %5ld tris  %-8s  %3ld.%ld fps  %6ld ms/frame  %5ld ktri/s\n",
		        buildings, tris, k_mode_name[mode], fps10 / 10, fps10 % 10,
		        (long)(us / 1000 / frames), ktps);
		logline(line);
	}
	(void)idx_count;
}

/* Full-screen textured quads, no depth: pure fill-rate at 176x208. */
static void run_fill(EGLDisplay d, EGLSurface s, int w, int h, int layers)
{
	static const GLshort qpos[] = { 0, 0, 176, 0, 176, 208, 0, 208 };
	static const GLshort quv[]  = { 0, 0, 3, 0, 3, 4, 0, 4 };
	static const GLushort qidx[] = { 0, 1, 2, 0, 2, 3 };
	char line[128];
	long long t0 = 0, t1 = 0;
	int frames = 0, warm = 8, l;
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	set_mode(MODE_TEX_FAST);
	glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrthox(0, FX(176), 0, FX(208), -FX(1), FX(1));
	glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
	glVertexPointer(2, GL_SHORT, 0, qpos);
	glTexCoordPointer(2, GL_SHORT, 0, quv);
	while(g_running) {
		pump_events();
		if(!g_focus) { ngage_window_yield(100000); t0 = 0; warm = 8; frames = 0; continue; }
		for(l = 0; l < layers; l++) glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, qidx);
		eglSwapBuffers(d, s);
		if(warm > 0) { if(--warm == 0) t0 = now_us(); continue; }
		frames++;
		t1 = now_us();
		if(t1 - t0 >= 2000000) break;
	}
	glVertexPointer(3, GL_SHORT, 0, g_pos);
	glTexCoordPointer(2, GL_SHORT, 0, g_uv);
	ngage_window_yield(1000);   /* outside the timed loop: a Symbian sleep always lasts until the next 15.6 ms tick */
	if(frames > 0 && t1 > t0) {
		long long us = t1 - t0;
		long fps10 = (long)((long long)frames * 10000000LL / us);
		long kpix = (long)((long long)frames * layers * w * h * 1000LL / us);  /* k pixels/s */
		sprintf(line, "fill x%d             tex/fast  %3ld.%ld fps  %6ld ms/frame  %5ld kpix/s\n",
		        layers, fps10 / 10, fps10 % 10, (long)(us / 1000 / frames), kpix);
		logline(line);
	}
}

int main(int argc, char *argv[])
{
	static const EGLint attribs[] = { EGL_DEPTH_SIZE, 16, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE };
	static const int sizes[] = { 25, 50, 100, 200, 400 };
	ngage_window_info win;
	EGLDisplay d; EGLSurface s; EGLContext c; EGLConfig cfg; EGLint n = 0;
	GLuint tex;
	char line[128];
	int i, m;
	(void)argc; (void)argv;

	g_log = fopen("E:\\gta3gl.txt", "w");
	if(!g_log) g_log = fopen("C:\\gta3gl.txt", "w");
	logline("started\n");

	if(ngage_window_open(&win) != 0) { logline("window failed\n"); goto out; }
	d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if(d == EGL_NO_DISPLAY || !eglInitialize(d, 0, 0)) { logline("egl init failed\n"); goto out_win; }
	if(!eglChooseConfig(d, attribs, &cfg, 1, &n) || n < 1) { logline("egl config failed\n"); goto out_egl; }
	s = eglCreateWindowSurface(d, cfg, win.native_window, 0);
	c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, 0);
	if(s == EGL_NO_SURFACE || c == EGL_NO_CONTEXT || !eglMakeCurrent(d, s, s, c)) { logline("egl surface/context failed\n"); goto out_egl; }

	sprintf(line, "gta3 GLES bench  %dx%d  %d bpp display  renderer: %s\n", win.width, win.height, win.color_bits,
	        (const char *)glGetString(GL_RENDERER));
	logline(line);
	sprintf(line, "GL_VERSION %s\n", (const char *)glGetString(GL_VERSION));
	logline(line);

	city_build();
	city_texture565(g_tex);
	glViewport(0, 0, win.width, win.height);
	glClearColorx(FX(0.35), FX(0.5), FX(0.7), FX(1));
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, g_tex);
	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer(3, GL_SHORT, 0, g_pos);
	glTexCoordPointer(2, GL_SHORT, 0, g_uv);
	sprintf(line, "GL error after setup: 0x%x\n", (unsigned)glGetError());
	logline(line);

	logline("-- city: buildings x mode (submitted tris incl. back faces; ~half are culled)\n");
	for(i = 0; i < 5 && g_running; i++)
		for(m = 0; m < MODE_COUNT && g_running; m++)
			run_city(d, s, sizes[i], m);
	logline("-- fill rate: full-screen textured quads, no depth\n");
	for(i = 1; i <= 4 && g_running; i *= 2) run_fill(d, s, win.width, win.height, i);
	sprintf(line, "%s  (GL error 0x%x)\n", g_running ? "done" : "stopped by user", (unsigned)glGetError());
	logline(line);

	eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	eglDestroyContext(d, c);
	eglDestroySurface(d, s);
out_egl:
	eglTerminate(d);
out_win:
	ngage_window_close();
out:
	if(g_log) fclose(g_log);
	CloseSTDLIB();
	return 0;
}
