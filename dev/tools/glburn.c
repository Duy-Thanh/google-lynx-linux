// SPDX-License-Identifier: GPL-2.0-only
/*
 * Heavy off-screen GPU load (1080x2400, long fragment shader) with a bit-exact
 * check: the CRC of a frame drawn at a safe clock is compared with later ones.
 * usage: glburn NODE SECONDS [REF_CRC]	prints the CRC, fps every 10 s
 */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <fcntl.h>
#include <gbm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define W 1080
#define H 2400
#define DIE(...) do { printf(__VA_ARGS__); puts(""); return 1; } while (0)

static uint32_t px[W * H];

static double now(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}

static uint32_t hash(void)
{
	uint32_t h = 2166136261u;

	glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
	for (int i = 0; i < W * H; i++)
		h = (h ^ px[i]) * 16777619u;
	return h;
}

static GLuint sh(GLenum t, const char *s)
{
	GLuint o = glCreateShader(t);

	glShaderSource(o, 1, &s, NULL);
	glCompileShader(o);
	return o;
}

int main(int argc, char **argv)
{
	static const EGLint ca[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
	int fd = argc > 2 ? open(argv[1], O_RDWR) : -1, frames = 0, last = 0, bad = 0, checks = 0;
	struct gbm_device *gbm = fd < 0 ? NULL : gbm_create_device(fd);
	uint32_t ref = argc > 3 ? strtoul(argv[3], NULL, 16) : 0, h;
	double t0, t, tl;
	EGLDisplay d;
	EGLContext c;
	GLuint p, vao, fb, rb;
	GLint ok;

	if (!gbm)
		DIE("usage: glburn NODE SECONDS [REF_CRC]");
	d = eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, gbm, NULL);
	eglInitialize(d, NULL, NULL);
	eglBindAPI(EGL_OPENGL_ES_API);
	c = eglCreateContext(d, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, ca);
	if (!c || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c))
		DIE("context %x", eglGetError());
	p = glCreateProgram();
	glAttachShader(p, sh(GL_VERTEX_SHADER, "#version 300 es\n"
		"void main() { gl_Position = vec4(vec2(gl_VertexID & 1, gl_VertexID >> 1) * 4.0 - 1.0, 0, 1); }"));
	/* float and integer work, all of it ends up in the output */
	glAttachShader(p, sh(GL_FRAGMENT_SHADER, "#version 300 es\n"
		"precision highp float; precision highp int; out vec4 o;"
		"void main() { vec4 v = gl_FragCoord.xyxy * vec4(0.0011, 0.0007, 0.0013, 0.0005) + 0.1;"
		" uint u = uint(gl_FragCoord.x) * 73856093u ^ uint(gl_FragCoord.y) * 19349663u;"
		" for (int i = 0; i < 96; i++) {"
		"  v = fract(v.yzwx * vec4(1.7, 2.3, 1.9, 2.9) + v * v.wzyx + 0.123);"
		"  u = u * 1664525u + 1013904223u + uint(v.x * 255.0); }"
		" o = vec4(v.xyz, float(u >> 24) / 255.0); }"));
	glLinkProgram(p);
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok)
		DIE("link failed");
	glUseProgram(p);
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenFramebuffers(1, &fb);
	glGenRenderbuffers(1, &rb);
	glBindFramebuffer(GL_FRAMEBUFFER, fb);
	glBindRenderbuffer(GL_RENDERBUFFER, rb);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
	glViewport(0, 0, W, H);

	t0 = tl = now();
	do {
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		if (frames++ % 50 == 0) {
			h = hash();
			if (!ref)
				ref = h;
			checks++;
			if (h != ref && bad++ < 5)
				printf("frame %d: crc %08x, expected %08x\n", frames, h, ref);
		} else {
			glFinish();
		}
		if (glGetError())
			DIE("GL error at frame %d", frames);
		t = now();
		if (t - tl >= 10) {
			printf("%4.0f s %.1f fps\n", t - t0, (frames - last) / (t - tl));
			fflush(stdout);
			last = frames;
			tl = t;
		}
	} while (t - t0 < atof(argv[2]));
	printf("crc %08x frames %d fps %.1f checks %d bad %d: %s\n", ref, frames,
	       frames / (t - t0), checks, bad, bad ? "FAIL" : "PASS");
	return !!bad;
}
