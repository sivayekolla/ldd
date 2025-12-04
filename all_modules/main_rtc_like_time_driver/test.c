#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include<string.h>

#define RTCDRV_IOC_MAGIC  'r'
#define RTCDRV_IOC_ENABLE  _IO(RTCDRV_IOC_MAGIC, 1)
#define RTCDRV_IOC_DISABLE _IO(RTCDRV_IOC_MAGIC, 2)

void print_time(unsigned long long t) {
    printf("driver time: %llu\n", t);
}

int main(int argc, char **argv) {
    const char *dev = "/dev/rtc_like";
    int fd = open(dev, O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    if (argc >= 2 && strcmp(argv[1], "get") == 0) {
        unsigned long long t;
        ssize_t r = read(fd, &t, sizeof(t));
        if (r == sizeof(t)) print_time(t);
        else perror("read");
    } else if (argc >= 3 && strcmp(argv[1], "set") == 0) {
        unsigned long long newt = strtoull(argv[2], NULL, 10);
        if (write(fd, &newt, sizeof(newt)) != sizeof(newt)) perror("write");
    } else if (argc >= 2 && strcmp(argv[1], "enable") == 0) {
        if (ioctl(fd, RTCDRV_IOC_ENABLE) < 0) perror("ioctl enable");
    } else if (argc >= 2 && strcmp(argv[1], "disable") == 0) {
        if (ioctl(fd, RTCDRV_IOC_DISABLE) < 0) perror("ioctl disable");
    } else {
        printf("Usage: %s get | set <seconds> | enable | disable\n", argv[0]);
    }

    close(fd);
    return 0;
}
