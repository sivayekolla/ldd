cat > src/gpio_driver.c << 'EOF'
#include <stdio.h>
#include <gpiod.h>
#include <unistd.h>

int main() {
    const char *chipname = "gpiochip0";
    struct gpiod_chip *chip;
    struct gpiod_line *line;
    int ret;

    // Open GPIO chip
    chip = gpiod_chip_open_by_name(chipname);
    if (!chip) {
        perror("Open chip failed");
        return 1;
    }

    // Get GPIO line (using P9_12 - GPIO1_28 as example)
    line = gpiod_chip_get_line(chip, 28);
    if (!line) {
        perror("Get line failed");
        gpiod_chip_close(chip);
        return 1;
    }

    // Request line as output
    ret = gpiod_line_request_output(line, "gpio_test", 0);
    if (ret < 0) {
        perror("Request line as output failed");
        gpiod_chip_close(chip);
        return 1;
    }

    printf("Blinking LED on GPIO1_28 (P9_12)...\n");
    
    // Blink LED 5 times
    for (int i = 0; i < 5; i++) {
        gpiod_line_set_value(line, 1);
        printf("LED ON\n");
        sleep(1);
        
        gpiod_line_set_value(line, 0);
        printf("LED OFF\n");
        sleep(1);
    }

    // Release line and close chip
    gpiod_line_release(line);
    gpiod_chip_close(chip);

    printf("Done!\n");
    return 0;
}
EOF

