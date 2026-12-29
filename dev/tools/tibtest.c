// SPDX-License-Identifier: GPL-2.0-only
/*
 * Tile buffer stress test (GLES3, off-screen): 1..4 colour targets, 1x/4x MSAA,
 * with depth. Two crossing planes make the visible colour depend on the depth
 * buffer; every pixel of every target is read back and compared.
 * usage: tibtest [/dev/dri/renderD129] [rounds]
 */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <fcntl.h>
#include <gbm.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define W 512
#define H 512
#define DIE(...) do { printf(__VA_ARGS__); puts(""); return 1; } while (0)

static float px[W * H * 4];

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
	static const GLenum fmt[] = { GL_RGBA8, GL_RGBA16F, GL_RGBA32F };
	static const char * const fn[] = { "RGBA8", "RGBA16F", "RGBA32F" };
	static const GLenum db[] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
				     GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3 };
	int rounds = argc > 2 ? atoi(argv[2]) : 1, total = 0;
	int fd = open(argc > 1 ? argv[1] : "/dev/dri/renderD129", O_RDWR);
	struct gbm_device *gbm = fd < 0 ? NULL : gbm_create_device(fd);
	EGLDisplay d;
	EGLContext c;
	GLuint p, vao;
	GLint ok;

	if (!gbm)
		DIE("no gbm device");
	d = eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, gbm, NULL);
	eglInitialize(d, NULL, NULL);
	eglBindAPI(EGL_OPENGL_ES_API);
	c = eglCreateContext(d, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, ca);
	if (!c || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c))
		DIE("context %x", eglGetError());
	puts((const char *)glGetString(GL_RENDERER));

	p = glCreateProgram();
	/* inst 0: depth rises with x; inst 1: falls with x */
	glAttachShader(p, sh(GL_VERTEX_SHADER, "#version 300 es\n"
		"flat out int i; void main() { vec2 a = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;"
		"i = gl_InstanceID; gl_Position = vec4(a, (i == 0 ? a.x : -a.x) * 0.9, 1); }"));
	glAttachShader(p, sh(GL_FRAGMENT_SHADER, "#version 300 es\n"
		"precision highp float; flat in int i; layout(location=0) out vec4 o[4];"
		"void main() { for (int k = 0; k < 4; k++)"
		" o[k] = i == 0 ? vec4(float(k + 1) * 0.2, 0, 1, 1) : vec4(0, float(k + 1) * 0.2, 0, 1); }"));
	glLinkProgram(p);
	glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok)
		DIE("link failed");
	glUseProgram(p);
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glEnable(GL_DEPTH_TEST);
	glViewport(0, 0, W, H);

	for (int f = 0; f < 3; f++)
	for (int n = 1; n <= 4; n *= 2)
	for (int s = 0; s <= 4; s += 4) {
		GLuint fb[2], rb[9];
		int bad = 0;

		glGenFramebuffers(2, fb);
		glGenRenderbuffers(9, rb);
		for (int k = 0; k < 2 * n; k++) {
			glBindFramebuffer(GL_FRAMEBUFFER, fb[k / n]);
			glBindRenderbuffer(GL_RENDERBUFFER, rb[k]);
			glRenderbufferStorageMultisample(GL_RENDERBUFFER, k < n ? s : 0, fmt[f], W, H);
			glFramebufferRenderbuffer(GL_FRAMEBUFFER, db[k % n], GL_RENDERBUFFER, rb[k]);
		}
		glBindFramebuffer(GL_FRAMEBUFFER, fb[0]);
		glBindRenderbuffer(GL_RENDERBUFFER, rb[8]);
		glRenderbufferStorageMultisample(GL_RENDERBUFFER, s, GL_DEPTH32F_STENCIL8, W, H);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rb[8]);
		if (glGetError() || glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			printf("%-8s x%d %dx: not supported\n", fn[f], n, s ? s : 1);
			goto next;
		}
		for (int r = 0; r < rounds; r++) {
			glBindFramebuffer(GL_FRAMEBUFFER, fb[0]);
			glDrawBuffers(n, db);
			glClearColor(1, 1, 1, 1);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
			glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, 2);
			for (int k = 0; k < n; k++) {
				GLenum one[4] = { GL_NONE, GL_NONE, GL_NONE, GL_NONE };

				one[k] = db[k];
				glBindFramebuffer(GL_READ_FRAMEBUFFER, fb[0]);
				glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb[1]);
				glReadBuffer(db[k]);
				glDrawBuffers(k + 1, one);
				glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
				glBindFramebuffer(GL_READ_FRAMEBUFFER, fb[1]);
				glReadBuffer(db[k]);
				if (f) {
					glReadPixels(0, 0, W, H, GL_RGBA, GL_FLOAT, px);
				} else {
					static unsigned char b[W * H * 4];

					glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, b);
					for (int i = 0; i < W * H * 4; i++)
						px[i] = b[i] / 255.0f;
				}
				for (int i = 0; i < W * H; i++) {
					int x = i % W, a = x < W / 2;
					float v = (k + 1) * 0.2f, *q = px + i * 4;

					if (abs(x - W / 2) <= 1)
						continue;	/* where the planes cross */
					if (fabsf(q[0] - (a ? v : 0)) > 0.004f ||
					    fabsf(q[1] - (a ? 0 : v)) > 0.004f ||
					    fabsf(q[2] - (a ? 1 : 0)) > 0.004f || q[3] != 1)
						bad++;
				}
			}
		}
		printf("%-8s x%d %dx: %d wrong, GL error %x\n", fn[f], n, s ? s : 1, bad, glGetError());
		total += bad;
next:
		glDeleteFramebuffers(2, fb);
		glDeleteRenderbuffers(9, rb);
	}
	printf("%s\n", total ? "FAIL" : "PASS");
	return !!total;
}
