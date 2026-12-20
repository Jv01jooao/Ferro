#include <stdio.h>
#include <string.h>
int main() {
    double d = 1.5;
    unsigned long long bits;
    memcpy(&bits, &d, 8);
    printf("bits of 1.5: %llu (0x%llx)\n", bits, bits);
    printf("sizeof double: %d\n", (int)sizeof(double));
    return 0;
}