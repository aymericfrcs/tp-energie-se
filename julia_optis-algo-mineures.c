#include <stdio.h>

#define TAILLE 10000
#define ITERATIONMAX 1000

// tester avec -0.135, 1.022

int main(void) {
  const double xmin = -1, xmax = 1;
  const double ymin = -1, ymax = 1;

  const double a = -0.8, b = 0.156;
  //originales:
  //const double a = -0.8, b = 0.156;

  static unsigned char pixels[TAILLE][TAILLE][3]; /* initialisé à 0 */

  for (int line = 0; line < TAILLE; line++) {
    for (int col = 0; col < TAILLE; col++) {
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
