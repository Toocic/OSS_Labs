#include <stdio.h>
#include <stdlib.h> //malloc
#include <string.h>

char *replace(char* before, char* oldSub, char* newSub);
void printHelp();

int main(int argc, char* argv[]) {
  char string[] = "Hate the sinlove the sinner";
  
  char* result = replace(string, "sin", "a");

  printf("before: %s\n", string);
  printf("after: %s\n", result);

  free(result);

  return 0;
}

char* replace(char* before, char* oldSub, char* newSub) {
  int oldLen = strlen(oldSub); 
  int newLen = strlen(newSub);
  int beforeLen = strlen(before);

  char* after;

  if (oldLen == newLen)
    // +1 cuz ''
    after = malloc((beforeLen + 1) * sizeof(char));
  else {
    int occurences = 0;
    int i = 0; 
    while (i < beforeLen) {
      // search string
      if (strstr(&before[i], oldSub) == &before[i]) {
        occurences++;
        i += oldLen;
      } else i++; 
    }

    int subDiff = newLen - oldLen;
    int afterLen = beforeLen + occurences * subDiff;
    
    after = malloc((afterLen + 1) * sizeof(char));
  }
  
  int i = 0;
  int j = 0;

  while (i < strlen(before)) {
    if (strstr(&before[i], oldSub) == &before[i]) {
      // cp a new word to allocated string
      strcpy(&after[j], newSub);
      i += oldLen;
      j += newLen;
    } else {
      // else paste symbol from before in allocated string
      after[j] = before[i];
      i++;
      j++;
    }
  }

  after[j] = '\0';
  return after;
}
