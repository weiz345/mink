#!/usr/bin/env python3
"""
Traffic simulation script for minimal kernel
Sends packets to the kernel running in QEMU
"""

import time
import subprocess
import sys

# QEMU guest IP (default for user-mode networking)
GUEST_IP = "10.0.2.15"

def send_ping(count=10):
    """Send ICMP ping packets"""
    print(f"Sending {count} ping packets to {GUEST_IP}...")
    try:
        subprocess.run(["ping", "-c", str(count), GUEST_IP], check=False)
    except FileNotFoundError:
        print("Error: ping command not found")
        print("On Windows, try: ping -n", count, GUEST_IP)

def send_hping(count=10):
    """Send packets using hping3"""
    print(f"Sending {count} packets using hping3...")
    try:
        subprocess.run(["hping3", "-1", "-c", str(count), GUEST_IP], check=False)
    except FileNotFoundError:
        print("Error: hping3 not found")
        print("Install with: sudo apt-get install hping3")

def send_scapy(count=10):
    """Send packets using Scapy"""
    try:
        from scapy.all import IP, ICMP, send
        print(f"Sending {count} ICMP packets using Scapy...")
        for i in range(count):
            packet = IP(dst=GUEST_IP)/ICMP()
            send(packet, verbose=0)
            time.sleep(0.1)
        print("Packets sent!")
    except ImportError:
        print("Error: Scapy not installed")
        print("Install with: pip install scapy")
    except Exception as e:
        print(f"Error sending packets: {e}")

def send_ddos_simulation(count=100, delay=0.01):
    """Simulate DDoS attack - rapid packet sending"""
    try:
        from scapy.all import IP, ICMP, send
        print(f"Simulating DDoS: Sending {count} packets rapidly...")
        for i in range(count):
            # Vary source IP slightly to simulate multiple attackers
            src_ip = f"192.168.1.{1 + (i % 254)}"
            packet = IP(src=src_ip, dst=GUEST_IP)/ICMP()
            send(packet, verbose=0)
            time.sleep(delay)
        print("DDoS simulation complete!")
    except ImportError:
        print("Error: Scapy not installed")
        print("Install with: pip install scapy")
    except Exception as e:
        print(f"Error: {e}")

def main():
    print("=" * 60)
    print("Traffic Simulation for Minimal Kernel")
    print("=" * 60)
    print(f"Target: {GUEST_IP} (QEMU guest)")
    print()
    print("Available methods:")
    print("1. Ping (built-in, works on most systems)")
    print("2. hping3 (if installed)")
    print("3. Scapy (Python, if installed)")
    print("4. DDoS simulation (Scapy, rapid packets)")
    print()
    
    if len(sys.argv) > 1:
        method = sys.argv[1]
    else:
        method = input("Choose method (1-4) or 'ping'/'hping'/'scapy'/'ddos': ").strip().lower()
    
    if method in ['1', 'ping']:
        count = int(sys.argv[2]) if len(sys.argv) > 2 else 10
        send_ping(count)
    elif method in ['2', 'hping']:
        count = int(sys.argv[2]) if len(sys.argv) > 2 else 10
        send_hping(count)
    elif method in ['3', 'scapy']:
        count = int(sys.argv[2]) if len(sys.argv) > 2 else 10
        send_scapy(count)
    elif method in ['4', 'ddos']:
        count = int(sys.argv[2]) if len(sys.argv) > 2 else 100
        delay = float(sys.argv[3]) if len(sys.argv) > 3 else 0.01
        send_ddos_simulation(count, delay)
    else:
        print("Unknown method. Using ping...")
        send_ping(10)

if __name__ == "__main__":
    main()

