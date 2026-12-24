#include <stdio.h>

#define TAILLE 10000
#define ITERATIONMAX 1000

int main(void)
{
    const double xmin = -1, xmax = 1;
    const double ymin = -1, ymax = 1;
    const double a = -0.8, b = 0.156;

    static unsigned char pixels[TAILLE][TAILLE][3]; /* initialisé à 0 */

    for (int line = 0; line < TAILLE; line++) {
        for (int col = 0; col < TAILLE; col++) {
            int i = 1;
            double x = xmin + col * (xmax - xmin) / TAILLE;
            double y = ymax - line * (ymax - ymin) / TAILLE;

            while (i <= ITERATIONMAX && (x * x + y * y) <= 4) {
                double nx = x * x - y * y + a;
                double ny = 2 * x * y + b;
                x = nx;
                y = ny;
                i++;

                /* [col][line] : transposition conservée depuis le Python */
                if (i > ITERATIONMAX && (x * x + y * y) <= 4) {
                    pixels[col][line][0] = 0;
                    pixels[col][line][1] = 0;
                    pixels[col][line][2] = 0;
                } else {
                    pixels[col][line][0] = (4 * i) % 256;
                    pixels[col][line][1] = (2 * i) % 256;
                    pixels[col][line][2] = (6 * i) % 256;
                }
            }
        }
    }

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
