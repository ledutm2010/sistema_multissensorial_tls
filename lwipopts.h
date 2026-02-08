/*#ifndef __LWIPOPTS_H__
#define __LWIPOPTS_H__

#define NO_SYS                          1   // 🔄 necessário para altcp_tls
#define SYS_LIGHTWEIGHT_PROT            1

#define LWIP_SOCKET                     0
#define LWIP_NETCONN                    0

#define MEM_LIBC_MALLOC                 0
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (48 * 1024)   // aumenta heap

#define MEMP_NUM_PBUF                   32
#define MEMP_NUM_TCP_SEG                64
#define MEMP_NUM_TCP_PCB                8
#define MEMP_NUM_SYS_TIMEOUT            (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 1)

#define PBUF_POOL_SIZE                  32

#define LWIP_ARP                        1
#define LWIP_ETHERNET                   1
#define LWIP_ICMP                       1
#define LWIP_RAW                        1

#define LWIP_IPV4                       1
#define LWIP_TCP                        1
#define LWIP_UDP                        1
#define LWIP_DNS                        1
#define LWIP_DHCP                       1

#define TCP_MSS                         1460
#define TCP_WND                         (8 * TCP_MSS)
#define TCP_SND_BUF                     (8 * TCP_MSS)
#define TCP_SND_QUEUELEN                ((4 * TCP_SND_BUF) / TCP_MSS)

#define LWIP_TCP_KEEPALIVE              1
#define LWIP_NETIF_STATUS_CALLBACK      1
#define LWIP_NETIF_LINK_CALLBACK        1
#define LWIP_NETIF_HOSTNAME             1

// ================= MQTT =================
#define LWIP_MQTT                       1
#define MQTT_REQ_MAX_IN_FLIGHT          5
#define MQTT_OUTPUT_RINGBUF_SIZE        2048

// ================= ALTCP / TLS =================
#define LWIP_ALTCP                      1
#define LWIP_ALTCP_TLS                  1
#define LWIP_ALTCP_TLS_MBEDTLS          1
#define LWIP_ALTCP_TLS_MBEDTLS_HEAP_SIZE (32*1024)   // espaço dedicado TLS

// 🔐 TLS mbedTLS buffer
#define ALTCP_TLS_MBEDTLS_MEM_SIZE      8192  // 🔝 aumenta memória para handshake TLS com certificados grandes

#endif*/

#define NO_SYS                          1
#define SYS_LIGHTWEIGHT_PROT            1

#define LWIP_SOCKET                     0
#define LWIP_NETCONN                    0

// ===== MEMÓRIA =====
#define MEM_LIBC_MALLOC                 1
#define MEMP_MEM_MALLOC                 1
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (96 * 1024)

// ===== CORE =====
#define MEMP_NUM_PBUF                   32
#define MEMP_NUM_TCP_SEG                64
#define MEMP_NUM_TCP_PCB                8
#define MEMP_NUM_SYS_TIMEOUT            (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 1)
#define PBUF_POOL_SIZE                  32

// ===== REDE =====
#define LWIP_ARP                        1
#define LWIP_ETHERNET                   1
#define LWIP_ICMP                       1
#define LWIP_RAW                        1
#define LWIP_IPV4                       1
#define LWIP_TCP                        1
#define LWIP_UDP                        1
#define LWIP_DNS                        1
#define LWIP_DHCP                       1

#define TCP_MSS                         1460
#define TCP_WND                         (8 * TCP_MSS)
#define TCP_SND_BUF                     (8 * TCP_MSS)
#define TCP_SND_QUEUELEN                ((4 * TCP_SND_BUF) / TCP_MSS)

#define LWIP_TCP_KEEPALIVE              1
#define LWIP_NETIF_STATUS_CALLBACK      1
#define LWIP_NETIF_LINK_CALLBACK        1
#define LWIP_NETIF_HOSTNAME             1

// ===== MQTT =====
#define LWIP_MQTT                       1
#define MQTT_REQ_MAX_IN_FLIGHT          5
#define MQTT_OUTPUT_RINGBUF_SIZE        2048

// ===== ALTCP / TLS =====
#define LWIP_HAVE_MBEDTLS               1
#define LWIP_ALTCP                      1
#define LWIP_ALTCP_TLS                  1
#define LWIP_ALTCP_TLS_MBEDTLS          1
#define ALTCP_TLS_MBEDTLS_MEM_SIZE      (48 * 1024)
#define LWIP_ALTCP_TLS_MBEDTLS_HEAP_SIZE (32 * 1024)   // espaço dedicado TLS

#define MBEDTLS_SSL_MAX_CONTENT_LEN      4096
#define MBEDTLS_MPI_MAX_SIZE             1024

#define ALTCP_MBEDTLS_AUTHMODE MBEDTLS_SSL_VERIFY_REQUIRED

#define MBEDTLS_ENTROPY_HARDWARE_ALT
#define MBEDTLS_NO_PLATFORM_ENTROPY

