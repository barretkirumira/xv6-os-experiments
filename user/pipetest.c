#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define DATA_SIZE 1024
#define READER_DELAY 20

static char data[DATA_SIZE];
static char received[DATA_SIZE];

int
main(void)
{
    int fd[2];

    if(pipe(fd) < 0){
        printf("Pipe creation failed\n");
        exit(1);
    }

    for(int i = 0; i < DATA_SIZE; i++)
        data[i] = 'A' + (i % 26);

    int start = uptime();

    printf("=== PIPE BUFFER TEST ===\n");
    printf("Payload: %d bytes\n", DATA_SIZE);
    printf("Reader delay: %d ticks\n", READER_DELAY);

    int pid = fork();

    if(pid < 0){
        close(fd[0]);
        close(fd[1]);
        exit(1);
    }

    if(pid == 0){
        close(fd[0]);

        int before = uptime();

        printf("Writer starts at tick %d\n",
               before - start);

        int n = write(fd[1], data, DATA_SIZE);
        int after = uptime();

        printf("Writer completed at tick %d\n",
               after - start);
        printf("Write duration: %d ticks\n",
               after - before);
        printf("Bytes written: %d\n", n);

        close(fd[1]);
        exit(n == DATA_SIZE ? 0 : 1);
    }

    close(fd[1]);

    sleep(READER_DELAY);

    printf("Reader starts at tick %d\n",
           uptime() - start);

    int total = 0;

    while(total < DATA_SIZE){
        int n = read(fd[0], received + total,
                     DATA_SIZE - total);

        if(n <= 0)
            break;

        total += n;
    }

    close(fd[0]);

    int status;
    wait(&status);

    int valid = (total == DATA_SIZE && status == 0);

    for(int i = 0; i < total; i++){
        if(received[i] != data[i])
            valid = 0;
    }

    printf("Bytes received: %d\n", total);
    printf("Data integrity: %s\n",
           valid ? "PASS" : "FAIL");

    printf("=== END PIPE TEST ===\n");

    exit(valid ? 0 : 1);
}
