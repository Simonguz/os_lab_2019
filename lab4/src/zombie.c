#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(){
    pid_t pid =fork();
    
    if (pid == 0){
        //дочерний
        printf("pid %d\n",getpid());
        printf("child finish\n");
        return 0;

    }else{
        // родитель
        printf("pid %d\n",getpid());
        printf("child finish\n");
        printf("child become a zombie\n");
        sleep(30);
        waitpid(pid,NULL,0);
        printf("zombie dead\n");

    }
    return 0;
}