#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>

void printHelp(char* argv[]);
int parseArgs(int argc, char* argv[], char** program, char** startupParams, int* maximized);
HINSTANCE runProgram(char* program, char* parameters, int maximized);
void parseStartErrors(HINSTANCE result);

int main(int argc, char* argv[]) {
    char* program;
    char* startupParams;
    int maximized;

    int parseArgsResult = parseArgs(argc, argv, &program, &startupParams, &maximized);

    if (parseArgsResult == 0) {
        HINSTANCE startResult = runProgram(program, startupParams, maximized);
        if ((INT_PTR)startResult >= 32) {
            printf("Succesfully launched program");
            return 0;
        } else parseStartErrors(startResult);
    }
    printHelp(argv);
    return 1;
}

void printHelp(char* argv[]) {
    printf("%s\n", argv[0]);
    printf("A program that uses the `ShellExec` function to launch a new application with a specified list of startup parameters in Maximized or Minimized view\n");
    printf("Author: Polyanskiy R.D. BI-31\n\n");
    printf("Usage: %s /a <APPLICATION> /p \"param1 param2 param3 ...\" \n\n", argv[0]);
    printf("/?           Print this help and exit\n");
    printf("/a <STR>     Application name\n");
    printf("/m \"yes\" or \"no\"     Run in maximized view otherwise minimized\n");
    printf("/p <STR>     Startup parameters\n");
}

int parseArgs(int argc, char* argv[],
              char** program, char** startupParams, int* maximized) {
    if (argc == 2 && strcmp(argv[1], "/?") == 0)
        return 1;

    if (argc != 7)
        return 1;

    if (strcmp(argv[1], "/a") != 0 ||
        strcmp(argv[3], "/m") != 0 ||
        strcmp(argv[5], "/p") != 0)
        return 1;

    *program = argv[2];
    *maximized = strcmp(argv[4], "yes") == 0;
    *startupParams = argv[6];

    return 0;
              }

              HINSTANCE runProgram(char* program, char* parameters, int maximized) {
                  const char* lpOperation  = "open";
                  //const char* lpFile       = "notepad.exe";                 // Path to executable
                  //const char* lpParameters = "C:\\Users\\romalik\\Documents\\test.txt"; // Arguments passed to app
                  const char* lpDirectory  = NULL;

                  HINSTANCE result = (maximized == 1)
                  ? ShellExecute(NULL, lpOperation, program, parameters, lpDirectory, SW_SHOWMAXIMIZED)
                  : ShellExecute(NULL, lpOperation, program, parameters, lpDirectory, SW_SHOWMINIMIZED);

                  return result;
              }

              void parseStartErrors(HINSTANCE launchResult) {
                  int result = (INT_PTR)launchResult;
                  if (result == 0) printf("Not enough memory or system resources\n");
                  else if (result == 2) printf("The specified file not found\n");
                  else if (result == 3) printf("The specified path not found\n");
                  else if (result == 5) printf("Access denied\n");
                  else if (result == 8) printf("Not enough memory\n");
                  else if (result == 11) printf("Unacceptable exe file\n");
                  else if (result == 31) printf("There is not application associated with this file type\n");
              }
