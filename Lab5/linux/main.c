#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> //intptr_t
#include <stdatomic.h>
#include <string.h>
#include <threads.h>
#include <sys/socket.h>
#include <sys/un.h> //sockaddr_un, 

static const char *phrases[] = {
    "мама мыла раму", "раз, два, три, четыре, пять",
    "в лесу родилась ёлочка", "шла Саша по шоссе", "бежит ручей, журчит"
};
#define NPHR (sizeof phrases / sizeof *phrases)

static mtx_t cs;          // критическая секция консоли 
static atomic_bool stop;  // "событие" завершения 

static int worker(void *p);
static int already_running(void);

void print_help(char* argv[]);

int parse_args(int argc, char* argv[]);
int run_threads(int threads_count); 

int main(int argc, char **argv) {
    return parse_args(argc, argv);
}

static int already_running(void) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un a = { .sun_family = AF_UNIX, .sun_path = "\0Lab5" };
    return bind(fd, (struct sockaddr *)&a, offsetof(struct sockaddr_un, sun_path) + 5) < 0;
}


static int worker(void* p) {
    int id = (int)(intptr_t)p;
    unsigned seed = (unsigned)time(NULL) * 31 + id;
    int ms = 300 + rand_r(&seed) % 1000;
    while (!atomic_load(&stop)) {
        thrd_sleep(&(struct timespec){ ms / 1000, (ms % 1000) * 1000000L }, NULL);
        if (atomic_load(&stop)) break;

        mtx_lock(&cs);
        printf("[поток %d] %s (пауза %d мс)\n", id, phrases[id % NPHR], ms);
        fflush(stdout);
        mtx_unlock(&cs);
    }
    return 0;
}

int run_threads(int threads_count) {
    if (already_running()) {
        puts("Программа уже запущена!");
        return 1;
    } 
    
    thrd_t th[threads_count];
    mtx_init(&cs, mtx_plain);

    int started = 0;
    while (started < threads_count &&
           thrd_create(&th[started], worker, (void *)(intptr_t)(started + 1)) == thrd_success)
        started++;

    printf("Запущено потоков: %d. Нажмите Enter для завершения.\n", started);
    getchar();

    atomic_store(&stop, 1);
    for (int i = 0; i < started; i++)
        thrd_join(th[i], NULL);

    mtx_destroy(&cs);
    puts("Приложение завершено.");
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
