# Static IPv4 Router: Longest-Prefix Match, ARP Resolution and ICMP Echo (Switchyard + Mininet)

> Coursework project (Computer Networks), final Switchyard lab. The course supplied the specification, the test suites and the Mininet topology; there was no router template for this lab, so it extends my router from the [ARP lab](../arp-request-handling-local-reply-and-caching/). The assigned tasks were implemented using course materials and AI assistance. I ran the experiments and verified the results, and documented the implementation with AI assistance to support my understanding.

Environment: Ubuntu Linux virtual machine running via Oracle VirtualBox, utilizing Mininet and Switchyard.

## Summary

The ARP lab ended with a router that could answer ARP but could not forward anything. This lab completes it, in three stages:

1. **Decide:** load a static forwarding table from a file and choose a route by longest-prefix match (LPM).
2. **Forward:** decrement the TTL, resolve the next hop's MAC address with ARP if it is unknown, rewrite the Ethernet header and send the packet.
3. **Respond:** answer pings addressed to the router itself with an ICMP Echo Reply.

**Result:** in Mininet, the client and both servers, each on a different subnet, can all ping each other and the router through this Python program.

## Repository layout

```text
switchyard-static-ipv4-router/
├── 1-Forwarding-packets/
│   ├── 1-Forwarding-table-lookup/
│   │   ├── myrouter_fwd_table_lookup.py          # stage 1: LPM decision only
│   │   ├── forwarding_table.txt
│   │   └── NoTestcasesHere.txt                   # course note: no tests for this stage
│   └── 2-Forwarding-packet-and-ARP/
│       ├── myrouter_arpREQ_fwdPkt.py             # stage 2: + forwarding and ARP requests
│       ├── router_tests_arpREQ_fwdPkt.py         # provided tests (26 steps)
│       ├── common.py                             # ARP timeout (1 s) and attempts per port (1)
│       └── forwarding_table.txt
├── 2-Responding-to-ICMP-echo-requests/
│   ├── myrouter_arpREQ_fwdPkt.py                 # stage 3: + ICMP Echo Reply (final router)
│   ├── router_tests_arpREQ_fwdPkt_icmp.py        # provided tests (30 steps)
│   ├── start_mininet.py                          # provided topology
│   ├── common.py
│   └── forwarding_table.txt
└── README.md
```

## Test network

```text
  server1 192.168.100.1 --- router-eth0 192.168.100.2
  server2 192.168.200.1 --- router-eth1 192.168.200.2
  client  10.1.1.1      --- router-eth2 10.1.1.2
```

Forwarding table (`forwarding_table.txt`):

| Network | Mask | Next hop | Interface |
| :--- | :--- | :--- | :--- |
| `192.168.100.0` | `255.255.255.0` | `192.168.100.1` | `router-eth0` |
| `192.168.200.0` | `255.255.255.0` | `192.168.200.1` | `router-eth1` |
| `10.1.0.0` | `255.255.0.0` | `10.1.1.1` | `router-eth2` |

## What happens to a packet

```text
packet in
 ├─ ARP ───────────────► learn the sender; answer if it is a request for a known IP
 └─ IPv4
     ├─ for the router ► Echo Request? send Echo Reply : drop
     └─ for others ────► LPM lookup ─ no route ► drop
                              │
                         TTL - 1
                              │
                         next-hop MAC in cache? ─ no ► ARP on each port ─ no answer ► drop
                              │
                         rewrite Ethernet src/dst ► send
```

### 1. Longest-prefix match

Each table line becomes an `IPv4Network` with a next hop and an interface. The lookup scans every entry and keeps the matching one with the longest prefix. This is O(n) per packet, which is fine for three routes; real routers use tries or TCAM.

### 2. Forwarding and ARP resolution

* The **IP addresses stay the same** from end to end, while the **Ethernet addresses change at every hop**: the source becomes the output port's MAC and the destination becomes the next hop's MAC.
* On a cache miss, the router sends an ARP request on each port in name order and waits up to 1 second per port. It stops at the first matching reply, and drops the packet if there is none.
* Asking on *every* port is required by the assignment. A real router would ask only on the output interface, which it already knows from the lookup.

### 3. ICMP Echo Reply

The reply copies the identifier, sequence number and data from the request, so the sender can match it to its ping. Source and destination addresses are swapped, and it leaves on the port the request arrived on. Echo Requests for other hosts are forwarded like any other packet.

## Verification

### Switchyard scenarios

| Suite | Covers | Result in the lab VM |
| :--- | :--- | :--- |
| Stage 2 | ARP miss, timeout and retry on the next port, ARP replies, forwarding in 3 directions | **26 of 26 steps pass** |
| Stage 3 | all of the above, plus ICMP forwarding and Echo Reply | **30 of 30 steps pass** |

### Mininet

With the stage 3 router running, `pingall` gives:

```text
client  -> router server1 server2
router  -> X X X
server1 -> client router server2
server2 -> client router server1
*** Results: 25% dropped (9/12 received)
```

This is the result the assignment expects. The three failures are pings *started by* the router node, which this program does not handle.

## Limitations and observations

These come from reading the code; I did not test them.

* **ARP resolution blocks the router.** While waiting for a reply it reads one packet per attempt. If that packet is something else, it is not forwarded or answered, and the wait on that port ends. A real router would queue packets per next hop and keep working. The assignment asked for a version without threads.
* **No ICMP errors.** TTL expiry, missing routes and unreachable hosts are silent, so `traceroute` would not work. The assignment guarantees that TTL stays above 0.
* **The ARP cache never expires and trusts every sender**, as in the previous lab.
* **Static routes only.** The table is read once at startup.

## What this project demonstrates

* Building a working router step by step, from table lookup to end-to-end `ping`.
* Understanding what changes at each hop (MAC addresses, TTL) and what does not (IP addresses).
* Validating the same router with scripted packets and in a live Mininet network.

## Reproduce

```bash
# scripted tests (no root needed)
cd 1-Forwarding-packets/2-Forwarding-packet-and-ARP
swyard -t router_tests_arpREQ_fwdPkt.py myrouter_arpREQ_fwdPkt.py

cd ../../2-Responding-to-ICMP-echo-requests
swyard -t router_tests_arpREQ_fwdPkt_icmp.py myrouter_arpREQ_fwdPkt.py

# live network
sudo python3 start_mininet.py
mininet> xterm router          # router# swyard ./myrouter_arpREQ_fwdPkt.py
mininet> pingall
```
