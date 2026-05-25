/*
LEFEBVRE Julien
22305585
Exercice 4
*/


#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <assert.h>
#define MAX_NUM_OBJ 100
#define AFFICHAGE_BRUTE


int num_obj = 0;
int capacity;
int weight[MAX_NUM_OBJ];
int utility[MAX_NUM_OBJ];

void read_problem(char *filename){
  char line[256];

  FILE *problem = fopen(filename,"r");
  if (problem == NULL){
    fprintf(stderr,"File %s not found.\n",filename);
    exit(-1);
  }

  while (fgets(line, 256, problem) != NULL){
    switch(line[0]){
    case 'c': // capacity
      if (sscanf(&(line[2]),"%d\n", &capacity) != 1){
	fprintf(stderr,"Error in file format in line:\n");
	fprintf(stderr, "%s", line);
	exit(-1);
      }
      break;

    case 'o': // graph size
      if (num_obj >= MAX_NUM_OBJ){
	fprintf(stderr,"Too many objects (%d): limit is %d\n", num_obj, MAX_NUM_OBJ);
	exit(-1);
      }
      if (sscanf(&(line[2]),"%d %d\n", &(weight[num_obj]), &(utility[num_obj])) != 2){
	fprintf(stderr,"Error in file format in line:\n");
	fprintf(stderr, "%s", line);
	exit(-1);
      }
      else
	num_obj++;
      break;

    default:
      break;
    }
  }
  if (num_obj == 0){
    fprintf(stderr,"Could not find any object in the problem file. Exiting.");
    exit(-1);
  }

}

int case_matrice(int i, int j){
    return i*(capacity+1)+j;
}

int main(int argc, char **argv){
    int nb_threads = 8;

    if(argc>3 && argc<2){
        fprintf(stderr,"Erreur nombre d'arguments attendus : 1 ou 2\n");
        return 1;
    }

    if(argc==3){
        nb_threads=atoi(argv[2]);
    }

    //--------------------Initialisations-----------------------
    read_problem(argv[1]);

    float debut = omp_get_wtime();

    int *S = malloc(sizeof(int) * num_obj * (capacity+1));

    //-------------Construction de la matrice-------------------
    #pragma omp parallel num_threads(nb_threads)
    {
    for(int i=0; i<num_obj; i++){
        #pragma omp for
        for(int j=0; j<capacity+1; j++){
            if(i==0){
                if(weight[i]<=j) S[case_matrice(i,j)]=utility[i];
                else S[case_matrice(i,j)]=0;
            }
            else{
                S[case_matrice(i,j)]=S[case_matrice(i-1,j)];
                if(j-weight[i]>=0){
                    int nouv_utilite = S[case_matrice(i-1,j-weight[i])]+utility[i];
                    if(nouv_utilite>S[case_matrice(i,j)]){
                        S[case_matrice(i,j)]=nouv_utilite;
                    }
                }
            }
        }
    }
    }

    //--------------Affichage de la matrice---------------------

    #ifdef AFFICHAGE_MAT
    for(int i=0; i<num_obj; i++){
        for(int j=0; j<capacity+1; j++){
            printf("%d ",S[case_matrice(i,j)]);
        }
        printf("\n");
    }
    #endif

    //---------------Resolution du problème---------------------

    int * E = calloc(num_obj,sizeof(int));
    int i=num_obj-1;
    int j=capacity;

    while(i!=0){
        if(S[case_matrice(i,j)]==S[case_matrice(i-1, j)]) i--;
        else if(S[case_matrice(i,j)]==S[case_matrice(i-1, j-weight[i])]+utility[i]){
            E[i]=1;
            j-=weight[i];
            i--;
        }
    }
    if(S[case_matrice(i, j)]!=0) E[i]=1;

    //-------------Affichage des objets pris------------------

    #ifdef AFFICHAGE_RES
    for(int i=0;i<num_obj;i++){
        if(E[i]==1) printf("%d ",i);
    }
    printf("\n");
    #endif

    float fin=omp_get_wtime();

    #ifndef AFFICHAGE_BRUTE
    printf("Temps : %f s \n",fin-debut);
    #endif
    #ifdef AFFICHAGE_BRUTE
    printf("%f\n",fin-debut);
    #endif

    free(S);
    free(E);

    return 0;
}