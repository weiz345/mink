/* Minimal kernel - prints "Hello World" to VGA text buffer */
#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH 80
#define VGA_HEIGHT 25

void clear_screen() {
    char* video = (char*) VGA_ADDRESS;
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i += 2) {
        video[i] = ' ';
        video[i + 1] = 0x07;  // Light grey on black
    }
}

void print_string(char* str, int row, int col) {
    char* video = (char*) VGA_ADDRESS;
    int index = (row * VGA_WIDTH + col) * 2;
    int i = 0;
    while (str[i] != '\0') {
        video[index] = str[i];
        video[index + 1] = 0x07;  // Light grey on black
        index += 2;
        i++;
    }
}

void kmain(void) {
    clear_screen();
    print_string("Hello World from Minimal Kernel!", 12, 25);
    print_string("Press Ctrl+Alt+G to release mouse", 13, 20);
    
    // Infinite loop
    while(1) {
        asm("hlt");
    }
}

