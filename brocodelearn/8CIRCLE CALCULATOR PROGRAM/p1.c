#include <stdio.h>
#include <math.h>

int main() {

    double radius = 0.0;
    double area = 0.0;
    double around = 0.0;
    double surfaceArea = 0.0;
    double volume = 0.0;
    const double PI = 3.14;

    printf("Enter the radius: ");
    scanf("%lf", &radius);

    area = PI * pow(radius, 2); // area lingkaran
    around = 2 * PI * radius; // keliling lingkaran
    surfaceArea = 4 * PI * pow(radius, 2); // luas permukaan bola
    volume = (4.0 / 3.0) * PI * pow(radius, 3); // volume bola

    printf("Area of circle: %.2lf\n", area);
    printf("Around of circle: %.2lf\n", around);
    printf("Surface Area: %.2lf\n", surfaceArea);
    printf("Volume: %.2lf\n", volume);

    return 0;
}