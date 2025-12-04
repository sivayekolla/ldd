#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>

struct gps_coordinate {
    int latitude;  // Scaled value, e.g., 12345 = 12.345
    int longitude; // Scaled value
    int altitude;  // Scaled value
};

int main() {
    int fd = open("/dev/gps_driver", O_WRONLY);
    if (fd == -1) {
        perror("Failed to open device");
        return 1;
    }

    struct gps_coordinate new_coord = {12345, 67890, 1000};  // Sample data
    ssize_t bytes_written = write(fd, &new_coord, sizeof(new_coord));
    if (bytes_written < 0) {
        perror("Failed to write data");
        close(fd);
        return 1;
    }

    printf("Successfully pushed GPS data\n");
    close(fd);
    return 0;
}

