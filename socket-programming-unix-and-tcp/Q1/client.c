
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "./sock_addr"
#define BUF_SIZE 1024

int main(void)
{
    int sock;
    struct sockaddr_un addr;
    char buffer[BUF_SIZE];
    FILE *server;

    sock = socket(AF_UNIX, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    if (connect(sock, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    server = fdopen(sock, "w");

    if (server == NULL) {
        perror("fdopen");
        close(sock);
        return 1;
    }

    printf("Connected to server.\n");

    while (1) {
        printf("Enter message: ");
        fflush(stdout);

        if (!fgets(buffer, sizeof(buffer), stdin))
            break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        if (fprintf(server, "%s\n", buffer) < 0 ||
            fflush(server) == EOF)
            break;

        if (strcmp(buffer, "\\quit") == 0)
            break;
    }

    printf("Client terminated.\n");

    fclose(server);

    return 0;
}
