// kernel.c
void main() {
    const char *message = "Hello, World! This is a kernel.";
    
    // Simple code to write the message directly to video memory
    unsigned short *video_memory = (unsigned short *)0xB8000;
    
    // Loop through the string and print it to the screen
    for (int i = 0; message[i] != '\0'; i++) {
        video_memory[i] = (unsigned short)message[i] | 0x0F00;  // 0x0F00 sets the text color to white
    }
    
    // Infinite loop to prevent the kernel from exiting
    while (1) {}
}

