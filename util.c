#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <time.h>
#ifdef _WIN32
#pragma comment(lib, "Ws2_32.lib")
#endif

int net_init(void){
#ifdef _WIN32
    WSADATA wsa; return WSAStartup(MAKEWORD(2,2), &wsa);
#else
    return 0;
#endif
}
void net_cleanup(void){
#ifdef _WIN32
    WSACleanup();
#endif
}

int tcp_listen(uint16_t port){
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return -1;
    int yes=1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
    struct sockaddr_in addr; memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET; addr.sin_addr.s_addr = htonl(INADDR_ANY); addr.sin_port = htons(port);
    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) != 0){ closesocket(s); return -1; }
    if (listen(s, 16) != 0){ closesocket(s); return -1; }
    return (int)s;
}

int tcp_connect(const char *host, uint16_t port){
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return -1;
    struct sockaddr_in addr; memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET; addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1){ closesocket(s); return -1; }
    if (connect(s, (struct sockaddr*)&addr, sizeof(addr)) != 0){ closesocket(s); return -1; }
    return (int)s;
}

int recv_line(SOCKET s, char *buf, size_t cap){
    size_t n=0; char c;
    while (n+1 < cap){
        int r = recv(s, &c, 1, 0);
        if (r <= 0) return -1;
        if (c=='\n') break;
        buf[n++] = c;
    }
    buf[n] = '\0';
    return (int)n;
}

int send_str(SOCKET s, const char *sbuf){
    size_t n = strlen(sbuf);
    return (int)send(s, sbuf, (int)n, 0);
}

int sendf(SOCKET s, const char *fmt, ...){
    char tmp[1024];
    va_list ap; va_start(ap, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    return send_str(s, tmp);
}

void trim(char *s){
    size_t len = strlen(s);
    size_t i=0; while(i<len && isspace((unsigned char)s[i])) i++;
    size_t j=len; while(j>i && isspace((unsigned char)s[j-1])) j--;
    if (i>0) memmove(s, s+i, j-i);
    s[j-i] = '\0';
}

void lower_str(char *s){ for (; *s; ++s) *s = (char)tolower((unsigned char)*s); }

uint64_t fnv1a64(const void *data, size_t len){
    const unsigned char *p = (const unsigned char*)data;
    uint64_t h = 0xcbf29ce484222325ULL;
    while (len--) { h ^= *p++; h *= 0x100000001b3ULL; }
    return h;
}

static void hex32(uint32_t v, char out[9]){ static const char *d="0123456789abcdef"; for(int i=0;i<8;i++){ out[7-i]=d[v & 0xF]; v >>= 4; } out[8]='\0'; }

void hash_password(const char *username, const char *password, char out[25]){
    // Not cryptographically strong. For a miniproject only.
    uint64_t h1 = fnv1a64(username, strlen(username));
    uint64_t h2 = fnv1a64(password, strlen(password));
    uint32_t a = (uint32_t)(h1 ^ (h2>>32));
    uint32_t b = (uint32_t)(h2 ^ (h1>>32));
    char A[9], B[9]; hex32(a, A); hex32(b, B);
    snprintf(out, 25, "%s%s", A, B);
}

void gen_token(char out[33]){
    static const char *d = "0123456789abcdef";
    srand((unsigned)time(NULL) ^ (unsigned)(uintptr_t)&d);
    for (int i=0;i<32;i++) out[i] = d[rand() & 0xF];
    out[32] = '\0';
}

#ifdef _WIN32
#include <direct.h>
#define mkdir _mkdir
#endif

int ensure_dir(const char *path){
#ifdef _WIN32
    // naive: attempt to create; if exists, ignore
    if (mkdir(path) == 0) return 0;
    return 0; // ignore errors for simplicity
#else
    (void)path; return 0;
#endif
}
