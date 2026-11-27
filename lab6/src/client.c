#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>
#include <arpa/inet.h>

#include "common.h" // <--- ПОДКЛЮЧАЕМ НАШУ БИБЛИОТЕКУ

struct Server {
  char ip[255];
  int port;
};

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) return false;
  if (errno != 0) return false;
  *val = i;
  return true;
}

struct ClientThreadArgs {
  struct Server server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t *total_result;
  pthread_mutex_t *mutex;
};

void *ConnectToServer(void *arg) {
  struct ClientThreadArgs *args = (struct ClientThreadArgs *)arg;
  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons(args->server.port);
  
  if (inet_pton(AF_INET, args->server.ip, &server.sin_addr) <= 0) {
      fprintf(stderr, "Invalid IP address: %s\n", args->server.ip);
      return NULL;
  }

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) return NULL;

  if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
    fprintf(stderr, "Connection failed to %s:%d\n", args->server.ip, args->server.port);
    close(sck);
    return NULL;
  }

  char task[sizeof(uint64_t) * 3];
  memcpy(task, &args->begin, sizeof(uint64_t));
  memcpy(task + sizeof(uint64_t), &args->end, sizeof(uint64_t));
  memcpy(task + 2 * sizeof(uint64_t), &args->mod, sizeof(uint64_t));

  if (send(sck, task, sizeof(task), 0) < 0) {
    close(sck);
    return NULL;
  }

  char response[sizeof(uint64_t)];
  if (recv(sck, response, sizeof(response), 0) < 0) {
    close(sck);
    return NULL;
  }

  uint64_t answer = 0;
  memcpy(&answer, response, sizeof(uint64_t));

  pthread_mutex_lock(args->mutex);
  *(args->total_result) = MultModulo(*(args->total_result), answer, args->mod); // Используем функцию из библиотеки
  pthread_mutex_unlock(args->mutex);

  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0; // Исправлено с -1 на 0
  uint64_t mod = 0;
  char servers[255] = {'\0'}; 

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);
    if (c == -1) break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0: ConvertStringToUI64(optarg, &k); break;
      case 1: ConvertStringToUI64(optarg, &mod); break;
      case 2: strncpy(servers, optarg, sizeof(servers) - 1); break;
      }
    } break;
    }
  }

  if (k == 0 || mod == 0 || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n", argv[0]);
    return 1;
  }

  FILE *file = fopen(servers, "r");
  if (!file) return 1;

  struct Server *to = malloc(sizeof(struct Server) * 100); 
  unsigned int servers_num = 0;
  char line[256];
  
  while (fgets(line, sizeof(line), file)) {
    line[strcspn(line, "\r\n")] = 0; 
    char *colon = strchr(line, ':');
    if (colon) {
      *colon = '\0';
      strcpy(to[servers_num].ip, line);
      to[servers_num].port = atoi(colon + 1);
      servers_num++;
    }
  }
  fclose(file);

  pthread_t *threads = malloc(sizeof(pthread_t) * servers_num);
  struct ClientThreadArgs *args = malloc(sizeof(struct ClientThreadArgs) * servers_num);
  pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  uint64_t total_result = 1; 

  uint64_t total_numbers = k;
  uint64_t numbers_per_server = total_numbers / servers_num;
  uint64_t remainder = total_numbers % servers_num;
  uint64_t current_start = 1;

  for (unsigned int i = 0; i < servers_num; i++) { // Исправлено int на unsigned int
    args[i].server = to[i];
    args[i].begin = current_start;
    
    uint64_t count = numbers_per_server + ((uint64_t)i < remainder ? 1 : 0); // Приведение типов
    args[i].end = current_start + count - 1;
    
    if (args[i].begin > args[i].end) {
        args[i].begin = 1; args[i].end = 0;
    }
    
    current_start = args[i].end + 1;
    args[i].mod = mod;
    args[i].total_result = &total_result;
    args[i].mutex = &mutex;

    if (pthread_create(&threads[i], NULL, ConnectToServer, (void *)&args[i]) != 0) return 1;
  }

  for (unsigned int i = 0; i < servers_num; i++) { // Исправлено int на unsigned int
    pthread_join(threads[i], NULL);
  }

  printf("answer: %llu\n", (unsigned long long)total_result);

  free(to);
  free(threads);
  free(args);
  pthread_mutex_destroy(&mutex);
  return 0;
}