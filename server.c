#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define MAX_CLIENTS 16

typedef struct { SOCKET s; char user[64]; char token[33]; bool authed; } client_t;

typedef struct { char name[64]; int id; } election_t;

typedef struct { char username[64]; char passhash[25]; } user_t;

#define MAX_ELEC 64
#define MAX_USERS 128

election_t elections[MAX_ELEC]; int nelec = 0;
user_t users[MAX_USERS]; int nusers = 0;

static int load_users(void){
    FILE *f = fopen("data/users.csv", "r"); if (!f) return 0;
    char line[256]; nusers=0;
    while (fgets(line, sizeof(line), f) && nusers<MAX_USERS){
        trim(line); if (!*line) continue; char *c = strchr(line, ','); if(!c) continue; *c='\0';
        strncpy(users[nusers].username, line, sizeof(users[nusers].username)-1);
        strncpy(users[nusers].passhash, c+1, sizeof(users[nusers].passhash)-1);
        nusers++;
    }
    fclose(f); return 0;
}

static int save_users(void){
    ensure_dir("data");
    FILE *f = fopen("data/users.csv", "w"); if (!f) return -1;
    for (int i=0;i<nusers;i++) fprintf(f, "%s,%s\n", users[i].username, users[i].passhash);
    fclose(f); return 0;
}

static int load_elections(void){
    FILE *f = fopen("data/elections.csv", "r"); if (!f) return 0;
    char line[256]; nelec=0;
    while (fgets(line, sizeof(line), f) && nelec<MAX_ELEC){
        trim(line); if (!*line) continue; char *c = strchr(line, ','); if(!c) continue; *c='\0';
        elections[nelec].id = atoi(line);
        strncpy(elections[nelec].name, c+1, sizeof(elections[nelec].name)-1);
        nelec++;
    }
    fclose(f); return 0;
}

static int save_elections(void){
    ensure_dir("data");
    FILE *f = fopen("data/elections.csv", "w"); if (!f) return -1;
    for (int i=0;i<nelec;i++) fprintf(f, "%d,%s\n", elections[i].id, elections[i].name);
    fclose(f); return 0;
}

static int next_election_id(void){ int max=0; for(int i=0;i<nelec;i++) if(elections[i].id>max) max=elections[i].id; return max+1; }

static bool user_exists(const char *u){ for(int i=0;i<nusers;i++) if(strcmp(users[i].username,u)==0) return true; return false; }
static bool add_user(const char *u, const char *p){ if (nusers>=MAX_USERS) return false; strncpy(users[nusers].username,u,63); strncpy(users[nusers].passhash,p,24); nusers++; save_users(); return true; }
static user_t* find_user(const char *u){ for(int i=0;i<nusers;i++) if(strcmp(users[i].username,u)==0) return &users[i]; return NULL; }

