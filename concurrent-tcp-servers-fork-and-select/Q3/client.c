
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8083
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

    while (1) {
        printf("Enter: ");
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL)
            break;

        if (strcmp(buf, "quit\n") == 0 ||
            strcmp(buf, "quit\r\n") == 0)
            break;

        size_t len = strlen(buf);
        size_t sent = 0;

        while (sent < len) {
            ssize_t n = send(sock, buf + sent,
                             len - sent, 0);

            if (n <= 0) {
                perror("send");
                close(sock);
                return 1;
            }

            sent += n;
        }
    }

    close(sock);
    return 0;
}
