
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
    int sock;
    struct sockaddr_in addr;
    char buffer[BUF_SIZE];
    FILE *in, *out;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    in = fdopen(sock, "r");
    out = fdopen(dup(sock), "w");

    if (!in || !out) {
        perror("fdopen");
        return 1;
    }

    printf("Connected to server.\n");

    while (1) {
        /* Send client message first */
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

        /* Receive server message */
        if (!fgets(buffer, sizeof(buffer), in))
            break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        printf("[You] %s\n", buffer);

        if (strcmp(buffer, "\\quit") == 0)
            break;
    }

    printf("Chat terminated.\n");

    fclose(in);
    fclose(out);

    return 0;
}
