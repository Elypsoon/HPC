#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

//La estructura para pasar los datos a cada hilo. 
typedef struct 
{
    //Las matrices de entrada.
    int** matriz_1; 
    int** matriz_2;
    //La matriz resultado o de salida.
    int** matriz_3;
    //Fila actual de la primera matriz.
    int fila_m1;
    //Número de columnas y filas de la matriz 1 y 2, respectivamente.
    int cols_m1;
    //Columna actual de la matriz 2.
    int cols_m2;
} DatosHilo;

//Esta función es ejecutada por un hilo que calcula una sola celda de la matriz resultado. 
void* multiplicar_matrices(void* arg){
    DatosHilo* datos = (DatosHilo*)arg;
    int result = 0;
    //Se calcula el producto escalar de la fila de la matriz 1 y la columna de la matriz 2.
    for (int i = 0; i < datos->cols_m1; i++)
    {
        result += datos->matriz_1[datos->fila_m1][i]*datos->matriz_2[i][datos->cols_m2];
    }
    //Se guarda el resultado en la matriz 3.
    datos->matriz_3[datos->fila_m1][datos->cols_m2] = result;

    return NULL;
}

//Función que multiplica las dos matrices usando hilos (un hilo por cada celda).
void ejecutar_hilos(int N, int M, int Z, int** matriz_1, int** matriz_2){
    int num_hilos = N*Z; //Cada celda de la matriz 3 va a ser calculada por un hilo.
    clock_t start, end;
    double cpu_time_used;
    pthread_t hilos[num_hilos];
    DatosHilo datos[num_hilos];

    start = clock();
    //Reserva memoria para la matriz 3. 
    int** matriz_3 = malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++) {
        matriz_3[i] = malloc(Z * sizeof(int));
    }
    //Se crean los hilos.
    for (int i = 0; i < num_hilos; i++)
    {
        //Calcula la fila y columna correspondiente.
        int fila = i / Z; 
        int col = i % Z;
        //Se inicializan los datos que se pasarán al hilo en la estructura antes definida.
        datos[i].matriz_1 = matriz_1;
        datos[i].matriz_2 = matriz_2;
        datos[i].matriz_3 = matriz_3;
        datos[i].fila_m1 = fila;
        datos[i].cols_m1 = M;
        datos[i].cols_m2 = col;
        //Se crea el hilo.
        pthread_create(&hilos[i], NULL, multiplicar_matrices, &datos[i]);
        /*fila++;
        if (fila >= N)
        {
            fila = 0;
            col++;
        }*/
    }
    //Espera a la terminación de todos los hilos.
    for (int i = 0; i < num_hilos; i++)
    {
        pthread_join(hilos[i], NULL);
    }
    end = clock(); 
    cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;

    printf("\nTiempo de ejecucion con Hilos: %f segundos\n", cpu_time_used);
    printf("Matriz resultante:\n");
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < Z; j++)
        {
            printf("%d ", matriz_3[i][j]);
        }
        printf("\n");
    }
    //Libera memoria de la matriz resultado (3).
    for (int i = 0; i < N; i++) {
        free(matriz_3[i]);
    }
    free(matriz_3);
}

//Función que multiplica las matrices de manera secuencial usando bucles anidados.
void ejecutar_secuencial(int N, int M, int Z, int** matriz_1, int** matriz_2){
    clock_t start, end;
    double cpu_time_used;

    start = clock();
    //Reserva memoria para la matriz resultado (3).
    int** matriz_3 = malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++) {
        matriz_3[i] = calloc(Z, sizeof(int));
    }
    //Multiplica las matrices recorriendo las filas y columnas. 
    for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < Z; j++)
            {
                for (int k = 0; k < M; k++)
                {
                    matriz_3[i][j] += matriz_1[i][k] * matriz_2[k][j];
                }
                
            }
        }
    end = clock(); 
    cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;

    printf("\nTiempo de ejecucion - Secuencial: %f segundos\n", cpu_time_used);
    printf("Matriz resultante:\n");
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < Z; j++)
        {
            printf("%d ", matriz_3[i][j]);
        }
        printf("\n");
    }
    //Libera memoria de la matriz resultado (3).
    for (int i = 0; i < N; i++) {
        free(matriz_3[i]);
    }
    free(matriz_3);
}

int main(){
    int N, M, Y, Z;

    //Abre el archivo con las matrices.
    FILE* archivo = fopen("matrices.txt", "r");
    if (!archivo)
    {
        perror("¡No se pudo abrir el archivo!");
        return 1;
    }
    //Reserva memoria y lee la primera matriz.
    fscanf(archivo, "%d %d", &N, &M);
    int** matriz_1 = malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++)
    {
        matriz_1[i] = malloc(M * sizeof(int*));
        for (int j = 0; j < M; j++)
        {
            fscanf(archivo, "%d", &matriz_1[i][j]);
        }
        
    }
    //Reserva memoria y lee la segunda matriz. 
    fscanf(archivo, "%d %d", &Y, &Z);
    int** matriz_2 = malloc(Y * sizeof(int*));
    for (int i = 0; i < Y; i++)
    {
        matriz_2[i] = malloc(Z * sizeof(int*));
        for (int j = 0; j < Z; j++)
        {
            fscanf(archivo, "%d", &matriz_2[i][j]);
        }
        
    }
    fclose(archivo);
    //Verifica la dimensión de las matrices para ver si son compatibles para la multiplicación. 
    if (M == Y)
    {
        ejecutar_hilos(N, M, Z, matriz_1, matriz_2);
        ejecutar_secuencial(N, M, Z, matriz_1, matriz_2);
        
    } else{
        perror("¡Las matrices no son compatibles para la multiplicacion!");
        return 1;
    }
    //Libera memoria de ambas matrices.
    for (int i = 0; i < N; i++) {
        free(matriz_1[i]);
    }
    free(matriz_1);

    for (int i = 0; i < Y; i++) {
        free(matriz_2[i]);
    }
    free(matriz_2);
    
    return 0;
}