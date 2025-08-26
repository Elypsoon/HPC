#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define BUFFER_SIZE     10      // Tamaño del búfer circular
#define TOTAL_ITEMS     20      // Ítems a producir
#define NUM_CONSUMIDORES 2      // Número de consumidores
#define END_INDICATOR   -1      // Señal para terminar consumidores

// Búfer circular y estado
int buffer[BUFFER_SIZE];
int in_idx  = 0;                // Índice de inserción
int out_idx = 0;                // Índice de extracción

// Sincronización
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // Protege sección crítica
sem_t sem_vacios;  // Cuenta espacios disponibles en el búfer
sem_t sem_llenos;  // Cuenta elementos presentes en el búfer


// Vendedor (productor)
void* vendedor(void* arg) {
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)pthread_self();

    for (int i = 1; i <= TOTAL_ITEMS; ++i) {
        // Produce un valor aleatorio
        int item = (int)(rand_r(&seed) % 1000);  // 0..999

        // Espera por un espacio vacío
        sem_wait(&sem_vacios);

        // Sección crítica: insertar
        pthread_mutex_lock(&mutex);
        buffer[in_idx] = item;
        int pos = in_idx;
        in_idx = (in_idx + 1) % BUFFER_SIZE;
        printf("[Vendedor] Inserta %4d en buffer[%2d]  (in=%2d, out=%2d)\n", item, pos, in_idx, out_idx);
        fflush(stdout);
        pthread_mutex_unlock(&mutex);

        // Señala que hay un elemento disponible
        sem_post(&sem_llenos);

        // Simular tiempo de producción
        usleep(30000); // 30 ms
    }

    // Insertar una señal de fin (una por consumidor) para terminar
    for (int k = 0; k < NUM_CONSUMIDORES; ++k) {
        sem_wait(&sem_vacios);
        pthread_mutex_lock(&mutex);
        buffer[in_idx] = END_INDICATOR;
        int pos = in_idx;
        in_idx = (in_idx + 1) % BUFFER_SIZE;
        printf("[Vendedor] Inserta señal de fin en buffer[%2d]\n", pos);
        fflush(stdout);
        pthread_mutex_unlock(&mutex);
        sem_post(&sem_llenos);
    }

    printf("[Vendedor] Producción finalizada.\n");
    fflush(stdout);
    return NULL;
}

// Consumidor
void* consumidor(void* arg) {
    int id = *(int*)arg;

    while (1) {
        // Espera a que haya elementos
        sem_wait(&sem_llenos);

        // Sección crítica: extraer
        pthread_mutex_lock(&mutex);
        int item = buffer[out_idx];
        int pos  = out_idx;
        out_idx = (out_idx + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);

        // Señala que hay un espacio libre
        sem_post(&sem_vacios);

        if (item == END_INDICATOR) {
            printf("  [Consumidor %d] Recibió señal de fin en buffer[%2d]. Termina.\n", id, pos);
            fflush(stdout);
            break;
        }

        // Procesar elemento
        printf("  [Consumidor %d] Extrae %4d de buffer[%2d] (in=%2d, out=%2d)\n", id, item, pos, in_idx, out_idx);
        fflush(stdout);

        // Simular tiempo de consumo
        usleep(50000); // 50 ms
    }

    return NULL;
}

int main(void) {
    pthread_t th_vendedor;
    pthread_t th_consumidores[NUM_CONSUMIDORES];
    int ids[NUM_CONSUMIDORES];

    // Inicializar semáforos
    // Al inicio, el búfer está vacío: hay BUFFER_SIZE espacios vacíos y 0 llenos.
    if (sem_init(&sem_vacios, 0, BUFFER_SIZE) != 0) {
        perror("sem_init(sem_vacios)");
        return 1;
    }
    if (sem_init(&sem_llenos, 0, 0) != 0) {
        perror("sem_init(sem_llenos)");
        return 1;
    }

    // Crear hilos
    if (pthread_create(&th_vendedor, NULL, vendedor, NULL) != 0) {
        perror("pthread_create vendedor");
        return 1;
    }

    for (int i = 0; i < NUM_CONSUMIDORES; ++i) {
        ids[i] = i + 1;
        if (pthread_create(&th_consumidores[i], NULL, consumidor, &ids[i]) != 0) {
            perror("pthread_create consumidor");
            return 1;
        }
    }

    // Esperar a que terminen
    pthread_join(th_vendedor, NULL);
    for (int i = 0; i < NUM_CONSUMIDORES; ++i) {
        pthread_join(th_consumidores[i], NULL);
    }

    // Liberar semáforos y mutex
    sem_destroy(&sem_vacios);
    sem_destroy(&sem_llenos);
    pthread_mutex_destroy(&mutex);

    printf("Programa finalizado correctamente.\n");
    return 0;
}
