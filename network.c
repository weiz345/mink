#include "network.h"

// e1000 registers
#define E1000_CTRL     0x0000
#define E1000_STATUS   0x0008
#define E1000_RCTL     0x0100
#define E1000_RAL      0x5400  // Receive Address Low (MAC)
#define E1000_RAH      0x5404  // Receive Address High (MAC)
#define E1000_RDBAL    0x2800
#define E1000_RDBAH    0x2804
#define E1000_RDLEN    0x2808
#define E1000_RDH      0x2810
#define E1000_RDT      0x2818
#define E1000_IMS      0x00D0
#define E1000_IMC      0x00D8

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA   0xCFC

struct rx_desc {
    uint64_t addr;
    uint16_t length;
    uint16_t checksum;
    uint8_t status;
    uint8_t errors;
    uint16_t special;
} __attribute__((packed));

static uint32_t mmio_base = 0;
static struct rx_desc rx_ring[16];
static uint8_t rx_buf[16][2048];
static uint16_t rx_tail = 15;

static uint32_t mmio_read(uint32_t r) { return *(volatile uint32_t*)(mmio_base + r); }
static void mmio_write(uint32_t r, uint32_t v) { *(volatile uint32_t*)(mmio_base + r) = v; }

static uint32_t find_e1000(void) {
    // Scan PCI bus 0, devices 0-31 (QEMU can put e1000 anywhere)
    for (uint8_t device = 0; device < 32; device++) {
        for (uint8_t func = 0; func < 8; func++) {
            uint32_t addr = 0x80000000 | (device << 11) | (func << 8);
            asm volatile("outl %0, %1" : : "a"(addr), "Nd"(PCI_CONFIG_ADDRESS));
            uint32_t id = 0;
            asm volatile("inl %1, %0" : "=a"(id) : "Nd"(PCI_CONFIG_DATA));
            
            // Check if device exists (0xFFFF means no device)
            if (id == 0xFFFFFFFF || id == 0x00000000) {
                if (func == 0) break;  // No device at this slot, skip other functions
                continue;
            }
            
            uint16_t vendor = id & 0xFFFF;
            uint16_t dev_id = (id >> 16) & 0xFFFF;
            
            // Check if it's e1000 (Intel 0x8086, e1000 0x100E)
            if (vendor == 0x8086 && dev_id == 0x100E) {
                // Found e1000! Read BAR0 (MMIO base)
                asm volatile("outl %0, %1" : : "a"(addr | 0x10), "Nd"(PCI_CONFIG_ADDRESS));
                uint32_t bar0 = 0;
                asm volatile("inl %1, %0" : "=a"(bar0) : "Nd"(PCI_CONFIG_DATA));
                // Enable memory space and bus master
                asm volatile("outl %0, %1" : : "a"(addr | 0x04), "Nd"(PCI_CONFIG_ADDRESS));
                uint32_t cmd = 0;
                asm volatile("inl %1, %0" : "=a"(cmd) : "Nd"(PCI_CONFIG_DATA));
                asm volatile("outl %0, %1" : : "a"(addr | 0x04), "Nd"(PCI_CONFIG_ADDRESS));
                asm volatile("outl %0, %1" : : "a"(cmd | 0x06), "Nd"(PCI_CONFIG_DATA));
                return bar0 & 0xFFFFFFF0;
            }
        }
    }
    return 0;  // Not found
}

