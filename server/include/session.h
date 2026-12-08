#ifndef SESSION_H
#define SESSION_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_SESSIONS 64

typedef struct
{
    uint64_t session_id;
    int connfd;
    bool active;
} Session;

typedef struct
{
    Session sessions[MAX_SESSIONS];
    uint64_t next_session_id;
    int session_count;
} SessionManager;

void session_manager_init(SessionManager *manager);

uint64_t session_create(SessionManager *manager, int connfd);

Session *session_find(SessionManager *manager,
                      uint64_t session_id);

bool session_destroy(SessionManager *manager,
                     uint64_t session_id);

#endif