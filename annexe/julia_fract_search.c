#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stddef.h>
#include <string.h>

#define TAILLE 2000
#define ITERATIONMAX 1000

// tester avec -0.135, 1.022


int map_color_g03(int i) {
    if (i <= 1) return 255;
    if (i >= 1000) return 0;

    int d = 1000 - i;
    return (int)(255.0 * pow((double)d / 999.0, 32) + 0.5);
}

int make_julia_filename(char *buf, size_t size, double a, double b) {
    int n = snprintf(buf, size, "julia %.6f %.6f.ppm", a, b);
    if (n < 0 || (size_t)n >= size) {
        return -1;
    }
    return 0;
}

int gen_fract(double a, double b) {
  const double xmin = -1, xmax = 1;
  const double ymin = -1, ymax = 1;

  //const double a = -0.75, b = 0.156;
  //originales:
  //const double a = -0.8, b = 0.156;

  static unsigned char pixels[TAILLE][TAILLE][3]; /* initialisé à 0 */

  for (int line = 0; line < TAILLE; line++) {
    for (int col = 0; col < TAILLE; col++) {
      int i = 1;
      double x = xmin + col * (xmax - xmin) / TAILLE;
      double y = ymax - line * (ymax - ymin) / TAILLE;

      int color = 255;

      while (i <= ITERATIONMAX && (x * x + y * y) <= 4) {
        double nx = x * x - y * y + a; //Re(Zn)
        double ny = 2 * x * y + b; //Im(Zn)
        x = nx;
        y = ny;
        i++;

        if (i > ITERATIONMAX && (x * x + y * y) <= 4) {
        //si distance au carré plus grande que 4 alors on est sur que ca diverge
          pixels[line][col][0] = 0;
          pixels[line][col][1] = 0;
          pixels[line][col][2] = 0;
        } else {
          color = map_color_g03(i);
          pixels[line][col][0] = color; 
          pixels[line][col][1] = color; 
          pixels[line][col][2] = color; 


          /*
          pixels[line][col][0] = (4 * i) % 256;
          pixels[line][col][1] = (2 * i) % 256;
          pixels[line][col][2] = (6 * i) % 256;
          */
        }
      }
      printf("[DEBUG]\t line: %d \t col: %d \t color: %d \n", line, col, color);
    }
  }

  char filename[128];
  make_julia_filename(filename, sizeof(filename), a, b);

  //format ppm: plus rapide car pas de compression, mais fichier (très (très)) lourd du coup
  FILE *f = fopen(filename, "wb");

  if (!f) {
    perror("fopen");
    return 1;
  }

  fprintf(f, "P6\n%d %d\n255\n", TAILLE, TAILLE);
  size_t n = fwrite(pixels, 1, sizeof pixels, f);

  if (fclose(f) != 0 || n != sizeof pixels) {
    perror("julia.ppm");
    return 1;
  }

  return 0;
}

double randfrom(double min, double max) 
{
    double range = (max - min); 
    double div = RAND_MAX / range;
    return min + (rand() / div);
}

int main() {
  srand( time( NULL ) );

  for (int j = 0; j < 100; j++) {
    double a = randfrom(-2.0, 2.0);
    double b = randfrom(-2.0, 2.0);
    printf("a = %f \t b = %f \n", a, b);

    gen_fract(a,b);
  }
  return 0;
}
