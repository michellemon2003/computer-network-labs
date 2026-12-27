
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

void handler(int sig)
{
    (void)sig;
    write(STDOUT_FILENO, "\nHandler is called.\n", 20);
    exit(EXIT_SUCCESS);
}

int main(void)
{
    signal(SIGINT, handler);

    printf("Sleep begins!\n");
    sleep(1000);
    printf("Wake up!\n");

    return 0;
}
