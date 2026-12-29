// SPDX-License-Identifier: GPL-2.0-only
/*
 * Off-screen GLES2 test on a DRM render node: clears, draws a shaded quad and
 * a triangle, reads the pixels back and compares them. No display involved.
 * usage: gltest [/dev/dri/renderD129] [rounds]
 */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <fcntl.h>
#include <gbm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 512
#define H 512
#define DIE(...) do { printf(__VA_ARGS__); puts(""); return 1; } while (0)

static GLuint sh(GLenum t, const char *s)
{
	GLuint o = glCreateShader(t);
	GLint ok;
	char log[512] = "";

	glShaderSource(o, 1, &s, NULL);
	glCompileShader(o);
	glGetShaderiv(o, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		glGetShaderInfoLog(o, sizeof(log), NULL, log);
		printf("shader: %s\n", log);
	}
	return o;
}

static int near(int a, int b) { return abs(a - b) <= 1; }

int main(int argc, char **argv)
{
	static const GLfloat quad[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	static const EGLint ca[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	static unsigned char px[W * H * 4];
	int rounds = argc > 2 ? atoi(argv[2]) : 1, bad = 0, r, x, y;
	int fd = open(argc > 1 ? argv[1] : "/dev/dri/renderD129", O_RDWR);
	struct gbm_device *gbm = fd < 0 ? NULL : gbm_create_device(fd);
	EGLDisplay d;
	EGLContext c;
	GLuint p, fbo, tex;

	if (!gbm)
		DIE("no gbm device");
	d = eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, gbm, NULL);
	if (!eglInitialize(d, NULL, NULL))
		DIE("eglInitialize %x", eglGetError());
	eglBindAPI(EGL_OPENGL_ES_API);
	c = eglCreateContext(d, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, ca);
	if (!c || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c))
		DIE("context %x", eglGetError());
	printf("%s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));

	p = glCreateProgram();
	glAttachShader(p, sh(GL_VERTEX_SHADER,
		"attribute vec2 a; varying vec2 v;"
		"void main() { v = a * 0.5 + 0.5; gl_Position = vec4(a, 0, 1); }"));
	glAttachShader(p, sh(GL_FRAGMENT_SHADER,
		"precision highp float; varying vec2 v; uniform float b;"
		"void main() { gl_FragColor = vec4(v, b, 1); }"));
	glBindAttribLocation(p, 0, "a");
	glLinkProgram(p);
	glUseProgram(p);
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		DIE("fbo incomplete");
	glViewport(0, 0, W, H);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);

	for (r = 0; r < rounds; r++) {
		int blue = r * 37 % 256, tri = r & 1;

		/* odd rounds draw only the lower left triangle over the clear colour */
		glClearColor(1, 0, 1, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		glUniform1f(glGetUniformLocation(p, "b"), blue / 255.0f);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, tri ? 3 : 4);
		memset(px, 0x5a, sizeof(px));
		glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
		if (glGetError())
			DIE("GL error in round %d", r);
		for (y = 0; y < H; y++)
			for (x = 0; x < W; x++) {
				unsigned char *q = px + (y * W + x) * 4;
				int in = !tri || x + y < W - 1;

				if (tri && abs(x + y - (W - 1)) <= 1)
					continue;	/* edge */
				if (in ? !(near(q[0], (x * 2 + 1) * 255 / (2 * W)) &&
					   near(q[1], (y * 2 + 1) * 255 / (2 * H)) &&
					   near(q[2], blue) && q[3] == 255)
				       : !(q[0] == 255 && !q[1] && q[2] == 255 && q[3] == 255)) {
					if (bad++ < 5)
						printf("round %d (%d,%d): %d %d %d %d\n", r, x, y,
						       q[0], q[1], q[2], q[3]);
				}
			}
	}
	printf("%d rounds, %d wrong pixels: %s\n", rounds, bad, bad ? "FAIL" : "PASS");
	return !!bad;
}
