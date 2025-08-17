#include "Engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUFFER_SIZE 256

typedef struct fdpipe {
  int parent[2];
  int child[2];
} fdpipe;

static void parentProcess(fdpipe p);
static void childProcess(fdpipe p);

int engine_start(void) {
  pid_t pid;
  fdpipe p = {};

  // Create pipes
  if (pipe(p.parent) == -1 || pipe(p.child) == -1) {
    perror("pipe");
    exit(EXIT_FAILURE);
  }

  // Fork the process
  pid = fork();
  if (pid == -1) {
    perror("fork");
    exit(EXIT_FAILURE);
  }

  if (pid == 0) {
    childProcess(p);
  } else {
    parentProcess(p);
  }

  return 0;
}

static void parentProcess(fdpipe p) {
  close(p.parent[0]); // Close unused read end
  close(p.child[1]);  // Close unused write end
  char buffer[BUFFER_SIZE];
  int i = 0;
  while (1 == 1) {
    sleep(1);
    // Write to child
    char *parentMessage = malloc(sizeof(char) * 100);
    sprintf(parentMessage, "Hello from parent %d", i);
    i++;
    if (write(p.parent[1], parentMessage, strlen(parentMessage)) == -1) {
      perror("write to child");
      exit(EXIT_FAILURE);
    }
    free(parentMessage);

    // Read from child
    ssize_t bytesRead = read(p.child[0], buffer, BUFFER_SIZE);
    if (bytesRead == -1) {
      perror("read from child");
      exit(EXIT_FAILURE);
    }
    buffer[bytesRead] = '\0';
    printf("Parent received: %s\n", buffer);
  }

  close(p.parent[1]); // Close write end
  close(p.child[0]);  // Close read end
}

static void childProcess(fdpipe p) {
  close(p.parent[1]); // Close unused write end
  close(p.child[0]);  // Close unused read end
  char buffer[BUFFER_SIZE];

  while (1 == 1) {
    // Read from parent
    ssize_t bytesRead = read(p.parent[0], buffer, BUFFER_SIZE);
    if (bytesRead == -1) {
      perror("read from parent");
      exit(EXIT_FAILURE);
    }
    buffer[bytesRead] = '\0';
    printf("Child received: %s\n", buffer);

    // Write to parent
    const char *childMessage = "Hello from child";
    if (write(p.child[1], childMessage, strlen(childMessage)) == -1) {
      perror("write to parent");
      exit(EXIT_FAILURE);
    }
  }

  close(p.parent[0]); // Close read end
  close(p.child[1]);  // Close write end
}
