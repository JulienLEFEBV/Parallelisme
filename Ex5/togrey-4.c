
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <omp.h>
#define AFFICHAGE_BRUTE

typedef struct color_pixel_struct {
    unsigned char r,g,b;
} color_pixel_type;

typedef struct color_image_struct
{
  int width, height;
  color_pixel_type * pixels;
} color_image_type;

typedef struct grey_image_struct
{
  int width, height;
  unsigned char * pixels;
} grey_image_type;


/**********************************************************************/

color_image_type * loadColorImage(char *filename){
  int i, width,height,max_value;
  char format[8];
  color_image_type * image;
  FILE * f = fopen(filename,"r");
  if (!f){
    fprintf(stderr,"Cannot open file %s...\n",filename);
    exit(-1);
  }
  fscanf(f,"%s\n",format);
  assert( (format[0]=='P' && format[1]=='3'));  // check P3 format
  while(fgetc(f)=='#') // commentaire
    {
      while(fgetc(f) != '\n'); // aller jusqu'a la fin de la ligne
    }
  fseek( f, -1, SEEK_CUR);
  fscanf(f,"%d %d\n", &width, &height);
  fscanf(f,"%d\n", &max_value);
  image = malloc(sizeof(color_image_type));
  assert(image != NULL);
  image->width = width;
  image->height = height;
  image->pixels = malloc(width*height*sizeof(color_pixel_type));
  assert(image->pixels != NULL);

  for(i=0 ; i<width*height ; i++){
      int r,g,b;
      fscanf(f,"%d %d %d", &r, &g, &b);
      image->pixels[i].r = (unsigned char) r;
      image->pixels[i].g = (unsigned char) g;
      image->pixels[i].b = (unsigned char) b;
    }
  fclose(f);
  return image;
}

/**********************************************************************/

grey_image_type * createGreyImage(int width, int height){
  grey_image_type * image = malloc(sizeof(grey_image_type));
  assert(image != NULL);
  image->width = width;
  image->height = height;
  image->pixels = malloc(width*height*sizeof(unsigned char));
  assert(image->pixels != NULL);
  return(image);
}

/**********************************************************************/

void saveGreyImage(char * filename, grey_image_type *image){
  int i;
  FILE * f = fopen(filename,"w");
  if (!f){
    fprintf(stderr,"Cannot open file %s...\n",filename);
    exit(-1);
  }
  fprintf(f,"P2\n%d %d\n255\n",image->width,image->height);
  for(i=0 ; i<image->width*image->height ; i++){
    fprintf(f,"%d\n",image->pixels[i]);
  }
  fclose(f);
}

/**********************************************************************/

void saveColorImage(char * filename, color_image_type *image){
  int i;
  FILE * f = fopen(filename,"w");
  if (!f){
    fprintf(stderr,"Cannot open file %s...\n",filename);
    exit(-1);
  }
  fprintf(f,"P3\n%d %d\n255\n",image->width,image->height);
  for(i=0 ; i<image->width*image->height ; i++){
    fprintf(f,"%d\n%d\n%d\n",image->pixels[i].r, image->pixels[i].g, image->pixels[i].b);
  }
  fclose(f);
}

/**********************************************************************/

void colorToGrey(color_image_type *col_img, grey_image_type *grey_img){
  #pragma omp for
    for (int i=0; i < col_img->height ; i++)
      for (int j=0; j < col_img->width ; j++){
        int index = i * col_img->width + j;
        color_pixel_type *pix = &(col_img->pixels[index]);
        grey_img->pixels[index] = (299*pix->r + 587*pix->g + 114*pix->b)/1000;
      }
}

/**********************************************************************/

void increaseContrast(grey_image_type *img, int *H, int *C){
  
  #pragma omp for
  for (int i=0; i < img->height ; i++)
      for (int j=0; j < img->width ; j++){
        int index = i * img->width + j;
        #pragma omp atomic
        H[img->pixels[index]] ++;
      }
  
  #ifdef AFFICHAGE_HISTOGRAMES
  #pragma omp single
  {
  printf("Histograme : ");
  for(int i=0;i<256;i++){
    printf("%d ",H[i]);
  }
  printf("\n");
  }
  #endif

  #pragma omp single
  {
    C[0]=H[0];
    for(int i=1;i<256;i++){
      C[i]=C[i-1]+H[i];
    }
  }

  #ifdef AFFICHAGE_HISTOGRAMES
  #pragma omp single
  {
  printf("Histograme Cumulé : ");
  for(int i=0;i<256;i++){
    printf("%d ",C[i]);
  }
  printf("\n");
  }
  #endif

  int S=img->height*img->width;
  #pragma omp for
  for (int i=0; i < img->height ; i++)
      for (int j=0; j < img->width ; j++){
        int index = i * img->width + j;
        img->pixels[index] = 255* C[img->pixels[index]]/S;
      }
}

/**********************************************************************/
int main(int argc, char ** argv){
  color_image_type * col_img;
  grey_image_type * grey_img;
  int nb_threads=8;

  if (argc > 4 || argc<3){
    printf("Usage: togrey <input image> <output image> [optional nb_threads]\n");
    exit(-1);
  }
  if(argc==4){
    nb_threads=atoi(argv[3]);
  }
  char *input_file = argv[1];
  char *output_file = argv[2];

  col_img = loadColorImage(input_file);
  grey_img = createGreyImage(col_img->width, col_img->height);

  int H[256] = {0};
  int C[256] = {0};


  double debut = omp_get_wtime();

  #pragma omp parallel shared(H,C) num_threads(nb_threads)
  {
    colorToGrey(col_img, grey_img);

    increaseContrast(grey_img,H,C);
  }

  double fin = omp_get_wtime();

   #ifndef AFFICHAGE_BRUTE
  printf("Temps : %f s \n",fin-debut);
  #endif
  #ifdef AFFICHAGE_BRUTE
  printf("%f\n",fin-debut);
  #endif

  saveGreyImage(output_file, grey_img);
}
