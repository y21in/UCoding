#include <stdio.h>

int main() {
    // Format specifier = Special tokens that begin with a % symbol, followed by a character that specifies the data type and optional modifiers (width, precision, flags). They control how data is displayed or interpreted.
    //

    // width

    int num1 = 1;
    int num2 = 10;
    int num3 = 100;

    printf("%3.d\n", num1); // printf("%-4d\n", num1); // printf("%04d\n", num1);
    printf("%3.d\n", num2); // printf("%-4d\n", num2); // printf("%04d\n", num2);
    printf("%3.d\n", num3); // printf("%-4d\n", num3); // printf("%04d\n", num3);
    return 0;
}