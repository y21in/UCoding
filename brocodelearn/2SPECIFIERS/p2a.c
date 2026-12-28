#include <stdio.h>

int main() {
    // Format specifier = Special tokens that begin with a % symbol, followed by a character that specifies the data type and optional modifiers (width, precision, flags). They control how data is displayed or interpreted.
    //

    // width

    int num1 = 1;
    int num2 = 10;
    int num3 = -100;

    printf("%+d\n", num1); //
    printf("%+d\n", num2); // 
    printf("%+d\n", num3); // 
    return 0;
}