#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
  char *name;
  void (*handler)(char *args);
} CmdHandler;

CmdHandler builtin_cmd_handlers[];

void echo_handler(char *args);
void exit_handler(char *args);
void type_handler(char *cmd);

CmdHandler builtin_cmd_handlers[] = {
    {"echo", echo_handler},
    {"exit", exit_handler},
    {"type", type_handler},
};

// returns the index of the builtin command handler if cmd is a builtin command,
// otherwise returns -1
int get_builtin_cmd_handler_idx(char const *cmd) {
  for (int i = 0; i < sizeof(builtin_cmd_handlers) / sizeof(CmdHandler); i++) {
    if (strcmp(cmd, builtin_cmd_handlers[i].name) == 0) {
      return i;
    }
  }
  return -1;
}

char *get_external_cmd_path(char const *cmd) {
  char *original_path_val = getenv("PATH");
  if (original_path_val == NULL) {
    puts("no PATH environment variable");
    exit(1);
  }
  char *path_val = strdup(original_path_val);

  char *current_path;
  current_path = strtok(path_val, ":");

  while (current_path != NULL) {
    DIR *current_dir = opendir(current_path);
    if (current_dir == NULL) {
      current_path = strtok(NULL, ":");
      continue;
    }

    struct dirent *entry;
    while ((entry = readdir(current_dir))) {
      if (strncmp(entry->d_name, ".", 1) == 0 ||
          strncmp(entry->d_name, "..", 2) == 0) {
        continue;
      }

      if (strcmp(entry->d_name, cmd) == 0) {
        char *file_path =
            malloc(strlen(current_path) + strlen(entry->d_name) + 2);
        sprintf(file_path, "%s/%s", current_path, entry->d_name);

        if (access(file_path, X_OK) == 0) {
          closedir(current_dir);
          free(path_val);
          return file_path;
        }
        free(file_path);
      }
    }

    current_path = strtok(NULL, ":");
    closedir(current_dir);
  }
  free(path_val);
  return NULL;
}

void echo_handler(char *args) { printf("%s\n", args); }

void exit_handler(char *args) { exit(0); }

void type_handler(char *cmd) {
  if (get_builtin_cmd_handler_idx(cmd) != -1) {
    printf("%s is a shell builtin\n", cmd);
    return;
  }

  char *external_cmd_path = get_external_cmd_path(cmd);
  if (external_cmd_path != NULL) {
    printf("%s is %s\n", cmd, external_cmd_path);
    free(external_cmd_path);
    return;
  }

  printf("%s: not found\n", cmd);
}

int main(int argc, char *argv[]) {
  // Flush after every printf
  setbuf(stdout, NULL);

  while (1) {
    printf("$ ");
    char input[1024];
    fgets(input, sizeof(input), stdin);
    input[strcspn(input, "\n")] = '\0'; // Remove the trailing newline

    char *cmd = strtok(input, " ");

    // ビルトインコマンドの処理
    int i = get_builtin_cmd_handler_idx(cmd);
    if (i != -1) {
      builtin_cmd_handlers[i].handler(strtok(NULL, ""));
      continue;
    }

    printf("%s: command not found\n", input);
  }

  return 0;
}