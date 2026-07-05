#include <stdio.h>
#include <stdlib.h>

struct ab {
    int ***a;
    int ***b;
};

long long int p(struct ab s, int w, int x, int y, int z) {
    long long int t = 0;
    for (int h = 0; h < w; h++) {
        for (int k = 0; k < x; k++) {
            for (int j = 0; j < y; j++) {
                for (int i = 0; i < z; i++) {
                    s.a[i][j][k] += rand() % 3;
                }
            }
        }
        for (int k = 0; k < x; k++) {
            for (int j = 1; j < y; j++) {
                for (int i = 0; i < z; i++) {
                    s.b[i][j][k] = s.a[i][j][k] + s.a[i][j - 1][k];
                    t += s.b[i][j][k];
                }
            }
        }
    }
    return t;
}

int main( ) {
    srand(1234);
    int w = 50;
    int x = 100;
    int y = 200;
    int z = 300;
    struct ab s;

    s.a = malloc(sizeof(int *) * z);
    s.b = malloc(sizeof(int *) * z);
    for (int k = 0; k < z; k++) {
        s.a[k] = malloc(sizeof(int *) * y);
        s.b[k] = malloc(sizeof(int *) * y);
        for (int j = 0; j < y; j++) {
            s.a[k][j] = malloc(sizeof(int) * x);
            s.b[k][j] = malloc(sizeof(int) * x);
            for (int i = 0; i < x; i++) {
                s.a[k][j][i] = 0;
                s.b[k][j][i] = 0;
            }
        }
    }

    long long int t = p(s, w, x, y, z);
    printf("%lld\n", t);

    /* Note: baseline deliberately does not free memory;
       keep it faithful to the handout. */

    return 0;
}
