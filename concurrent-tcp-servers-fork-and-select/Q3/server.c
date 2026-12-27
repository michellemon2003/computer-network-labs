
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

#define PORT 8083
#define BUFLEN 1024
#define N_CLIENT 3

int main(void)
{
    int server_sock;
    int comm_sock[N_CLIENT];
    int opt = 1;
    int active = N_CLIENT;
    struct sockaddr_in addr;
    fd_set readfds;
    char buf[BUFLEN];

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(server_sock, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&addr,
             sizeof(addr)) < 0) {
        perror("bind");
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, N_CLIENT) < 0) {
        perror("listen");
        close(server_sock);
        return 1;
    }

    /* Accept three clients */
    for (int i = 0; i < N_CLIENT; i++) {
        comm_sock[i] = accept(server_sock, NULL, NULL);

        if (comm_sock[i] < 0) {
            perror("accept");
            return 1;
        }

        printf("Client #%d connected.\n", i + 1);
    }

    /* Monitor all connected clients */
    while (active > 0) {
        FD_ZERO(&readfds);
        int maxfd = -1;

        for (int i = 0; i < N_CLIENT; i++) {
            if (comm_sock[i] >= 0) {
                FD_SET(comm_sock[i], &readfds);

                if (comm_sock[i] > maxfd)
                    maxfd = comm_sock[i];
            }
        }

        printf("Waiting at select...\n");
        fflush(stdout);

        int ret = select(maxfd + 1, &readfds,
                         NULL, NULL, NULL);

        if (ret < 0) {
            perror("select");
            break;
        }

        printf("select returned: %d\n", ret);

        for (int i = 0; i < N_CLIENT; i++) {
            if (comm_sock[i] >= 0 &&
                FD_ISSET(comm_sock[i], &readfds)) {

                memset(buf, 0, sizeof(buf));

                int n = recv(comm_sock[i], buf,
                             sizeof(buf) - 1, 0);

                if (n <= 0) {
                    close(comm_sock[i]);
                    comm_sock[i] = -1;
                    active--;
                    continue;
                }

                buf[n] = '\0';

                printf("MSG from Client %d: %s",
                       i + 1, buf);

                if (buf[n - 1] != '\n')
                    printf("\n");
            }
        }
    }

    for (int i = 0; i < N_CLIENT; i++) {
        if (comm_sock[i] >= 0)
            close(comm_sock[i]);
    }

    close(server_sock);
    return 0;
}
