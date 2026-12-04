
#include "session.h"
#include <assert.h>
#include <stdio.h>

static void test_session_init(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    assert(manager.session_count == 0);
    assert(manager.next_session_id == 1);

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        assert(!manager.sessions[i].active);
    }

    printf("test_session_init passed\n");
}

static void test_session_create(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    uint64_t id1 = session_create(&manager, 4);
    uint64_t id2 = session_create(&manager, 5);

    assert(id1 == 1);
    assert(id2 == 2);
    assert(id1 != id2);
    assert(manager.session_count == 2);

    printf("test_session_create passed\n");
}

static void test_session_find(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    uint64_t id = session_create(&manager, 4);

    Session *session = session_find(&manager, id);

    assert(session != NULL);
    assert(session->session_id == id);
    assert(session->connfd == 4);
    assert(session->active);

    assert(session_find(&manager, 0) == NULL);
    assert(session_find(&manager, 999) == NULL);

    printf("test_session_find passed\n");
}

static void test_session_destroy(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    uint64_t id = session_create(&manager, 4);

    assert(session_destroy(&manager, id));
    assert(manager.session_count == 0);
    assert(session_find(&manager, id) == NULL);

    assert(!session_destroy(&manager, id));

    printf("test_session_destroy passed\n");
}

static void test_session_reuse(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    uint64_t old_id = session_create(&manager, 4);

    assert(session_destroy(&manager, old_id));

    uint64_t new_id = session_create(&manager, 4);

    assert(new_id != 0);
    assert(new_id != old_id);
    assert(manager.session_count == 1);

    assert(session_find(&manager, old_id) == NULL);
    assert(session_find(&manager, new_id) != NULL);

    printf("test_session_reuse passed\n");
}

static void test_invalid_sessions(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    assert(session_create(NULL, 4) == 0);
    assert(session_create(&manager, -1) == 0);

    assert(session_create(&manager, 4) != 0);

    // Reject duplicate socket descriptors.
    assert(session_create(&manager, 4) == 0);

    assert(manager.session_count == 1);

    printf("test_invalid_sessions passed\n");
}

static void test_session_capacity(void)
{
    SessionManager manager;
    session_manager_init(&manager);

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        assert(session_create(&manager, i + 4) != 0);
    }

    assert(manager.session_count == MAX_SESSIONS);

    // Reject connections when the manager is full.
    assert(session_create(&manager, MAX_SESSIONS + 4) == 0);

    printf("test_session_capacity passed\n");
}

int main(void)
{
    test_session_init();
    test_session_create();
    test_session_find();
    test_session_destroy();
    test_session_reuse();
    test_invalid_sessions();
    test_session_capacity();

    printf("All session tests passed!\n");

    return 0;
}
