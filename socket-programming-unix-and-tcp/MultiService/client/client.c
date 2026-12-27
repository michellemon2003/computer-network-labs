
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8081
#define BUF_SIZE 1024

/* Receive one line */
int read_line(FILE *in, char *buffer, int size)
{
    if (!fgets(buffer, size, in))
        return 0;

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

/* Send one line */
int send_line(FILE *out, const char *message)
{
    if (fprintf(out, "%s\n", message) < 0)
        return 0;

    return fflush(out) != EOF;
}

/* Receive and display a menu */
int show_menu(FILE *in)
{
    char buffer[BUF_SIZE];

    while (read_line(in, buffer, sizeof(buffer))) {
        printf("%s\n", buffer);

        if (strcmp(buffer, "Enter:") == 0)
            return 1;
    }

    return 0;
}

/* Receive file bytes and save locally */
int download_file(FILE *in, const char *filename)
{
    char buffer[4096];
    long filesize;
    long remaining;
    size_t n, chunk;
    FILE *fp;

    if (!read_line(in, buffer, sizeof(buffer)))
        return 0;

    if (strcmp(buffer, "ERROR") == 0) {
        printf("File not available.\n");
        return 1;
    }

    if (sscanf(buffer, "FILE %ld", &filesize) != 1
        || filesize < 0) {
        printf("Invalid file information.\n");
        return 0;
    }

    fp = fopen(filename, "wb");

    if (!fp) {
        perror("fopen");
        return 0;
    }

    remaining = filesize;

    while (remaining > 0) {
        chunk = remaining > (long)sizeof(buffer)
                ? sizeof(buffer)
                : (size_t)remaining;

        n = fread(buffer, 1, chunk, in);

        if (n == 0) {
            fclose(fp);
            remove(filename);
            printf("Download failed.\n");
            return 0;
        }

        if (fwrite(buffer, 1, n, fp) != n) {
            fclose(fp);
            remove(filename);
            return 0;
        }

        remaining -= (long)n;
    }

    if (fclose(fp) != 0) {
        remove(filename);
        return 0;
    }

    printf("Downloaded: %s (%ld bytes)\n",
           filename, filesize);

    return 1;
}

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

    printf("Connected to MultiService server.\n");

    while (1) {
        if (!show_menu(in))
            break;

        if (!read_line(stdin, buffer, sizeof(buffer)))
            break;

        /* Service 1: Current Time */
        if (strcmp(buffer, "1") == 0) {
            if (!send_line(out, "\\service 1"))
                break;

            if (!read_line(in, buffer, sizeof(buffer)))
                break;

            printf("%s\n\n", buffer);
        }

        /* Service 2: Download File */
        else if (strcmp(buffer, "2") == 0) {
            if (!send_line(out, "\\service 2"))
                break;

            if (!show_menu(in))
                break;

            if (!read_line(stdin, buffer,
                           sizeof(buffer)))
                break;

            if (!send_line(out, buffer))
                break;

            if (strcmp(buffer, "1") == 0) {
                if (!download_file(in, "Book.txt"))
                    break;
            }

            else if (strcmp(buffer, "2") == 0) {
                if (!download_file(in, "Linux.png"))
                    break;
            }

            printf("\n");
        }

        /* Service 3: Echo Server */
        else if (strcmp(buffer, "3") == 0) {
            if (!send_line(out, "\\service 3"))
                break;

            printf("Echo service started.\n");

            while (1) {
                printf("[Me] ");
                fflush(stdout);

                if (!read_line(stdin, buffer,
                               sizeof(buffer)))
                    goto finish;

                if (!send_line(out, buffer))
                    goto finish;

                if (strcmp(buffer, "\\quit") == 0)
                    break;

                if (!read_line(in, buffer,
                               sizeof(buffer)))
                    goto finish;

                printf("[You] %s\n", buffer);
            }
        }

        /* Exit from main menu */
        else if (strcmp(buffer, "\\quit") == 0) {
            send_line(out, "\\quit");
            break;
        }

        else {
            printf("Invalid selection.\n");
            send_line(out, "invalid");
        }
    }

finish:
    printf("Client terminated.\n");

    fclose(in);
    fclose(out);

    return 0;
}
