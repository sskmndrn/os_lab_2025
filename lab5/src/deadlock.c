#include <stdio.h>
#include <pthread.h>
#include <unistd.h> 

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

void* thread1_func(void* arg) {
    printf("[Поток 1] Захватил mutex1\n");
    pthread_mutex_lock(&mutex1);
    
    //пауза, чтобы дать второму потоку захватить mutex2
    sleep(1); 
    
    printf("[Поток 1] Пытается захватить mutex2...\n");
    pthread_mutex_lock(&mutex2);
    
    printf("[Поток 1] Успех! Захватил оба мьютекса.\n");
    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);
    
    return NULL;
}

void* thread2_func(void* arg) {
    printf("[Поток 2] Захватил mutex2\n");
    pthread_mutex_lock(&mutex2);
    
    sleep(1); 
    
    printf("[Поток 2] Пытается захватить mutex1...\n");
    pthread_mutex_lock(&mutex1); 
    
    printf("[Поток 2] Успех! Захватил оба мьютекса.\n");
    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);
    
    return NULL;
}

int main() {
    pthread_t t1, t2;
    
    printf("Запуск программы...\n");
    
    pthread_create(&t1, NULL, thread1_func, NULL);
    pthread_create(&t2, NULL, thread2_func, NULL);
    
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    printf("Программа завершена\n");
    return 0;
}