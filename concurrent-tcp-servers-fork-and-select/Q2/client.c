
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8082
#define BUFLEN 1024

int main(void)
{
    int sock;
    struct sockaddr_in addr;
    char buf[BUFLEN];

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

    FILE *fp = fdopen(sock, "r+");

    if (fp == NULL) {
        close(sock);
        return 1;
    }

    while (1) {
        printf("Enter message: ");
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL)
            break;

        buf[strcspn(buf, "\r\n")] = '\0';

        fprintf(fp, "%s\n", buf);
        fflush(fp);

        if (strcmp(buf, "quit") == 0)
            break;

        if (fgets(buf, sizeof(buf), fp) == NULL)
            break;

        printf("Recv from Server:\n%s", buf);
    }

    fclose(fp);
    return 0;
}
