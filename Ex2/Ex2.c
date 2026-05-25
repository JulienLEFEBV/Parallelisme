#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <assert.h>
#define SIZE 40000
#define NB_THREADS 8

int main(int argc, char **argv)
{
    int nb_threads_exec = NB_THREADS;
    int methode = 4;
    if (argc > 1){
        int methode_voulu = atoi(argv[1]);
        if(methode_voulu<4 && methode_voulu>=0) methode = methode_voulu;
    }
    if (argc > 2)
        nb_threads_exec = atoi(argv[2]);

    int *mat = malloc(sizeof(int) * SIZE * SIZE);
    double start,stop,temps;
    int somme;

    /*----------Initialisation----------*/
    for (int i = 0; i < SIZE; i++)
    {
        for (int j = 0; j < SIZE; j++)
        {
            mat[i * SIZE + j] = 1;
        }
    }

    /*------------Sequentiel------------*/
    if (methode == 4 || methode == 0)
    {
        printf("Sequentiel : ");
        fflush(stdout);
        start = omp_get_wtime();
        somme = 0;
        for (int i = 0; i < SIZE; i++)
        {
            for (int j = 0; j < SIZE; j++)
            {
                somme += mat[i * SIZE + j];
            }
        }
        stop = omp_get_wtime();
        temps = stop - start;
        assert(somme == SIZE * SIZE);
        printf("%f s \n", temps);
    }

    /*--------Sommes partielles 1---------*/
    if (methode == 4 || methode == 1)
    {
        printf("Sommes partielles 1 : ");
        fflush(stdout);
        start = omp_get_wtime();
        somme = 0;
        int *sommes_loc = calloc(sizeof(int), nb_threads_exec);
        #pragma omp parallel num_threads(nb_threads_exec)
        {
            int thread_index = omp_get_thread_num();
            #pragma omp for
            for (int i = 0; i < SIZE; i++)
            {
                for (int j = 0; j < SIZE; j++)
                {
                    sommes_loc[thread_index] += mat[i * SIZE + j];
                }
            }
            #pragma omp single
            for (int i = 0; i < nb_threads_exec; i++)
            {
                somme += sommes_loc[i];
            }
        }
        stop = omp_get_wtime();
        temps = stop - start;
        assert(somme == SIZE * SIZE);
        printf("%f s \n", temps);
    }

    /*--------Sommes partielles 2---------*/
    if (methode == 4 || methode == 2)
    {
        printf("Sommes partielles 2 : ");
        fflush(stdout);
        start = omp_get_wtime();
        somme = 0;
        #pragma omp parallel num_threads(nb_threads_exec)
        {
            int somme_loc = 0;
            #pragma omp for
            for (int i = 0; i < SIZE; i++)
            {
                for (int j = 0; j < SIZE; j++)
                {
                    somme_loc += mat[i * SIZE + j];
                }
            }
            #pragma omp atomic
            somme += somme_loc;
        }
        stop = omp_get_wtime();
        temps = stop - start;
        assert(somme == SIZE * SIZE);
        printf("%f s \n", temps);
    }

    /*-----------Reduction------------*/
    if (methode == 4 || methode == 3)
    {
        printf("Reduction : ");
        fflush(stdout);
        start = omp_get_wtime();
        somme = 0;
        #pragma omp parallel num_threads(nb_threads_exec) reduction(+ : somme)
        {
            #pragma omp for
            for (int i = 0; i < SIZE; i++)
            {
                for (int j = 0; j < SIZE; j++)
                {
                    somme += mat[i * SIZE + j];
                }
            }
        }
        stop = omp_get_wtime();
        temps = stop - start;
        assert(somme == SIZE * SIZE);
        printf("%f s \n", temps);
    }
    free(mat);
}

