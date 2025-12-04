#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdlib.h>

#define GPS_IOCTL_CLEAR_HISTORY _IO('G', 1)

int main() {
    int fd = open("/dev/gps_device", O_RDWR); // Open device file

    if (fd < 0) {
        perror("Failed to open device");
        return 1;
    }

    printf("Sending IOCTL to clear history...\n");

    // Send IOCTL to clear GPS history
    int ret = ioctl(fd, GPS_IOCTL_CLEAR_HISTORY);

    if (ret < 0) {
        perror("IOCTL error");
    } else {
        printf("History cleared successfully!\n");
    }

    close(fd);
    return 0;
}

