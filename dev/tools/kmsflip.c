/* DEV: KMS page flip test without libdrm (static, nolibc).
 * kmsflip [frames [Hz]]: two dumb buffers, a white bar moving on a dark background,
 * one page flip per frame, waits for the event of each flip. */
#include "nolibc.h"
#include <drm/drm.h>
#include <drm/drm_mode.h>

static struct drm_mode_modeinfo modes[8];
static unsigned int conns[4], crtcs[4], encs[4];

static void die(const char *s)
{
	printf("kmsflip: %s failed, errno %d\n", s, errno);
	exit(1);
}

int main(int argc, char **argv)
{
	int frames = argc > 1 ? atoi(argv[1]) : 600, fd, i, n, m0 = 0;
	struct drm_mode_card_res res = { 0 };
	struct drm_mode_get_connector c = { 0 };
	struct drm_mode_crtc crtc = { 0 };
	unsigned int *va[2], fb[2], x, y, w, h, stride, old[2] = { ~0u, ~0u };
	long long first = 0, last = 0, min = 1LL << 60, max = 0;

	fd = open("/dev/dri/card0", O_RDWR);
	if (fd < 0)
		die("open card0");
	res.connector_id_ptr = (unsigned long)conns; res.count_connectors = 4;
	res.crtc_id_ptr = (unsigned long)crtcs; res.count_crtcs = 4;
	res.encoder_id_ptr = (unsigned long)encs; res.count_encoders = 4;
	if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res))
		die("GETRESOURCES");
	c.connector_id = conns[0];
	c.modes_ptr = (unsigned long)modes; c.count_modes = 8;
	if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &c))
		die("GETCONNECTOR");
	if (argc > 2) {
		for (m0 = 0; m0 < (int)c.count_modes; m0++)
			if ((int)modes[m0].vrefresh == atoi(argv[2]))
				break;
		if (m0 == (int)c.count_modes)
			die("find the mode");
	}
	w = modes[0].hdisplay; h = modes[0].vdisplay;
	printf("connector %u state %u, crtc %u, mode %s %ux%u@%u\n", conns[0],
	       c.connection, crtcs[0], modes[m0].name, w, h, modes[m0].vrefresh);

	for (i = 0; i < 2; i++) {
		struct drm_mode_create_dumb d = { .width = w, .height = h, .bpp = 32 };
		struct drm_mode_fb_cmd f = { .width = w, .height = h, .bpp = 32, .depth = 24 };
		struct drm_mode_map_dumb m = { 0 };

		if (ioctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &d))
			die("CREATE_DUMB");
		f.pitch = d.pitch; f.handle = d.handle; m.handle = d.handle;
		if (ioctl(fd, DRM_IOCTL_MODE_ADDFB, &f))
			die("ADDFB");
		fb[i] = f.fb_id; stride = d.pitch / 4;
		if (ioctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &m))
			die("MAP_DUMB");
		va[i] = mmap(NULL, d.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, m.offset);
		if (va[i] == MAP_FAILED)
			die("mmap");
		for (y = 0; y < h; y++)
			for (x = 0; x < w; x++)
				va[i][y * stride + x] = 0x102040;
	}

	crtc.crtc_id = crtcs[0]; crtc.fb_id = fb[0];
	crtc.set_connectors_ptr = (unsigned long)conns; crtc.count_connectors = 1;
	crtc.mode = modes[m0]; crtc.mode_valid = 1;
	if (ioctl(fd, DRM_IOCTL_MODE_SETCRTC, &crtc))
		die("SETCRTC");

	for (n = 0; n < frames; n++) {
		int b = !(n & 1);
		unsigned int bx = (n * 6) % (w - 90);
		struct drm_mode_crtc_page_flip pf = { .crtc_id = crtcs[0], .fb_id = fb[b],
						      .flags = DRM_MODE_PAGE_FLIP_EVENT };
		struct drm_event_vblank ev;
		long long t;

		for (y = 0; y < h; y++) {
			if (old[b] != ~0u)
				for (x = old[b]; x < old[b] + 90; x++)
					va[b][y * stride + x] = 0x102040;
			for (x = bx; x < bx + 90; x++)
				va[b][y * stride + x] = 0xffffff;
		}
		old[b] = bx;
		if (ioctl(fd, DRM_IOCTL_MODE_PAGE_FLIP, &pf))
			die("PAGE_FLIP");
		if (read(fd, &ev, sizeof(ev)) != sizeof(ev))
			die("read event");
		t = ev.tv_sec * 1000000LL + ev.tv_usec;
		if (n > 1) {
			if (t - last < min) min = t - last;
			if (t - last > max) max = t - last;
		}
		if (!n) first = t;
		last = t;
	}
	printf("%d flips, %lld us, interval %lld..%lld us\n", frames, last - first, min, max);
	return 0;
}
