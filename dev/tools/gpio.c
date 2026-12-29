// SPDX-License-Identifier: GPL-2.0-only
/*
 * gpio CHIPLABEL_LINE_NAME get LINE | hold LINE VALUE SECONDS
 * get: read the level without changing the direction; hold: drive an output
 */
#include <fcntl.h>
#include <linux/gpio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	char path[32];
	int i;

	if (argc < 4)
		return 1;
	for (i = 0; i < 80; i++) {
		struct gpiochip_info ci = {0};
		struct gpio_v2_line_info li = {0};
		struct gpio_v2_line_request rq = {0};
		struct gpio_v2_line_values d = { .mask = 1 };
		int fd;

		snprintf(path, sizeof(path), "/dev/gpiochip%d", i);
		fd = open(path, O_RDWR | O_CLOEXEC);
		if (fd < 0)
			continue;
		if (ioctl(fd, GPIO_GET_CHIPINFO_IOCTL, &ci) || strcmp(ci.label, argv[1])) {
			close(fd);
			continue;
		}
		li.offset = rq.offsets[0] = atoi(argv[3]);
		ioctl(fd, GPIO_V2_GET_LINEINFO_IOCTL, &li);
		rq.num_lines = 1;
		if (!strcmp(argv[2], "hold")) {
			rq.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
			rq.config.num_attrs = 1;
			rq.config.attrs[0].mask = 1;
			rq.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
			rq.config.attrs[0].attr.values = atoi(argv[4]);
		}
		if (ioctl(fd, GPIO_V2_GET_LINE_IOCTL, &rq)) {
			perror("request");
			return 1;
		}
		ioctl(rq.fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &d);
		printf("%s-%s: %s level %d\n", argv[1], argv[3],
		       li.flags & GPIO_V2_LINE_FLAG_OUTPUT ? "output" : "not output", (int)(d.bits & 1));
		fflush(stdout);
		if (argc > 5)
			sleep(atoi(argv[5]));
		return 0;
	}
	puts("no chip");
	return 1;
}
