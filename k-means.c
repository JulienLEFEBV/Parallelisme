#include <stdio.h>
#include <stdlib.h>

typedef struct {
    float x,y,z;
    int cluster;
} Point;

typedef struct {
    Point centre_cluster;
    int nb_point;
    Point nouveau_centre;
} Cluster;

int taille = 0;

Point * lireFichier(char * filename){
    FILE * f = fopen(filename,"r");
    if(!f){
        fprintf(stderr, "Erreur dans l'ouverture du fichier %s\n", filename);
        exit(-1);
    }
    fscanf(f,"%d",&taille);
    Point * points = malloc(sizeof(Point)*taille);
    for(int i=0;i<taille;i++){
        fscanf(f,"%f %f %f",&(points[i].x),&(points[i].y),&(points[i].z));
        points[i].cluster=-1;
    }
    fclose(f);
    return points;
}

int dist_euclidienne_carree(Point p1, Point p2){
    return (p1.x-p2.x)*(p1.x-p2.x)+(p1.y-p2.y)*(p1.y-p2.y)+(p1.z-p2.z)*(p1.z-p2.z);
}

void ajouter_points(Point * p1, Point p2){
    p1->x+=p2.x;
    p1->y+=p2.y;
    p1->z+=p2.z;
}

Point nouveau_point(){
    Point p;
    p.x=0;
    p.y=0;
    p.z=0;
    p.cluster=-1;
    return p;
}

void div_point_scal(Point * p,float scal){
    p->x=p->x/scal;
    p->y=p->y/scal;
    p->z=p->z/scal;
}

int sont_egaux_points(Point p1, Point p2){
    return p1.x==p2.x && p1.y==p2.y && p1.z==p2.z;
}

int main(int argc, char * argv[]){
    if(argc!=3){
        fprintf(stderr, "Arguments : [nom_du_fichier] [k]\n");
        return 1;
    }
    Point * points = lireFichier(argv[1]);
    int k = atoi(argv[2]);
    Cluster * clusters = calloc(k,sizeof(Cluster));
    if(k>taille){
        k=taille;
    }
    for(int i=0;i<k;i++){
        points[i].cluster=i;
        clusters[i].centre_cluster=points[i];
    }
    int converge = 0;
    while(!converge){
        for(int i=0;i<taille;i++){
            int dist_min=dist_euclidienne_carree(clusters[0].centre_cluster,points[i]);
            points[i].cluster=0;
            for(int j=1;j<k;j++){
                int dist=dist_euclidienne_carree(clusters[j].centre_cluster,points[i]);
                if(dist<dist_min){
                    dist_min=dist;
                    points[i].cluster=j;
                }
            }
            clusters[points[i].cluster].nb_point++;
            ajouter_points(&(clusters[points[i].cluster].nouveau_centre),points[i]);

        }
        converge = 1;
        for(int i=0;i<k;i++){
            div_point_scal(&clusters[i].nouveau_centre,(float)clusters[i].nb_point);
            if(!sont_egaux_points(clusters[i].nouveau_centre,clusters[i].centre_cluster)){
                converge = 0;
            }
            clusters[i].centre_cluster=clusters[i].nouveau_centre;
            clusters[i].nouveau_centre=nouveau_point();
            clusters[i].nb_point=0;
        }
    }
    for(int i=0;i<k;i++){
        printf("%d : %f %f %f \n",i,clusters[i].centre_cluster.x,clusters[i].centre_cluster.y,clusters[i].centre_cluster.z);
    }
    free(clusters);
    free(points);
    return 0;
}