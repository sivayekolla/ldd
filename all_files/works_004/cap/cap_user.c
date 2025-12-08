#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
 
#define DEVICE "/dev/cap_mod_dev"
#define IOCTL_PRIV_OP _IO('m', 1)
 
int main()
{
    int fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        return -1;
    }
 
    char buf[128];
    snprintf(buf, sizeof(buf), "Hello Kernel!");
    write(fd, buf, strlen(buf));
 
    read(fd, buf, sizeof(buf));
    printf("Read: %s\n", buf);
 
    int ret = ioctl(fd, IOCTL_PRIV_OP, 0);
    if (ret < 0)
        perror("Privileged ioctl");
 
    close(fd);
    return 0;
}
