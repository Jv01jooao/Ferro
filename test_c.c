#include <stdio.h>
int main() {
    double d = 1.5;
    float f = 3.14f;
    printf("double: %f\n", d);
    printf("float: %f\n", (double)f);
    printf("direct: %f\n", 1.5);
    return 0;
}