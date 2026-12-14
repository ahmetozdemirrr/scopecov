#include <stdio.h>
static int classify(int x, int y) {
    if (x > 0 && y > 0)
        return 1;
    else if (x < 0)
        return -1;
    return 0;
}
int unused(int v) { return v * 2; }
int main(int argc, char **argv) {
    (void)argv;
    printf("%d\n", classify(argc, 1));
    return 0;
}
