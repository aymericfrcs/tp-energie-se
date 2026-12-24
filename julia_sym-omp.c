#include <stdio.h>
#include <string.h> //pour memcpy
#include <omp.h>

#define TAILLE 10000
#define ITERATIONMAX 1000

// Notes version symétriques:
//  - Non parfait: un pixel n'est pas exactement le même que l'image de référence
//                 (vérifié avec cmp) (mais j'ai ni le temps ni l'énergie de faire un truc parfait)
//  - hypothèses: on suppose que TAILLE %2 = 0, 
//                et que la fenêtre (xmin:xmax, ymin:ymax) est -1 à 1




static const double xmin = -1, xmax = 1;
static const double ymin = -1, ymax = 1;
static const double a = -0.8, b = 0.156;


void traitement_pixel(int line, int col, unsigned char pixels[TAILLE][TAILLE][3]) {
  int i = 1;
  double x = xmin + col * (xmax - xmin) / TAILLE;
  double y = ymax - line * (ymax - ymin) / TAILLE;

  double x2 = x * x;
  double y2 = y * y;

  while (i <= ITERATIONMAX && (x2 + y2) <= 4) {
    double nx = x2 - y2 + a; //Re(Zn)
    double ny = 2 * x * y + b; //Im(Zn)
    x = nx;
    y = ny;

    x2 = x * x;
    y2 = y * y;

    i++;
  }
  if (i > ITERATIONMAX && (x2 + y2) <= 4) {
  //si distance au carré plus grande que 4 alors on est sur que ca diverge
    pixels[line][col][0] = 0;
    pixels[line][col][1] = 0;
    pixels[line][col][2] = 0;
  } else {
    pixels[line][col][0] = (4 * i) % 256;
    pixels[line][col][1] = (2 * i) % 256;
    pixels[line][col][2] = (6 * i) % 256;
  }
  //printf("[DEBUG]\t line: %d \t col: %d\n", line, col);
}

int main(void) {

  static unsigned char pixels[TAILLE][TAILLE][3]; /* initialisé à 0 */

  #pragma omp parallel for schedule(dynamic, 4)
  for (int line = 0; line <= TAILLE /2; line++) {
    for (int col = 0; col < TAILLE; col++) {
    
      traitement_pixel(line, col, pixels);
    }
  }

  #pragma omp barrier

  #pragma omp parallel for schedule(static)
  for (int line = TAILLE / 2 + 1; line < TAILLE; line++) {
    traitement_pixel(line, 0, pixels);

    for (int col = 1; col < TAILLE; col++) {
      memcpy(pixels[line][col], pixels[TAILLE - line][TAILLE - col], 3);
    }
  }

  //format ppm: plus rapide car pas de compression, mais fichier (très (très)) lourd du coup
  FILE *f = fopen("julia.ppm", "wb");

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
