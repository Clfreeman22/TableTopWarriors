
#include "csapp.h"
#include "session.h"
#include "protocol.h"
#include "room.h"
#include "command_handler.h"

#include <sys/time.h>
#include <time.h>
#include <inttypes.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>

#define SERVER_PORT "5000"
#define RECEIVE_TIMEOUT_SECONDS 120
#define SEND_TIMEOUT_SECONDS 10
#define MAX_CONNECTIONS MAX_SESSIONS
#define MAX_COMMANDS_PER_SECOND 20

static SessionManager session_manager;
static pthread_mutex_t session_mutex = PTHREAD_MUTEX_INITIALIZER;

static RoomManager room_manager;
static pthread_mutex_t room_mutex = PTHREAD_MUTEX_INITIALIZER;

static int active_connections = 0;
static pthread_mutex_t connection_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct
{
    struct timespec window_start;
    unsigned int command_count;
} RateLimiter;

static bool configure_client_socket(int connfd)
{
    struct timeval receive_timeout = {
        .tv_sec = RECEIVE_TIMEOUT_SECONDS,
        .tv_usec = 0
    };

    struct timeval send_timeout = {
        .tv_sec = SEND_TIMEOUT_SECONDS,
        .tv_usec = 0
    };

    if (setsockopt(connfd, SOL_SOCKET, SO_RCVTIMEO,
                   &receive_timeout,
                   sizeof(receive_timeout)) < 0)
    {
        perror("setsockopt SO_RCVTIMEO");
        return false;
    }

    if (setsockopt(connfd, SOL_SOCKET, SO_SNDTIMEO,
                   &send_timeout,
                   sizeof(send_timeout)) < 0)
    {
        perror("setsockopt SO_SNDTIMEO");
        return false;
    }

    return true;
}

static bool reserve_connection(void)
{
    pthread_mutex_lock(&connection_mutex);

    if (active_connections >= MAX_CONNECTIONS)
    {
        pthread_mutex_unlock(&connection_mutex);
        return false;
    }

    active_connections++;

    pthread_mutex_unlock(&connection_mutex);

    return true;
}

static void release_connection(void)
{
    pthread_mutex_lock(&connection_mutex);

    active_connections--;

    pthread_mutex_unlock(&connection_mutex);
}

static bool check_rate_limit(RateLimiter *limiter)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        return false;

    double elapsed =
        (double)(now.tv_sec - limiter->window_start.tv_sec) +
        (double)(now.tv_nsec - limiter->window_start.tv_nsec)
        / 1000000000.0;

    if (elapsed >= 1.0)
    {
        limiter->window_start = now;
        limiter->command_count = 0;
    }

    if (limiter->command_count >= MAX_COMMANDS_PER_SECOND)
        return false;

    limiter->command_count++;

    return true;
}

