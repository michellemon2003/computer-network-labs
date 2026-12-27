
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8082
#define BUFLEN 1024

void echo_service(int client_sock)
{
    char buf[BUFLEN];

    FILE *fp = fdopen(client_sock, "r+");

    if (fp == NULL) {
        close(client_sock);
        return;
    }

    while (fgets(buf, sizeof(buf), fp) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';

        if (strcmp(buf, "quit") == 0)
            break;

        printf("Recv from Client: %s\n", buf);
        fflush(stdout);

        fprintf(fp, "%s\n", buf);
        fflush(fp);
    }

    fclose(fp);
}

int main(void)
{
    int server_sock, client_sock;
    int client_cnt = 0;
    int opt = 1;
    struct sockaddr_in addr;

    signal(SIGCHLD, SIG_IGN);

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

    if (listen(server_sock, 10) < 0) {
        perror("listen");
        close(server_sock);
        return 1;
    }

    printf("Server is waiting for clients...\n");

    while (1) {
        client_sock = accept(server_sock, NULL, NULL);

        if (client_sock < 0) {
            perror("accept");
            continue;
        }

        client_cnt++;

        printf("New Client!\n");
        printf("Number of service client : %d\n",
               client_cnt);
        fflush(stdout);

        pid_t pid = fork();

        if (pid == 0) {
            close(server_sock);
            echo_service(client_sock);
            exit(EXIT_SUCCESS);
        }
        else if (pid > 0) {
            close(client_sock);
        }
        else {
            perror("fork");
            close(client_sock);
        }
    }

    close(server_sock);
    return 0;
}