int init_network(void) {
    mmio_base = find_e1000();
    if (!mmio_base) return 0;  // Return 0 if not found
    
    // Reset card
    mmio_write(E1000_CTRL, mmio_read(E1000_CTRL) | (1 << 26));
    while (mmio_read(E1000_CTRL) & (1 << 26));
    
    // Disable receive while setting up
    uint32_t rctl = mmio_read(E1000_RCTL);
    mmio_write(E1000_RCTL, rctl & ~(1 << 1));  // Clear EN bit
    
    // Set up receive descriptor ring
    uint32_t ring_addr = (uint32_t)rx_ring;
    mmio_write(E1000_RDBAL, ring_addr);
    mmio_write(E1000_RDBAH, 0);
    mmio_write(E1000_RDLEN, sizeof(rx_ring));
    
    // Initialize descriptors - clear status, set buffer addresses
    for (int i = 0; i < 16; i++) {
        // Fix pointer cast warning - use proper address calculation
        uint32_t buf_addr = (uint32_t)rx_buf[i];
        rx_ring[i].addr = (uint64_t)buf_addr;  // Lower 32 bits
        rx_ring[i].status = 0;  // Clear all status bits (card will set DD bit when done)
        rx_ring[i].length = 0;
        rx_ring[i].checksum = 0;
        rx_ring[i].errors = 0;
        rx_ring[i].special = 0;
    }
    
    // Don't set MAC filtering - promiscuous mode accepts all packets
    // The card will use QEMU's assigned MAC automatically
    
    // Set head and tail pointers
    // RDH = where card is reading (starts at 0)
    // RDT = last descriptor we've processed (set to 15, so card can write to 0)
    mmio_write(E1000_RDH, 0);
    mmio_write(E1000_RDT, 15);  // Card can write to descriptors 0-15
    rx_tail = 15;  // We've "processed" up to descriptor 15
    
    // Disable interrupts (we're polling)
    mmio_write(E1000_IMC, 0xFFFFFFFF);
    
    // Wait a bit for link to come up
    for (volatile int i = 0; i < 100000; i++);
    
    // Check link status (for debugging - not used but good to check)
    // uint32_t status = mmio_read(E1000_STATUS);
    // Bit 1 = Link up
    
    // Configure receive control register
    // Bit 1 = EN (Enable)
    // Bit 15 = BAM (Broadcast Accept Mode)  
    // Bit 3 = UPE (Unicast Promiscuous - accept all unicast)
    // Bit 4 = MPE (Multicast Promiscuous - accept all multicast)
    // Bit 2 = LPE (Long Packet Enable - accept > 1522 bytes)
    // Bit 0 = Unused (reserved)
    rctl = (1 << 1)   // EN - Enable receive
         | (1 << 15)  // BAM - Broadcast accept mode
         | (1 << 3)   // UPE - Unicast promiscuous (accept ALL unicast packets)
         | (1 << 4)   // MPE - Multicast promiscuous (accept ALL multicast)
         | (1 << 2);  // LPE - Long packet enable
    mmio_write(E1000_RCTL, rctl);
    
    // Verify receive is enabled
    rctl = mmio_read(E1000_RCTL);
    if (!(rctl & (1 << 1))) {
        // Receive not enabled - something went wrong
        return 0;
    }
    
    return 1;  // Success
}

struct packet* receive_packet(void) {
    static struct packet pkt;
    
    // Get current head (where card is reading)
    uint16_t head = mmio_read(E1000_RDH) & 0xFFFF;
    
    // Calculate next descriptor to check
    uint16_t next = (rx_tail + 1) % 16;
    
    // Check if we have a packet (head != next means card has written to a descriptor)
    if (head == next) {
        return NULL;  // No new packets
    }
    
    // Memory barrier - ensure we read fresh descriptor data
    asm volatile("" ::: "memory");
    
    // Check if descriptor is done (DD bit = bit 0 in status byte)
    uint8_t status = rx_ring[next].status;
    if (!(status & 0x01)) {
        return NULL;  // Descriptor not done yet (card hasn't written to it)
    }
    
    // Also check EOP (End of Packet) bit = bit 1
    // For minimal version, we'll accept packets even without EOP
    // (EOP might not be set for fragmented packets)
    
    // Get packet length (subtract CRC if present)
    uint16_t len = rx_ring[next].length;
    if (len > MAX_PACKET_SIZE) len = MAX_PACKET_SIZE;
    if (len < 60) len = 60;  // Minimum Ethernet frame
    
    // Copy packet data
    for (int i = 0; i < len && i < MAX_PACKET_SIZE; i++) {
        pkt.data[i] = rx_buf[next][i];
    }
    pkt.length = len;
    
    // Extract IP addresses if packet is large enough
    // Ethernet header (14 bytes) + IP header starts at offset 14
    // IP src is at offset 12 within IP header = total offset 26
    if (len >= 34) {
        pkt.src_ip = *(uint32_t*)(rx_buf[next] + 26);
    } else {
        pkt.src_ip = 0;
    }
    
    // Clear descriptor status and advance tail
    rx_ring[next].status = 0;
    rx_ring[next].length = 0;
    rx_tail = next;
    mmio_write(E1000_RDT, rx_tail);
    
    return &pkt;
}