static int handle_command(client_t *c, char *line){
    char cmd[32];
    char arg1[128]={0}, arg2[128]={0};
    trim(line);
    if (sscanf(line, "%31s %127s %127[^\n]", cmd, arg1, arg2) < 1) return sendf(c->s, "ERR bad command\n");
    lower_str(cmd);

    if (strcmp(cmd, "register")==0){
        if (!*arg1 || !*arg2) return sendf(c->s, "ERR usage: REGISTER <user> <pass>\n");
        if (user_exists(arg1)) return sendf(c->s, "ERR user exists\n");
        char h[25]; hash_password(arg1, arg2, h);
        if (!add_user(arg1, h)) return sendf(c->s, "ERR cannot add user\n");
        return sendf(c->s, "OK registered\n");
    }
    if (strcmp(cmd, "login")==0){
        if (!*arg1 || !*arg2) return sendf(c->s, "ERR usage: LOGIN <user> <pass>\n");
        user_t *u = find_user(arg1); if (!u) return sendf(c->s, "ERR no such user\n");
        char h[25]; hash_password(arg1, arg2, h);
        if (strcmp(u->passhash, h)!=0) return sendf(c->s, "ERR invalid credentials\n");
        gen_token(c->token); strncpy(c->user, arg1, sizeof(c->user)-1); c->authed=true;
        return sendf(c->s, "OK %s\n", c->token);
    }
    if (strcmp(cmd, "logout")==0){ c->authed=false; c->user[0]='\0'; c->token[0]='\0'; return sendf(c->s, "OK bye\n"); }

    if (strcmp(cmd, "create_election")==0){
        if (!c->authed) return sendf(c->s, "ERR auth required\n");
        if (!*arg1) return sendf(c->s, "ERR usage: CREATE_ELECTION <name>\n");
        if (nelec>=MAX_ELEC) return sendf(c->s, "ERR capacity\n");
        int id = next_election_id();
        elections[nelec].id = id; strncpy(elections[nelec].name, arg1, sizeof(elections[nelec].name)-1); nelec++;
        save_elections();
        return sendf(c->s, "OK %d\n", id);
    }
    if (strcmp(cmd, "list_elections")==0){
        sendf(c->s, "OK %d\n", nelec);
        for (int i=0;i<nelec;i++) sendf(c->s, "%d %s\n", elections[i].id, elections[i].name);
        return 0;
    }
    if (strcmp(cmd, "vote")==0){
        if (!c->authed) return sendf(c->s, "ERR auth required\n");
        int id = atoi(arg1); if (id<=0 || !*arg2) return sendf(c->s, "ERR usage: VOTE <election_id> <candidate>\n");
        // Check one-vote-per-user per election
        ensure_dir("data");
        char path[128]; snprintf(path, sizeof(path), "data/votes_%d.csv", id);
        FILE *f = fopen(path, "a+"), *r = NULL;
        if (!f) return sendf(c->s, "ERR cannot open votes\n");
        r = fopen(path, "r");
        if (r){
            char line2[256];
            while (fgets(line2, sizeof(line2), r)){
                trim(line2); if (!*line2) continue; char *cma = strchr(line2, ','); if(!cma) continue; *cma='\0';
                if (strcmp(line2, c->user)==0){ fclose(r); fclose(f); return sendf(c->s, "ERR already voted\n"); }
            }
            fclose(r);
        }
        fprintf(f, "%s,%s\n", c->user, arg2);
        fclose(f);
        return sendf(c->s, "OK voted\n");
    }
    if (strcmp(cmd, "tally")==0){
        int id = atoi(arg1); if (id<=0) return sendf(c->s, "ERR usage: TALLY <election_id>\n");
        char path[128]; snprintf(path, sizeof(path), "data/votes_%d.csv", id);
        FILE *r = fopen(path, "r"); if (!r) return sendf(c->s, "ERR no votes\n");
        // naive tally: count up to 64 distinct candidates
        struct { char name[64]; int cnt; } mt[64]; int m=0;
        char line2[256];
        while (fgets(line2, sizeof(line2), r)){
            trim(line2); if (!*line2) continue; char *cma = strchr(line2, ','); if(!cma) continue; char *cand = cma+1; trim(cand);
            int k=-1; for (int i=0;i<m;i++) if(strcmp(mt[i].name,cand)==0){ k=i; break; }
            if (k<0 && m<64){ k=m++; strncpy(mt[k].name, cand, 63); mt[k].cnt=0; }
            if (k>=0) mt[k].cnt++;
        }
        fclose(r);
        sendf(c->s, "OK %d\n", m);
        for (int i=0;i<m;i++) sendf(c->s, "%s %d\n", mt[i].name, mt[i].cnt);
        return 0;
    }
    if (strcmp(cmd, "quit")==0){ return 1; }

    return sendf(c->s, "ERR unknown\n");
}

int main(void){
    if (net_init()!=0){ fprintf(stderr, "WSA init failed\n"); return 1; }
    ensure_dir("data");
    load_users(); load_elections();

    int ls = tcp_listen(SDG16_DEFAULT_PORT);
    if (ls < 0){ fprintf(stderr, "listen failed\n"); return 1; }
    printf("SDG16 server listening on 127.0.0.1:%d\n", SDG16_DEFAULT_PORT);

    client_t clients[MAX_CLIENTS];
    for (int i=0;i<MAX_CLIENTS;i++){ clients[i].s = INVALID_SOCKET; clients[i].authed=false; clients[i].user[0]=0; clients[i].token[0]=0; }

    while (1){
        fd_set rfds; FD_ZERO(&rfds); FD_SET(ls, &rfds); SOCKET maxfd = ls;
        for (int i=0;i<MAX_CLIENTS;i++){ if (clients[i].s != INVALID_SOCKET){ FD_SET(clients[i].s, &rfds); if (clients[i].s > maxfd) maxfd = clients[i].s; } }
        struct timeval tv; tv.tv_sec=1; tv.tv_usec=0;
        int r = select((int)(maxfd+1), &rfds, NULL, NULL, &tv);
        if (r < 0) break;
        if (FD_ISSET(ls, &rfds)){
            struct sockaddr_in ca; socklen_t sl = sizeof(ca); SOCKET cs = accept(ls, (struct sockaddr*)&ca, &sl);
            if (cs != INVALID_SOCKET){
                int placed = 0; for (int i=0;i<MAX_CLIENTS;i++){ if (clients[i].s==INVALID_SOCKET){ clients[i].s=cs; placed=1; sendf(cs, "OK welcome\n"); break; }}
                if (!placed){ sendf(cs, "ERR full\n"); closesocket(cs); }
            }
        }
        for (int i=0;i<MAX_CLIENTS;i++){
            if (clients[i].s != INVALID_SOCKET && FD_ISSET(clients[i].s, &rfds)){
                char line[512]; int n = recv_line(clients[i].s, line, sizeof(line));
                if (n <= 0){ closesocket(clients[i].s); clients[i].s = INVALID_SOCKET; continue; }
                int code = handle_command(&clients[i], line);
                if (code == 1){ sendf(clients[i].s, "OK bye\n"); closesocket(clients[i].s); clients[i].s = INVALID_SOCKET; }
            }
        }
    }

    net_cleanup();
    return 0;
}
