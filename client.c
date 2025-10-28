#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void usage(void){
    printf("Commands:\n");
    printf("  REGISTER <user> <pass>\n");
    printf("  LOGIN <user> <pass>\n");
    printf("  CREATE_ELECTION <name>\n");
    printf("  LIST_ELECTIONS\n");
    printf("  VOTE <election_id> <candidate>\n");
    printf("  TALLY <election_id>\n");
    printf("  LOGOUT\n");
    printf("  QUIT\n");
}

int main(int argc, char **argv){
    (void)argc; (void)argv;
    if (net_init()!=0){ fprintf(stderr, "WSA init failed\n"); return 1; }
    int s = tcp_connect("127.0.0.1", SDG16_DEFAULT_PORT);
    if (s < 0){ fprintf(stderr, "connect failed\n"); return 1; }
    char line[1024];
    if (recv_line(s, line, sizeof(line))>0) printf("%s\n", line);
    usage();
    while (1){
        printf("> "); fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        if (strlen(line)==0) continue;
        if (line[strlen(line)-1] != '\n') strcat(line, "\n");
        send_str(s, line);
        // Read at least one response line, but some commands (LIST/TALLY) stream multiple lines
        if (recv_line(s, line, sizeof(line))<=0) break;
        printf("%s\n", line);
        if (strncmp(line, "OK ", 3)==0){
            // If response indicates a count, read that many lines
            if (strncmp(line+3, "welcome", 7)!=0){
                int count = 0;
                if (sscanf(line+3, "%d", &count)==1 && count>0){
                    for (int i=0;i<count;i++){ if (recv_line(s, line, sizeof(line))<=0) break; printf("%s\n", line); }
                }
            }
        }
        if (strncmp(line, "OK bye", 6)==0) break;
    }
    closesocket(s);
    net_cleanup();
    return 0;
}
