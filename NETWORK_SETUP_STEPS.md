# Steps to Add Network Traffic Passing to Minimal Kernel

## Overview
Add minimal network driver to receive and pass traffic through the kernel.

## Files Added
- `network.h` - Network driver header (~20 lines)
- `network.c` - Network driver implementation (~95 lines)
- `send_traffic.py` - Traffic simulation script

## Implementation Steps

### Step 1: Add Network Driver Files
✅ Already created:
- `network.h` - Packet structure and function declarations
- `network.c` - e1000 driver implementation

### Step 2: Update kernel.c
✅ Already updated:
- Added `#include "network.h"`
- Modified `kmain()` to:
  - Initialize network
  - Poll for packets
  - Display packet count

### Step 3: Update Makefile
✅ Already updated:
- Added `network.o` to link step
- Added `network.o` compilation rule
- Added `run-net` target for QEMU with networking

### Step 4: Build Kernel
```bash
make clean
make
```

### Step 5: Run Kernel with Networking
```bash
make run-net
```

This starts QEMU with:
- Network device: e1000 (Intel)
- Network mode: user (guest IP: 10.0.2.15)

### Step 6: Send Traffic (from another terminal)

**Option A: Using Python script**
```bash
python3 send_traffic.py ping 10
python3 send_traffic.py scapy 10
python3 send_traffic.py ddos 100
```

**Option B: Using ping**
```bash
ping 10.0.2.15
```

**Option C: Using hping3**
```bash
hping3 -1 10.0.2.15
```

**Option D: Using Scapy (Python)**
```python
from scapy.all import *
send(IP(dst="10.0.2.15")/ICMP())
```

## What the Code Does

### network.c (95 lines)
1. **PCI Scan** - Finds e1000 card (assumes QEMU default location)
2. **Initialize** - Resets card, sets up receive descriptors
3. **Enable Receive** - Starts receiving packets
4. **Poll Packets** - Checks for incoming packets, returns packet structure

### kernel.c (updated)
1. **Initialize Network** - Calls `init_network()`
2. **Poll Loop** - Continuously checks for packets
3. **Display Count** - Shows number of packets received
4. **Pass Traffic** - Currently just receives (no forwarding needed for minimal)

## Testing

### Test 1: Basic Packet Reception
```bash
# Terminal 1: Run kernel
make run-net

# Terminal 2: Send packets
ping 10.0.2.15
```

**Expected:** Kernel screen shows "Packets received: X" increasing

### Test 2: Rapid Packets (DDoS simulation)
```bash
# Terminal 1: Run kernel
make run-net

# Terminal 2: Send rapid packets
python3 send_traffic.py ddos 100
```

**Expected:** Packet count increases rapidly

### Test 3: Multiple Source IPs
```bash
# Terminal 2: Send from different IPs
python3 send_traffic.py scapy 50
```

**Expected:** All packets received

## Code Size

- **network.h**: ~20 lines
- **network.c**: ~95 lines
- **kernel.c changes**: ~30 lines
- **Total added**: ~145 lines

## Limitations (Minimal Implementation)

- ✅ Receives packets
- ✅ Extracts source IP
- ✅ Displays packet count
- ❌ No packet forwarding (just receives)
- ❌ No packet dropping
- ❌ No policy checking (yet)
- ❌ Polling only (no interrupts)

## Next Steps (Optional)

1. **Add Policy Checking** - Check packet rate, drop if threshold exceeded
2. **Add Packet Forwarding** - Forward allowed packets
3. **Add Statistics** - Track per-IP packet counts
4. **Add CLI** - Configure policy via commands

## Troubleshooting

### No packets received?
- Check QEMU networking: `make run-net` (not `make run`)
- Check guest IP: Should be 10.0.2.15
- Check network driver initialized: Should see "Network ready" message

### Compilation errors?
- Make sure `network.h` and `network.c` are in same directory
- Run `make clean` then `make`

### QEMU networking not working?
- Try: `qemu-system-i386 -kernel kernel.bin -netdev user,id=net0 -device e1000,netdev=net0`
- Check if network device is detected (should see "Network ready")

