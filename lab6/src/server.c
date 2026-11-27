#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

#include "common.h" // <--- ПОДКЛЮЧАЕМ НАШУ БИБЛИОТЕКУ

struct FactorialArgs {
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
};

uint64_t Factorial(const struct FactorialArgs *args) {
  uint64_t ans = 1;
  for (uint64_t i = args->begin; i <= args->end; i++) {
    ans = MultModulo(ans, i, args->mod); // Используем функцию из библиотеки
  }
  return ans;
}

void *ThreadFactorial(void *args) {
  struct FactorialArgs *fargs = (struct FactorialArgs *)args;
  uint64_t result = Factorial(fargs);
  return (void *)(uintptr_t)result; 
}

int main(int argc, char **argv) {
  int tnum = -1;
  int port = -1;

  while (true) {
    static struct option options[] = {{"port", required_argument, 0, 0},
                                      {"tnum", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);
    if (c == -1) break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0: port = atoi(optarg); break;
      case 1: tnum = atoi(optarg); break;
      }
    } break;
    }
  }

  if (port == -1 || tnum == -1) return 1;

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) return 1;

  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons((uint16_t)port);
  server.sin_addr.s_addr = htonl(INADDR_ANY);

  int opt_val = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt_val, sizeof(opt_val));

  if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0) return 1;
  if (listen(server_fd, 128) < 0) return 1;

  printf("Server listening at %d\n", port);

  while (true) {
    struct sockaddr_in client;
    socklen_t client_len = sizeof(client);
    int client_fd = accept(server_fd, (struct sockaddr *)&client, &client_len);
    if (client_fd < 0) continue;

    while (true) {
      int buffer_size = sizeof(uint64_t) * 3; // Исправлено unsigned int на int
      char from_client[buffer_size];
      int read = recv(client_fd, from_client, buffer_size, 0);

      if (!read) break;
      if (read < 0) break;
      if (read < buffer_size) break;

      pthread_t threads[tnum];

      uint64_t begin = 0, end = 0, mod = 0;
      memcpy(&begin, from_client, sizeof(uint64_t));
      memcpy(&end, from_client + sizeof(uint64_t), sizeof(uint64_t));
      memcpy(&mod, from_client + 2 * sizeof(uint64_t), sizeof(uint64_t));

      fprintf(stdout, "Receive: %llu %llu %llu\n", (unsigned long long)begin, (unsigned long long)end, (unsigned long long)mod);

      struct FactorialArgs args[tnum];
      
      uint64_t total_numbers = end - begin + 1;
      uint64_t numbers_per_thread = total_numbers / tnum;
      uint64_t remainder = total_numbers % tnum;
      uint64_t current_start = begin;

      for (int i = 0; i < tnum; i++) { // Исправлено uint32_t на int
        args[i].begin = current_start;
        uint64_t count = numbers_per_thread + ((uint64_t)i < remainder ? 1 : 0);
        args[i].end = current_start + count - 1;
        
        if (args[i].begin > args[i].end) {
            args[i].begin = 1; args[i].end = 0; 
        }
        
        current_start = args[i].end + 1;
        args[i].mod = mod;

        if (pthread_create(&threads[i], NULL, ThreadFactorial, (void *)&args[i])) return 1;
      }

      uint64_t total = 1;
      for (int i = 0; i < tnum; i++) { // Исправлено uint32_t на int
        uint64_t result = 0;
        pthread_join(threads[i], (void **)&result);
        total = MultModulo(total, result, mod);
      }

      printf("Total: %llu\n", (unsigned long long)total);

      char buffer[sizeof(total)];
      memcpy(buffer, &total, sizeof(total));
      if (send(client_fd, buffer, sizeof(total), 0) < 0) break;
    }

    shutdown(client_fd, SHUT_RDWR);
    close(client_fd);
  }
  return 0;
}