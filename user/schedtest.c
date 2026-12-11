#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define CHILDREN 3
#define WORK 30000000

int
main(void)
{
    int start = uptime();

    printf("Scheduling test: %d processes\n", CHILDREN);

    for(int i = 0; i < CHILDREN; i++){
        int pid = fork();

        if(pid < 0){
            printf("fork failed\n");
            exit(1);
        }

        if(pid == 0){
            printf("P%d (PID %d) started at tick %d\n",
                   i + 1, getpid(), uptime() - start);

            for(int phase = 1; phase <= 3; phase++){
                volatile unsigned long result = 0;

                for(int j = 0; j < WORK; j++){
                    result += j;
                }

                printf("P%d phase %d at tick %d\n",
                       i + 1, phase, uptime() - start);
            }

            printf("P%d finished at tick %d\n",
                   i + 1, uptime() - start);

            exit(0);
        }
    }

    for(int i = 0; i < CHILDREN; i++){
        wait(0);
    }

    printf("Total elapsed ticks: %d\n", uptime() - start);
    exit(0);
}
