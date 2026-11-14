
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static const char *phrases[] = {
    "mama mila ramu", "raz, dva, tri, chetyre, pyat",
    "v lesu rodilas yolochka", "shla Sasha po shosse", "bezhit ruchey, zhurchit"
};
#define NPHR (sizeof phrases / sizeof *phrases)

static CRITICAL_SECTION cs;  
static HANDLE hExit;          
static DWORD WINAPI worker(LPVOID p);

void print_help(char* argv[]);

int parse_args(int argc, char* argv[]);
int run_threads(int threads_count); 

int main(int argc, char **argv)
{
   return parse_args(argc, argv);
}

static DWORD WINAPI worker(LPVOID p) {
    int id = (int)(INT_PTR)p;
    srand((unsigned)time(NULL) + id * 1000); 
    DWORD ms = 200 + rand() % 1000;

    while (WaitForSingleObject(hExit, 0) != WAIT_OBJECT_0) {
        Sleep(ms);
        if (WaitForSingleObject(hExit, 0) == WAIT_OBJECT_0) break;

        EnterCriticalSection(&cs);
        printf("[thread %d] %s (pause %lu ms)\n", id, phrases[id % NPHR], ms);
        fflush(stdout);
        LeaveCriticalSection(&cs);
    }
    return 0;
}

int parse_args(int argc, char* argv[]) {
    if (argc == 2) { print_help(argv); return 1; } 
    if (argc == 3 && strcmp(argv[1], "/c") == 0) {
        int threads_count = atoi(argv[2]);
        if (threads_count && threads_count > 0) return run_threads(threads_count);
        return 1;
    }

    return run_threads(3);
}

void print_help(char* argv[]) {
  printf("%s\n", argv[0]);
  printf("A program for working with threads \n");
  printf("Author: Polyanskiy R.D. BI-31\n\n");
  printf("Usage: %s [PARAMS]\n\n", argv[0]);
  printf("Params: \n");
  printf("/?           Print this help and exit\n");
  printf("/c <INT>     Set threads count\n");
}

int run_threads(int threads_count) {
    HANDLE hMutex = CreateMutexA(NULL, FALSE, "Global\\Lab5_SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        puts("Programma uzhe zapushchena!");
        return 1;
    }

    int n = threads_count > 0 ? threads_count : 3;
    HANDLE *th = malloc(n * sizeof *th);
    InitializeCriticalSection(&cs);
    hExit = CreateEventA(NULL, TRUE, FALSE, NULL); 

    int started = 0;
    for (; started < n; started++) {
        th[started] = CreateThread(NULL, 0, worker, (LPVOID)(INT_PTR)(started + 1), 0, NULL);
        if (!th[started]) break;
    }

    printf("Threads started: %d. Press Enter to exit.\n", started);
    getchar();

    SetEvent(hExit);                                  
    WaitForMultipleObjects(started, th, TRUE, INFINITE);

    for (int i = 0; i < started; i++) CloseHandle(th[i]);
    CloseHandle(hExit);
    DeleteCriticalSection(&cs);
    CloseHandle(hMutex);
    free(th);
    puts("Done.");
    return 0;
}