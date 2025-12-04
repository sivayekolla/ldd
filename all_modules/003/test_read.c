#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>

struct gps_coordinate {
    int latitude;
    int longitude;
    int altitude;
};

int main() {
    int fd = open("/dev/gps_driver", O_RDONLY);
    if (fd == -1) {
        perror("Failed to open device");
        return 1;
    }

    struct gps_coordinate coord;
    ssize_t bytes_read;

    bytes_read = read(fd, &coord, sizeof(coord));
    if (bytes_read < 0) {
        perror("Failed to read data");
        close(fd);
        return 1;
    }

    if (bytes_read == 0) {
        printf("No GPS data available\n");
    } else {
        printf("GPS Data: Latitude: %d, Longitude: %d, Altitude: %d\n",
               coord.latitude, coord.longitude, coord.altitude);
    }

    close(fd);
    return 0;
}

