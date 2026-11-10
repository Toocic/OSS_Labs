#include <stdio.h>
#include <string.h>

void printHelp(char* argv[]);
int parseArgs(int argc, char* argv[]);
int print_services();
int print_service_info(char* service);
int print_modules();

int main(int argc, char* argv[]) {
  return parseArgs(argc, argv);
}

int print_services() {
    FILE *p = popen(
        "systemctl list-units --type=service --all "
        "--plain --no-legend --no-pager 2>/dev/null", "r"
    );

    if (!p) {
        perror("popen");
        return 1;
    }

    printf("%-40s %-20s %-15s %-15s %s\n",
           "SERVICE_NAME", "LOAD", "ACTIVE", "SUB", "DESCRIPTION");

    printf("%-40s %-20s %-15s %-15s %s\n",
           "------------", "----", "------", "---", "-----------");

    char line[1024];
    char name[256], load[32], active[32], sub[32];
    char description[512];

    int count = 0;

    while (fgets(line, sizeof(line), p)) {
        int parsed = sscanf(line, "%255s %31s %31s %31s %511[^\n]",
                            name, load, active, sub, description);

        if (parsed < 4)
            continue;

        if (parsed < 5)
            description[0] = '\0';

        printf("%-40s %-20s %-15s %-15s %s\n",
               name, load, active, sub, description);
        count++;
    }

    pclose(p);

    printf("\nTotal: %d\n", count);

    return 0;
}

int print_modules() {
  FILE *f = fopen("/proc/modules", "r");

  if (!f) { perror("fopen"); return 1; }

  printf("%-40s %-20s %-20s %s \n",
         "NAME", "SIZE", "USING", "STATE");
  printf("%-40s %-20s %-20s %s \n",
         "----", "----", "-----", "-----");

  char line[1024];
  char name[256], ssize[32], using[4], dependency[512], state[32], offset[32];

  int size;
  int count;

  while (fgets(line, sizeof(line), f)) {
    int parsed = sscanf(line, "%255s %31s %3s %511s %31s %31s[^\n]",
                        name, ssize, using, dependency, state, offset);

    printf("%-40s %-20s %-20s %s \n",
            name, ssize, using, state);
    count++;
  }

  fclose(f);

  printf("\nTotal: %d\n", count);

  return 0;
}

int print_service_info(char* service) {
  char cmd[512];
  snprintf(cmd, sizeof cmd,
    "systemctl show --no-pager -p Id,Description,LoadState,ActiveState,"
    "SubState,Type,MainPID,ExecStart,UnitFileState,FragmentPath,"
    "MemoryCurrent '%s' 2>/dev/null", service);
 
  FILE *p = popen(cmd, "r");
  if (!p) { perror("popen"); return 1; }
  
  char line[1024];

  printf("Detailed information about %s: \n", service);
  
  while (fgets(line, sizeof(line), p)) {
    printf("%s", line);
  }

  pclose(p);

  return 0;
}

int parseArgs(int argc, char* argv[]) {

    if (argc == 2 && strcmp(argv[1], "/?") == 0) {
        printHelp(argv);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "/d") == 0)
      return print_modules();

    if (argc == 3 && strcmp(argv[1], "/i") == 0)
      return print_service_info(argv[2]);
    
    return print_services();
}

void printHelp(char* argv[]) {
  printf("%s\n", argv[0]);
  printf("A program that print information about system services and drives \n");
  printf("Author: Polyanskiy R.D. BI-31\n\n");
  printf("Usage: %s [PARAMS]\n\n", argv[0]);
  printf("Params: \n");
  printf("/?           Print this help and exit\n");
  printf("/d           Print system modules\n");
  printf("/i <STR>     Print detailed information about specific service\n");
}
