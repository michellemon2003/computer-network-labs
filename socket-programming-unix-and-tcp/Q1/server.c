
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
    int server_fd, client_fd;
    struct sockaddr_un addr;
    char buffer[BUF_SIZE];
    FILE *client;

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    unlink(SOCKET_PATH);

    if (bind(server_fd, (struct sockaddr *)&addr,
             sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0) {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("Server is waiting for a client...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("Client connected.\n");

    client = fdopen(client_fd, "r");

    if (client == NULL) {
        perror("fdopen");
        close(client_fd);
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    while (fgets(buffer, sizeof(buffer), client)) {
        buffer[strcspn(buffer, "\r\n")] = '\0';

        printf("Received: %s\n", buffer);

        if (strcmp(buffer, "\\quit") == 0)
            break;
    }

    printf("Server terminated.\n");

    fclose(client);
    close(server_fd);
    unlink(SOCKET_PATH);

    return 0;
}
