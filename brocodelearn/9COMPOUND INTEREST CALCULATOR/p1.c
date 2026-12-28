#include <stdio.h>
#include <math.h>

int main() {

    // COMPOUND INTEREST CALCULATOR

    double principal = 0.0;
    double rate = 0.0;
    int years = 0;
    int timeCompunded = 0;
    double total = 0.0;

    printf("Compound Interest Calculator\n");

    printf("Enter the principal (P): ");
    scanf("%lf", &principal);

    printf("Enter the interest rate (r): ");
    scanf("%lf", &rate);
    rate = rate / 100;

    printf("Enter the number of years (t): ");
    scanf("%d", &years);

    printf("Enter number of time compounded per year (n): ");
    scanf("%d", &timeCompunded);

    total = principal * pow(1 + rate / timeCompunded, timeCompunded * years);

    printf("After %d years, the total will be $%.2lf", years, total);

    return 0;

}