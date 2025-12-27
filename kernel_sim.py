#!/usr/bin/env python3
"""
Python simulation of the minimal kernel
Simulates VGA text mode (80x25) and kernel execution
"""

import os
import time
import sys

# VGA text mode constants
VGA_WIDTH = 80
VGA_HEIGHT = 25
VGA_ADDRESS = 0xB8000

class VGABuffer:
    """Simulates the VGA text buffer"""
    def __init__(self):
        # Each character takes 2 bytes: [char, attribute]
        # Initialize with spaces and default attribute (0x07 = light grey on black)
        self.buffer = [[' ', 0x07] for _ in range(VGA_WIDTH * VGA_HEIGHT)]
    
    def clear(self):
        """Clear the screen (fill with spaces)"""
        for i in range(VGA_WIDTH * VGA_HEIGHT):
            self.buffer[i] = [' ', 0x07]
    
    def write_char(self, char, row, col, attr=0x07):
        """Write a character at position (row, col)"""
        if 0 <= row < VGA_HEIGHT and 0 <= col < VGA_WIDTH:
            index = row * VGA_WIDTH + col
            self.buffer[index] = [char, attr]
    
    def write_string(self, text, row, col, attr=0x07):
        """Write a string starting at position (row, col)"""
        for i, char in enumerate(text):
            if col + i < VGA_WIDTH:
                self.write_char(char, row, col + i, attr)
    
    def render(self):
        """Render the buffer to terminal"""
        os.system('clear' if os.name != 'nt' else 'cls')
        print("=" * 80)
        print("Minimal Kernel Simulation (VGA Text Mode 80x25)")
        print("=" * 80)
        print()
        
        for row in range(VGA_HEIGHT):
            line = ""
            for col in range(VGA_WIDTH):
                char, attr = self.buffer[row * VGA_WIDTH + col]
                # Simple attribute rendering (0x07 = normal, others could be colors)
                if attr == 0x07:
                    line += char
                else:
                    # For simplicity, just show the character
                    line += char
            print(line.rstrip())
        
        print()
        print("=" * 80)
        print("Simulation running... (Press Ctrl+C to exit)")
        print("=" * 80)


# Global VGA buffer instance
vga = VGABuffer()


def clear_screen():
    """Clear the VGA screen"""
    vga.clear()


def print_string(text, row, col):
    """Print a string to the VGA buffer"""
    vga.write_string(text, row, col, 0x07)


def kmain():
    """Main kernel function - equivalent to kernel.c"""
    clear_screen()
    print_string("Hello World from Minimal Kernel!", 12, 25)
    print_string("Press Ctrl+Alt+G to release mouse", 13, 20)
    
    # Render initial state
    vga.render()
    
    # Infinite loop (simulating hlt instruction)
    print("\nKernel entered main loop (simulating hlt instruction)...")
    try:
        while True:
            time.sleep(1)  # Simulate CPU halt
            # In a real kernel, this would be an infinite loop with hlt
            # For simulation, we just wait
    except KeyboardInterrupt:
        print("\n\nKernel simulation terminated.")


def boot():
    """Boot sequence - equivalent to boot.asm"""
    print("Booting minimal kernel...")
    print("Multiboot header: 0x1BADB002")
    print("Setting up stack...")
    print("Calling kmain()...\n")
    time.sleep(0.5)
    
    # Call the main kernel function
    kmain()


if __name__ == "__main__":
    try:
        boot()
    except KeyboardInterrupt:
        print("\n\nKernel simulation terminated by user.")
        sys.exit(0)

