
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUF_SIZE 1024

int main(void)
{
    int server_fd, client_fd;
    int opt = 1;
    struct sockaddr_in addr;
    char buffer[BUF_SIZE];
    FILE *in, *out;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr,
             sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Server is waiting for a client...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return 1;
    }

    in = fdopen(client_fd, "r");
    out = fdopen(dup(client_fd), "w");

    if (!in || !out) {
        perror("fdopen");
        return 1;
    }

    printf("Client connected.\n");

    while (1) {
        /* Receive client message */
        if (!fgets(buffer, sizeof(buffer), in))
            break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        printf("[You] %s\n", buffer);

        if (strcmp(buffer, "\\quit") == 0)
            break;

        /* Send server message */
        printf("[Me] ");
        fflush(stdout);

        if (!fgets(buffer, sizeof(buffer), stdin))
            break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        fprintf(out, "%s\n", buffer);

        if (fflush(out) == EOF)
            break;

        if (strcmp(buffer, "\\quit") == 0)
            break;
    }

    printf("Chat terminated.\n");

    fclose(in);
    fclose(out);
    close(server_fd);

    return 0;
}
