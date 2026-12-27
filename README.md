# Computer Network Labs

A collection of university networking labs using Mininet, Open vSwitch,
Switchyard, and C sockets, from Ethernet frames up to concurrent TCP servers. I ran the experiments, checked the results, and documented how the
network behavior matched the implementation. Each write-up describes the
course-provided materials and my contributions.

| Lab | What it demonstrates |
| --- | --- |
| [Mininet and OpenFlow Routing](mininet-openflow-routing/) | Custom topologies, link-delay measurements, and manual OpenFlow rules that let one host pair communicate over the shortest path. |
| [Static IPv4 Router](switchyard-static-ipv4-router/) | Longest-prefix match, ARP resolution, and ICMP Echo Replies in a software router that connects three subnets. |
| [Layer 2 Learning Switch](switchyard-learning-switch/) | MAC address learning and a comparison of timeout, LRU, and traffic-volume eviction policies. |
| [ARP Request Handling and Caching](arp-request-handling-local-reply-and-caching/) | Local ARP replies and IP-to-MAC caching, with packet-level test scenarios. |
| [Layer 2 Flooding Hub](switchyard-hub/) | Flooding frames across ports and verifying the behavior with Switchyard and Mininet. |
| [Socket Programming in C](socket-programming-unix-and-tcp/) | Unix domain and TCP sockets, and a small protocol that carries menus, text, and binary files over one connection. |
| [Concurrent TCP Servers](concurrent-tcp-servers-fork-and-select/) | Signal handling, and two ways to serve several clients at once: `fork()` and `select()`. |

**Start with [Mininet and OpenFlow Routing](mininet-openflow-routing/).** With
four manual flow rules installed, the selected host pair communicated in both
directions. The other ten directed host pairs failed as expected.