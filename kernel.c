/* Minimal kernel - prints "Hello World" to VGA text buffer */
#include "network.h"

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
    print_string("Initializing network...", 0, 0);
    
    int net_ok = init_network();
    
    // Check if network initialized
    if (net_ok) {
        print_string("Network ready! Card found.", 1, 0);
        print_string("Receiving packets...", 2, 0);
        print_string("Note: Kernel receives only (no replies)", 3, 0);
        print_string("Ping won't get responses, but packets", 4, 0);
        print_string("are being received. Check QEMU window.", 5, 0);
    } else {
        print_string("Network init failed! Card not found.", 1, 0);
        print_string("Make sure you use: make run-net", 2, 0);
        print_string("(not just: make run)", 3, 0);
        print_string("QEMU must have -device e1000", 4, 0);
    }
    
    int packet_count = 0;
    int display_row = net_ok ? 6 : 5;
    
    // Display initial packet count
    print_string("Packets received: 0", display_row, 0);
    print_string("Waiting for packets...", display_row + 2, 0);
    
    // Helper function to convert number to string
    void display_count(int count) {
        char count_str[20];
        int n = count;
        int i = 0;
        
        if (n == 0) {
            count_str[0] = '0';
            count_str[1] = '\0';
        } else {
            char temp[20];
            while (n > 0) {
                temp[i++] = '0' + (n % 10);
                n /= 10;
            }
            for (int j = 0; j < i; j++) {
                count_str[j] = temp[i - 1 - j];
            }
            count_str[i] = '\0';
        }
        
        // Display stats
        print_string("Packets received: ", display_row, 0);
        print_string(count_str, display_row, 18);
    }
    
    // Main loop - receive and pass traffic
    int loop_count = 0;
    while(1) {
        struct packet* pkt = receive_packet();
        
        if (pkt != NULL) {
            packet_count++;
            display_count(packet_count);
            
            // Flash indicator
            if (packet_count % 2 == 0) {
                print_string("*** PACKET! ***", display_row + 1, 0);
            } else {
                print_string("                ", display_row + 1, 0);
            }
        }
        
        // Poll more frequently (don't sleep as long)
        loop_count++;
        if (loop_count % 1000 == 0) {
            asm("hlt");  // Sleep occasionally
            loop_count = 0;
        }
    }
}

