#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
 
int main()
{
    int fd = open("/dev/file_access_ok", O_RDWR);
    if (fd < 0) {
        perror("open");
        return -1;
    }
 
    char buf[64];
 
    /* Write to device */
    snprintf(buf, sizeof(buf), "Hello kernel!");
    write(fd, buf, strlen(buf));
 
    /* Read from device */
    memset(buf, 0, sizeof(buf));
    read(fd, buf, sizeof(buf)-1);
    printf("Read from kernel: %s\n", buf);
 
    close(fd);
    return 0;
}
