#include "session.h"
#include <stddef.h>
#include <string.h>

void session_manager_init(SessionManager *manager)
{
    if (manager == NULL)
        return;

    memset(manager, 0, sizeof(SessionManager));

    manager->next_session_id = 1;

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        manager->sessions[i].connfd = -1;
    }
}

uint64_t session_create(SessionManager *manager, int connfd)
{
    if (manager == NULL || connfd < 0)
        return 0;

    if (manager->session_count >= MAX_SESSIONS)
        return 0;

    if (manager->next_session_id == 0)
        return 0;

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (manager->sessions[i].active &&
            manager->sessions[i].connfd == connfd)
        {
            return 0;
        }
    }

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (!manager->sessions[i].active)
        {
            Session *session = &manager->sessions[i];

            session->session_id = manager->next_session_id++;
            session->connfd = connfd;
            session->active = true;

            manager->session_count++;

            return session->session_id;
        }
    }

    return 0;
}

Session *session_find(SessionManager *manager,
                      uint64_t session_id)
{
    if (manager == NULL || session_id == 0)
        return NULL;

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (manager->sessions[i].active &&
            manager->sessions[i].session_id == session_id)
        {
            return &manager->sessions[i];
        }
    }

    return NULL;
}

bool session_destroy(SessionManager *manager,
                     uint64_t session_id)
{
    Session *session = session_find(manager, session_id);

    if (session == NULL)
        return false;

    session->active = false;
    session->session_id = 0;
    session->connfd = -1;

    manager->session_count--;

    return true;
}