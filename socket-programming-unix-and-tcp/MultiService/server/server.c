
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8081
#define BUF_SIZE 1024

const char *service_menu =
    "[Service List]\n"
    "1. Get Current Time\n"
    "2. Download File\n"
    "3. Echo Server\n"
    "Enter:\n";

const char *file_menu =
    "[Available File List]\n"
    "1. Book.txt\n"
    "2. Linux.png\n"
    "3. Go back\n"
    "Enter:\n";

/* Receive one line from client */
int read_line(FILE *in, char *buffer, int size)
{
    if (!fgets(buffer, size, in))
        return 0;

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

/* Send text to client */
int send_text(FILE *out, const char *text)
{
    if (fputs(text, out) == EOF)
        return 0;

    return fflush(out) != EOF;
}

/* Service 1: Current time */
void send_current_time(FILE *out)
{
    time_t rawtime;
    struct tm *timeinfo;
    char buffer[BUF_SIZE];

    time(&rawtime);
    timeinfo = localtime(&rawtime);

    snprintf(buffer, sizeof(buffer),
             "Current local time and date: %s",
             asctime(timeinfo));

    send_text(out, buffer);
}

/* Service 2: File transfer */
int send_file(FILE *out, const char *filename)
{
    FILE *fp;
    char buffer[4096];
    long filesize;
    size_t n;

    fp = fopen(filename, "rb");

    if (!fp) {
        send_text(out, "ERROR\n");
        return 1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return send_text(out, "ERROR\n");
    }

    filesize = ftell(fp);
    rewind(fp);

    if (filesize < 0) {
        fclose(fp);
        return send_text(out, "ERROR\n");
    }

    /* Send file size first */
    fprintf(out, "FILE %ld\n", filesize);

    if (fflush(out) == EOF) {
        fclose(fp);
        return 0;
    }

    /* Send actual file bytes */
    while ((n = fread(buffer, 1,
                      sizeof(buffer), fp)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);

    if (fflush(out) == EOF)
        return 0;

    printf("File sent: %s (%ld bytes)\n",
           filename, filesize);

    return 1;
}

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

    printf("MultiService server started.\n");
    printf("Waiting for client...\n");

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
        /* Send main menu */
        if (!send_text(out, service_menu))
            break;

        if (!read_line(in, buffer, sizeof(buffer)))
            break;

        if (strcmp(buffer, "\\service 1") == 0) {
            printf("Service 1: Current Time\n");
            send_current_time(out);
        }

        else if (strcmp(buffer, "\\service 2") == 0) {
            printf("Service 2: Download File\n");

            if (!send_text(out, file_menu))
                break;

            if (!read_line(in, buffer, sizeof(buffer)))
                break;

            if (strcmp(buffer, "1") == 0) {
                if (!send_file(out, "Book.txt"))
                    break;
            }

            else if (strcmp(buffer, "2") == 0) {
                if (!send_file(out, "Linux.png"))
                    break;
            }

            /* Option 3 returns to main menu */
        }

        else if (strcmp(buffer, "\\service 3") == 0) {
            printf("Service 3: Echo Server\n");

            while (1) {
                if (!read_line(in, buffer,
                               sizeof(buffer)))
                    goto finish;

                if (strcmp(buffer, "\\quit") == 0)
                    break;

                printf("Echo: %s\n", buffer);

                fprintf(out, "%s\n", buffer);

                if (fflush(out) == EOF)
                    goto finish;
            }
        }

        else if (strcmp(buffer, "\\quit") == 0) {
            break;
        }
    }

finish:
    printf("Server terminated.\n");

    fclose(in);
    fclose(out);
    close(server_fd);

    return 0;
}
