#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_EVENTS 10
#define PORT 8080

int main() {
    int listen_sock, conn_sock, epollfd, nfds, n;
    struct sockaddr_in addr;
    struct epoll_event ev, events[MAX_EVENTS];

    // 1. Create listening socket
    listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr));
    listen(listen_sock, 5);

    // 2. Create epoll instance
    epollfd = epoll_create1(0); 
    
    // 3. Add listening socket to epoll to watch for new connections (EPOLLIN)
    ev.events = EPOLLIN;
    ev.data.fd = listen_sock;
    epoll_ctl(epollfd, EPOLL_CTL_ADD, listen_sock, &ev);

    printf("Server listening on port %d...\n", PORT);

    while (1) {
        // 4. Wait for events (blocks until something happens)
        nfds = epoll_wait(epollfd, events, MAX_EVENTS, -1);

        for (n = 0; n < nfds; ++n) {
            if (events[n].data.fd == listen_sock) {
                // Handle new connection
                conn_sock = accept(listen_sock, NULL, NULL);
                ev.events = EPOLLIN; // Level-triggered by default
                ev.data.fd = conn_sock;
                epoll_ctl(epollfd, EPOLL_CTL_ADD, conn_sock, &ev);
                printf("New client connected: fd %d\n", conn_sock);
            } else {
                // Handle data from an existing client
                char buf[256];
                int res = read(events[n].data.fd, buf, sizeof(buf));
                if (res <= 0) {
                    // Close connection if client disconnected
                    epoll_ctl(epollfd, EPOLL_CTL_DEL, events[n].data.fd, NULL);
                    close(events[n].data.fd);
                } else {
                    // Echo data back to client
                    write(events[n].data.fd, buf, res);
                }
            }
        }
    }
    return 0;
}