static void *handle_client(void *arg)
{
    int connfd = *(int *)arg;
    free(arg);

    Pthread_detach(pthread_self());

    rio_t rio;
    char buffer[MAXLINE];
    ssize_t n;
    uint64_t session_id;
    RateLimiter limiter = {0};

    // Create a new player session.
    pthread_mutex_lock(&session_mutex);

    session_id = session_create(&session_manager, connfd);

    pthread_mutex_unlock(&session_mutex);

    // Reject the connection if session creation failed.
    if (session_id == 0)
    {
        char response[] = "ERROR SERVER_FULL\n";

        rio_writen(connfd, response, strlen(response));

        close(connfd);
        release_connection();
        return NULL;
    }

    Rio_readinitb(&rio, connfd);

    printf("Client connected (fd=%d, session=%" PRIu64 ")\n", connfd, session_id);

    // Send the assigned session ID to the client.
    char welcome[MAXLINE];

    snprintf(welcome, sizeof(welcome), "SESSION %" PRIu64 "\n", session_id);

    if (rio_writen(connfd, welcome, strlen(welcome)) >= 0)
    {
        
        while ((n = rio_readlineb(&rio, buffer, MAXLINE)) > 0)
        {
            if (!check_rate_limit(&limiter))
                {
                    fprintf(stderr,
                            "Rate limit exceeded (session=%" PRIu64 ")\n",
                            session_id);

                    char response[] = "ERROR RATE_LIMIT_EXCEEDED\n";

                    rio_writen(connfd, response, strlen(response));

                    break;
                }
            

            Command command;

            // Reject incomplete or oversized messages.
            if (buffer[n - 1] != '\n')
            {
                char response[] = "ERROR INVALID_MESSAGE\n";

                rio_writen(connfd, response, strlen(response));
                break;
            }

            // Reject embedded null characters.
            if (memchr(buffer, '\0', (size_t)n) != NULL)
            {
                char response[] = "ERROR INVALID_MESSAGE\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)
                    break;

                continue;
            }

            // Parse the incoming command.
            if (!protocol_parse(buffer, &command))
            {
                char response[] = "ERROR INVALID_COMMAND\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)
                    break;

                continue;
            }

            // Validate the number of arguments.
            if (!protocol_validate(&command))
            {
                char response[] = "ERROR INVALID_ARGUMENTS\n";

                if (rio_writen(connfd, response, strlen(response)) < 0)           
                    break;

                continue;
            }

            // Execute the command.
            if (!handle_command(connfd, session_id, &command, &room_manager, &room_mutex))
            {
                break;
            }
        }

    }

    // Remove the session when the client disconnects.
    pthread_mutex_lock(&room_mutex);

    Room *room = room_find_by_player(&room_manager, session_id);

    if (room != NULL)
    {
        room_leave(&room_manager, room, session_id);
    }

    pthread_mutex_unlock(&room_mutex);

    pthread_mutex_lock(&session_mutex);

    session_destroy(&session_manager, session_id);

    pthread_mutex_unlock(&session_mutex);

    printf("Client disconnected (session=%" PRIu64 ")\n", session_id);

    close(connfd);

    release_connection();

    return NULL;
}

static bool handle_accept_error(int error)
{
    switch (error)
    {
        case EINTR:
        case ECONNABORTED:
        case EPROTO:
        case ENETDOWN:
        case ENETUNREACH:
        case EHOSTUNREACH:
        case ENOPROTOOPT:
        case EHOSTDOWN:
        case ENONET:
        case EOPNOTSUPP:
            return true;

        case EMFILE:
        case ENFILE:
        case ENOBUFS:
        case ENOMEM:
            fprintf(stderr, "Temporary resource shortage: %s\n",
                    strerror(error));

            sleep(1);
            return true;

        default:
            fprintf(stderr, "Fatal accept error: %s\n",
                    strerror(error));

            return false;
    }
}

int main(void)
{
    int listenfd;
    int *connfd;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    pthread_t tid;

    setvbuf(stdout, NULL, _IOLBF, 0);

    // Prevent a disconnected client from terminating the server.
    Signal(SIGPIPE, SIG_IGN);

    session_manager_init(&session_manager);
    room_manager_init(&room_manager);

    listenfd = Open_listenfd(SERVER_PORT);

    printf("TableTopWarriors server listening on port %s\n",
           SERVER_PORT);

    while (1)
    {
        clientlen = sizeof(clientaddr);

        connfd = malloc(sizeof(int));

        if (connfd == NULL)
        {
            perror("malloc");
            break;
        }

        *connfd = accept(listenfd, (struct sockaddr *)&clientaddr, &clientlen);

        if (*connfd < 0)
            {
                int error = errno;

                free(connfd);

                if (handle_accept_error(error))
                    continue;

                break;
            }

        if (!configure_client_socket(*connfd))
        {
            close(*connfd);
            free(connfd);
            continue;
        }

        if (!reserve_connection())
        {
            char response[] = "ERROR SERVER_FULL\n";

            send(*connfd, response, strlen(response), MSG_DONTWAIT);

            close(*connfd);
            free(connfd);
            continue;
        }

        int rc = pthread_create(&tid, NULL, handle_client, connfd);

        if (rc != 0)
        {
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));

            close(*connfd);
            free(connfd);

            release_connection();
        }
    }

    close(listenfd);

    return EXIT_FAILURE;
}
