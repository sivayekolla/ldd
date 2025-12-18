#include <gpiod.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

// GPIO structure
struct gpio_handle {
    struct gpiod_chip *chip;
    struct gpiod_line *line;
    int offset;
};

// Initialize GPIO
struct gpio_handle* gpio_init(const char *chipname, int line_offset, int direction) {
    struct gpio_handle *gpio = malloc(sizeof(struct gpio_handle));
    
    gpio->chip = gpiod_chip_open_by_name(chipname);
    if (!gpio->chip) {
        fprintf(stderr, "Error opening chip %s\n", chipname);
        free(gpio);
        return NULL;
    }
    
    gpio->line = gpiod_chip_get_line(gpio->chip, line_offset);
    if (!gpio->line) {
        fprintf(stderr, "Error getting line %d\n", line_offset);
        gpiod_chip_close(gpio->chip);
        free(gpio);
        return NULL;
    }
    
    gpio->offset = line_offset;
    
    if (direction == 0) { // INPUT
        if (gpiod_line_request_input(gpio->line, "gpio_driver") < 0) {
            fprintf(stderr, "Error setting line as input\n");
            gpiod_chip_close(gpio->chip);
            free(gpio);
            return NULL;
        }
    } else { // OUTPUT
        if (gpiod_line_request_output(gpio->line, "gpio_driver", 0) < 0) {
            fprintf(stderr, "Error setting line as output\n");
            gpiod_chip_close(gpio->chip);
            free(gpio);
            return NULL;
        }
    }
    
    return gpio;
}

// Write GPIO value
void gpio_write(struct gpio_handle *gpio, int value) {
    if (gpio && gpio->line) {
        gpiod_line_set_value(gpio->line, value);
    }
}

// Read GPIO value
int gpio_read(struct gpio_handle *gpio) {
    if (gpio && gpio->line) {
        return gpiod_line_get_value(gpio->line);
    }
    return -1;
}

// Cleanup GPIO
void gpio_cleanup(struct gpio_handle *gpio) {
    if (gpio) {
        if (gpio->line) {
            gpiod_line_release(gpio->line);
        }
        if (gpio->chip) {
            gpiod_chip_close(gpio->chip);
        }
        free(gpio);
    }
}

// Example usage
int main() {
    printf("GPIO Driver Test\n");
    
    // GPIO60 (P9_12) as output
    struct gpio_handle *led = gpio_init("gpiochip0", 60, 1);
    if (!led) {
        printf("Failed to initialize GPIO\n");
        return 1;
    }
    
    // Blink LED 5 times
    for (int i = 0; i < 5; i++) {
        gpio_write(led, 1);
        printf("LED ON\n");
        sleep(1);
        
        gpio_write(led, 0);
        printf("LED OFF\n");
        sleep(1);
    }
    
    gpio_cleanup(led);
    return 0;
}
