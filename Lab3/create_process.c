#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

void printHelp(char* argv[]);
int parseArgs(int argc, char* argv[], char** program, char** startupParams);
void launchProgram(char* program, char* params);

int main(int argc, char* argv[]) {
    char* program;
    char* params;

    int argsResult = parseArgs(argc, argv, &program, &params);

    if (argsResult == 0) {
        launchProgram(program, params);
    }

    return 0;
}

void printHelp(char* argv[]) {
    printf("%s\n", argv[0]);
    printf("A program that uses the `CreateProcess` function to launch a new application with a specified list of startup parameters\n");
    printf("Author: Polyanskiy R.D. BI-31\n\n");
    printf("Usage: %s /a <APPLICATION> /p \"param1 param2 param3 ...\" \n\n", argv[0]);
    printf("/?           Print this help and exit\n");
    printf("/a <STR>     Application name\n");
    printf("/p <STR>     Startup parameters\n");
}

int parseArgs(int argc, char* argv[],
              char** program, char** startupParams) {
    if (argc == 2 && strcmp(argv[1], "/?") == 0)
        return 1;

    if (argc != 5)
        return 1;

    if (strcmp(argv[1], "/a") != 0 ||
        strcmp(argv[3], "/p") != 0)
        return 1;

    *program = argv[2];
    *startupParams = argv[4];

    return 0;
              }

              void launchProgram(char* program, char* params) {
                  STARTUPINFO si;
                  PROCESS_INFORMATION pi;

                  // Zero out the structures
                  ZeroMemory(&si, sizeof(si));
                  si.cb = sizeof(si);
                  ZeroMemory(&pi, sizeof(pi));

                  // 1. Configure window state flags
                  si.dwFlags = STARTF_USESHOWWINDOW;

                  // Run program normally:
                  si.wShowWindow = SW_SHOWNORMAL;

                  // 2. Format the application path and arguments into a single command line string
                  // Note: The first token should ideally be the executable path, followed by arguments.
                  // We use a modifiable char array because CreateProcessW can modify this string during execution.
                  char cmdLine[1024];
                  snprintf(cmdLine, sizeof(cmdLine),
                           "\"%s\" %s", program, params);

                  // 3. Start the child process
                  if (!CreateProcess(
                      NULL,           // Application Name (NULL means look at the command line string)
                      cmdLine,        // Command line string containing app path + arguments
                      NULL,           // Process handle not inheritable
                      NULL,           // Thread handle not inheritable
                      FALSE,          // Set handle inheritance to FALSE
                      0,              // No creation flags
                      NULL,           // Use parent's environment block
                      NULL,           // Use parent's starting directory
                      &si,            // Pointer to STARTUPINFO structure
                      &pi             // Pointer to PROCESS_INFORMATION structure
                  ))
                      printf("CreateProcess failed (%lu).\n", GetLastError());

                      // 4. Clean up handless

                      // Always close handles when done to avoid leaks
                      CloseHandle(pi.hProcess);
                      CloseHandle(pi.hThread);
              }
