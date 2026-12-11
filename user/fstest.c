#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BLOCK_SIZE 1024

static char data[BLOCK_SIZE];

static void
createfile(char *name)
{
    int fd = open(name, O_CREATE | O_WRONLY);

    if(fd < 0){
        printf("Cannot create %s\n", name);
        exit(1);
    }

    printf("Writing file %s\n", name);

    if(write(fd, data, sizeof(data)) != sizeof(data)){
        printf("Write failed\n");
        close(fd);
        exit(1);
    }

    close(fd);
}

int
main(void)
{
    unlink("testA");
    unlink("testB");
    unlink("testC");

    memset(data, 'X', sizeof(data));

    printf("=== FILESYSTEM ALLOCATION TEST ===\n");

    createfile("testA");
    createfile("testB");

    printf("Deleting file testA\n");

    if(unlink("testA") < 0){
        printf("Delete failed\n");
        exit(1);
    }

    createfile("testC");

    unlink("testB");
    unlink("testC");

    printf("=== END FILESYSTEM TEST ===\n");

    exit(0);
}
