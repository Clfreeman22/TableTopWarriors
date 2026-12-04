
#include "csapp.h"
#include "session.h"
#include <inttypes.h>

#define SERVER_PORT "5000"

static SessionManager session_manager;

static pthread_mutex_t session_mutex = PTHREAD_MUTEX_INITIALIZER;

static void *handle_client(void *arg)
{
    int connfd = *(int *)arg;
    free(arg);

    Pthread_detach(pthread_self());

    rio_t rio;
    char buffer[MAXLINE];
    ssize_t n;

    Rio_readinitb(&rio, connfd);

    printf("Client connected (fd=%d)\n", connfd);

    while ((n = rio_readlineb(&rio, buffer, MAXLINE)) > 0)
    {
        printf("Client %d: %s", connfd, buffer);

        const char *response = "Message received\n";

        if (rio_writen(connfd, (void *)response,
                       strlen(response)) < 0)
        {
            break;
        }
    }

    printf("Client disconnected (fd=%d)\n", connfd);

    close(connfd);

    return NULL;
}

int main(void)
{
    int listenfd;
    int *connfd;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    pthread_t tid;

    // Prevent a disconnected client from terminating the server.
    Signal(SIGPIPE, SIG_IGN);

    session_manager_init(&session_manager);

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

        *connfd = accept(listenfd,
                         (struct sockaddr *)&clientaddr,
                         &clientlen);

        if (*connfd < 0)
        {
            free(connfd);

            if (errno == EINTR)
                continue;

            perror("accept");
            break;
        }

        int rc = pthread_create(&tid, NULL,
                                handle_client, connfd);

        if (rc != 0)
        {
            fprintf(stderr, "pthread_create: %s\n",
                    strerror(rc));

            close(*connfd);
            free(connfd);
        }
    }

    close(listenfd);

    return EXIT_FAILURE;
}
