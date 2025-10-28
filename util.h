#ifndef SDG16_UTIL_H
#define SDG16_UTIL_H

#ifdef _WIN32
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <sys/types.h>
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <unistd.h>
#  define SOCKET int
#  define INVALID_SOCKET (-1)
#  define closesocket close
#endif

#include <stddef.h>
#include <stdint.h>

int net_init(void);
void net_cleanup(void);

int tcp_listen(uint16_t port);
int tcp_connect(const char *host, uint16_t port);
int recv_line(SOCKET s, char *buf, size_t cap);
int send_str(SOCKET s, const char *sbuf);
int sendf(SOCKET s, const char *fmt, ...);

void trim(char *s);
void lower_str(char *s);

uint64_t fnv1a64(const void *data, size_t len);
void hash_password(const char *username, const char *password, char out[25]); // 24 hex + NUL
void gen_token(char out[33]); // 32 hex + NUL

int ensure_dir(const char *path);

#endif // SDG16_UTIL_H
