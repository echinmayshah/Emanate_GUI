#include<stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_ARGS 1


int runcmd(char *cmd)
{
  char* argv[MAX_ARGS];
  pid_t child_pid;
  int child_status;


  child_pid = fork();
  if(child_pid == 0) {
    /* This is done by the child process. */

    execv(argv[0], argv);
    
    /* If execv returns, it must have failed. */

    printf("Unknown command\n");
    exit(0);
  }
  else {
     /* This is run by the parent.  Wait for the child
        to terminate. */
     pid_t tpid;
     do {
       tpid = wait(&child_status);
       if(tpid != child_pid){
		printf("process terminated\n");
	}
     } while(tpid != child_pid);

     return child_status;
  }
}


int main(){

	runcmd("date");

return 1;
}

