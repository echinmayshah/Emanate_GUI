#include<stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#include <sys/wait.h>


#if 0 
int run_system_command(char *cmd){

    int ret = system(cmd);
    printf("CMD:%s\nRET:%d\n",cmd,ret);

    return ret;
}

#else
int run_system_command(char *cmd){
//pid_t parent = getpid();
pid_t pid = fork();
char *const parmList[] = {cmd};

if (pid == -1)
{
    // error, failed to fork()
    return -1;
} 
else if (pid > 0)
{
    int status;
    if(waitpid(pid, &status, 0));
    return status;

}
else 
{
    // we are the child
    return execv("/bin/bash",parmList);
    //_exit(EXIT_FAILURE);   // exec never returns
}

}
#endif