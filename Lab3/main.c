#include <stdio.h>
#include <string.h>
#include <unistd.h> //execvp
#include <sys/types.h> // pid_t
#include <sys/wait.h> // wait,  WEXITSTATUS

void printHelp(char* argv[]);
int parseArgs(int argc, char* argv[], char** application, char*** startupParams);
int startApplication(char* application, char** startupParams);

int main(int argc, char* argv[]) {
    char* application;
    char** startupParams = NULL;

    int result = parseArgs(argc, argv, &application, &startupParams);
    if (result == 0) {
      int startResult = startApplication(application, startupParams);
      if (startResult == 0) return 0;
    }
    printHelp(argv);
    return 1;
}

void printHelp(char* argv[]) {
  printf("%s\n", argv[0]);
  printf("A program that uses the `exec` family of functions to launch a new application with a specified list of startup parameters.\n");
  printf("Author: Polyanskiy R.D. BI-31\n\n");
  printf("Usage: %s /a <APPLICATION> /p [param1] [param2] [param3] ... \n\n", argv[0]);
  printf("/?           Print this help and exit\n");
  printf("/a <STR>     Application name\n");
  printf("/p <STR>     Startup parameters\n");
}

int parseArgs(int argc, char* argv[],
              char** application, char*** startupParams) {
    if (argc == 2 && strcmp(argv[1], "/?") == 0) {
        return 1;
    }

    if (argc < 5) {
        return 1;
    }

    if (strcmp(argv[1], "/a") != 0 ||
        strcmp(argv[3], "/p") != 0) {
        return 1;
    }

    *application = argv[2];
    *startupParams = &argv[3]; 

    return 0;
}

int startApplication(char* application, char** startupParams) {
  // 1. Create a child process
  pid_t pid = fork();

  if (pid < 0) {
    // Fork failed
    perror("Fork failed");
    return 1;
  }

  else if (pid == 0) {
    // 2. Inside the Child Process: Define the program and arguments

    execvp(application, startupParams);

    // If execvp returns, an error occurred
    perror("Exec failed");
    return 1;
  } else {
    int status;
    wait(&status);
    printf("Child process finished with exit code: %d. Main continues\n", WEXITSTATUS(status));
  }

  return 0;
}
