#include <stdio.h>
#include <fcntl.h>
#include <sys/ioctl.h>

struct mydata {
    int value;    // single member
};

#define IOCTL_SET_DATA _IOW('x', 1, struct mydata)

int main(void)
{
    int fd = open("/dev/structdev", O_RDWR);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    struct mydata d;   // stack-allocated struct
    d.value = 123;

    // Passing the address of the struct to kernel via ioctl
    ioctl(fd, IOCTL_SET_DATA, &d);

    close(fd);
    return 0;
}

