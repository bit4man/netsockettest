
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>
#include <pthread.h>
#include <fcntl.h>


#define DEFAULT_PORT 8888
#define BUFFER_SIZE 1024

volatile int should_exit = 0;
int server_fd = -1; // Make server_fd global for access in stdin_listener

void *stdin_listener(void *arg) {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
    char input[64];
    while (fgets(input, sizeof(input), stdin)) {
        // Remove newline
        input[strcspn(input, "\r\n")] = 0;
        if (strcasecmp(input, "EXIT") == 0) {
            printf("Termination command received from stdin. Exiting.\n");
            __sync_synchronize(); // memory barrier
            should_exit = 1;
            if (server_fd != -1) {
                close(server_fd); // This will unblock accept()
                server_fd = -1;
            }
            break;
        }
    }
    return NULL;
#pragma GCC diagnostic pop
}

void print_timestamp() {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    printf("[%s] ", buf);
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port number.\n");
            return 1;
        }
    }

    int client_fd;
    pthread_t stdin_thread;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }


    // Start stdin listener thread
    if (pthread_create(&stdin_thread, NULL, stdin_listener, NULL) != 0) {
        perror("pthread_create");
        close(server_fd);
        return 1;
    }

    printf("Listening on port %d...\n", port);

    while (!should_exit) {
        // Set cancelability so accept() can be interrupted
        pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
        pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);
        if (client_fd < 0) {
            if (should_exit) break;
            perror("accept");
            continue;
        }
        // Set client_fd to non-blocking
        int flags = fcntl(client_fd, F_GETFL, 0);
        fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);
        int n = 0;
        fd_set readfds;
        struct timeval tv;
        while (!should_exit) {
            FD_ZERO(&readfds);
            FD_SET(client_fd, &readfds);
            tv.tv_sec = 1;
            tv.tv_usec = 0;
            int rv = select(client_fd + 1, &readfds, NULL, NULL, &tv);
            if (rv > 0 && FD_ISSET(client_fd, &readfds)) {
                n = read(client_fd, buffer, BUFFER_SIZE - 1);
                if (n > 0) {
                    buffer[n] = '\0';
                    print_timestamp();
                    printf("Received from %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);
                    // Check for EXIT (case-insensitive)
                    if (strcasecmp(buffer, "EXIT") == 0) {
                        printf("Termination command received from socket. Exiting.\n");
                        should_exit = 1;
                        break;
                    }
                    break; // Only print first message per connection
                }
            } else if (rv < 0) {
                perror("select");
                break;
            }
            // else: timeout, check should_exit again
        }
        close(client_fd);
    }

    // Clean up
    // Only close if not already closed by stdin_listener
    if (server_fd != -1) close(server_fd);
    pthread_cancel(stdin_thread); // In case still running
    pthread_join(stdin_thread, NULL);
    return 0;
}
