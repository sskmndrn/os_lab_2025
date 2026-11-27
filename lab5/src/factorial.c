#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

long long result = 1;      
long long mod_val;         
pthread_mutex_t mutex;     

typedef struct {
    int start;
    int end;
} ThreadArgs;

void* calculate_part(void* arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    long long local_result = 1;

    for (int i = args->start; i <= args->end; i++) {
        local_result = (local_result * i) % mod_val;
    }

    pthread_mutex_lock(&mutex);
    result = (result * local_result) % mod_val;
    pthread_mutex_unlock(&mutex);

    free(args); 
    return NULL;
}

int main(int argc, char *argv[]) {
    int k = 0, pnum = 0;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            k = atoi(argv[++i]);
        } else if (strncmp(argv[i], "--pnum=", 7) == 0) {
            pnum = atoi(argv[i] + 7);
        } else if (strncmp(argv[i], "--mod=", 6) == 0) {
            mod_val = atoll(argv[i] + 6);
        }
    }

    if (k <= 0 || pnum <= 0 || mod_val <= 0) {
        printf("Использование: %s -k <число> --pnum=<кол-во потоков> --mod=<модуль>\n", argv[0]);
        printf("Пример: %s -k 10 --pnum=4 --mod=10\n", argv[0]);
        return 1;
    }

    pthread_mutex_init(&mutex, NULL);

    pthread_t *threads = malloc(pnum * sizeof(pthread_t));
    int numbers_per_thread = k / pnum;
    int remainder = k % pnum; 
    int current_start = 1;

    for (int i = 0; i < pnum; i++) {
        ThreadArgs *args = malloc(sizeof(ThreadArgs));
        args->start = current_start;
        
        // Вычисляем конец диапазона для текущего потока
        int count = numbers_per_thread + (i < remainder ? 1 : 0);
        args->end = args->start + count - 1;
        
        // Если потоков больше, чем чисел, диапазон может стать некорректным
        if (args->start > args->end) {
            args->start = 1; args->end = 0; // Поток ничего не сделает
        }

        current_start = args->end + 1;

        if (pthread_create(&threads[i], NULL, calculate_part, (void*)args) != 0) {
            perror("Ошибка создания потока");
            exit(1);
        }
    }

    for (int i = 0; i < pnum; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Результат: %d! по модулю %lld = %lld\n", k, mod_val, result);

    pthread_mutex_destroy(&mutex);
    free(threads);

    return 0;
}