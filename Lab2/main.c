#include <stdio.h>
#include <stdlib.h> //malloc
#include <string.h>

char *replace(char* before, char* oldSub, char* newSub);
void printHelp(char* argv[]);
int parseArgs(int argc, char* argv[], char** input, char** oldSub, char** newSub);

int main(int argc, char* argv[]) {
  char* input;
  char* oldSub;
  char* newSub;

  if (parseArgs(argc, argv, &input, &oldSub, &newSub) == 0) {
    char* result = replace(input, oldSub, newSub);

    printf("Input string: %s \n", input);
    printf("Result string: %s \n", result);

    free(result);
  }

  return 0;
}

char* replace(char* before, char* oldSub, char* newSub) {
  int oldLen = strlen(oldSub); 
  int newLen = strlen(newSub);
  int beforeLen = strlen(before);
  
  char* after;
  char* allowed = "!@#$%^&*()+-\"№;:?* ,.\n\r";

  if (oldLen == newLen)
    // +1 cuz '\0'
    after = malloc((beforeLen + 1) * sizeof(char));
  else {
    int occurences = 0;
    int i = 0; 
    while (i < beforeLen) {
      // search string
      if (strstr(&before[i], oldSub) == &before[i]) {
        i += oldLen;
        if (before[i] == '\0' && strchr(allowed, before[i]) != NULL)
          occurences++;
      } else i++; 
    }

    int subDiff = newLen - oldLen;
    int afterLen = beforeLen + occurences * subDiff;

    after = malloc((afterLen + 1) * sizeof(char));
  }
  
  int i = 0;
  int j = 0;

  while (i < beforeLen) {
    if (strstr(&before[i], oldSub) == &before[i]) {
        char next = before[i + oldLen];

        if (next == '\0' || strchr(allowed, next) != NULL) {
            strcpy(&after[j], newSub);
            i += oldLen;
            j += newLen;
        } else {
            strcpy(&after[j], &before[i]);
            i += oldLen;
            j += oldLen;
        }
    } else {
        after[j++] = before[i++];
    }
} 

  after[j] = '\0';
  return after;
}

void printHelp(char* argv[]) {
  printf("%s\n", argv[0]);
  printf("Tool to replace all occurences of a specific substring in a string with another substring\n");
  printf("Author: Polyanskiy R.D. BI-31\n\n");
  printf("Usage: %s /s <input> /o <old> /n <new> \n\n", argv[0]);
  printf("/?           Print this help and exit\n");
  printf("/s <STR>     Input string\n");
  printf("/o <STR>     Old substring\n");
  printf("/n <STR>     New substring\n");
}

int parseArgs(int argc, char* argv[], char** input, char** oldSub, char** newSub) {
  if (argc == 2 && strcmp(argv[0], "/?") == 0) printHelp(argv);
  if (argc == 7) {
    for (int i = 0; i < argc; i++) {
      if (strcmp(argv[i], "/s") == 0) {
        if (i + 1 >= argc) return 1;
        *input = argv[++i];
      }
      else if (strcmp(argv[i], "/o") == 0) {
        if (i + 1 >= argc) return 1;
        *oldSub = argv[++i];
      }
      else if (strcmp(argv[i], "/n") == 0) {
        if (i + 1 >= argc) return 1;
        *newSub = argv[++i];
      }
    }
    return 0;
  }
  printHelp(argv);
  return 1;
}
