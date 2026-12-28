#include <stdio.h>
#include <math.h>
#include <stdlib.h> // untuk abs

int main() {

    int x = 2;

    // x = sqrt(x); Akar kuadrat; contoh: sqrt(16) -> 4 [sqrt -> square root]

    // x = pow(x, 4); Pangkat(X^y); contoh: pow(2, 4) -> 16.0 [pow -> power]

    // x = round(x); Pembulatan ke bilangan bulat terdekat; contoh: round(2.5) -> 3.0

    // x = ceil(x); Pembulatan ke atas; contoh: ceil(2.1) -> 3.0

    // x = floor(x); Pembulatan ke bawah; contoh: floor(2.9) -> 2.0

    // x = abs(x); Nilai mutlak untuk 'int'; contoh: abs(-5) -> 5
    // x = fabs(x); Nilai mutlak bilangan desimal;

    // x = log(x); Logaritma natural (ln x, basis e); contoh: log(2.718) -> 1.0
    // untuk basis 10 -> log10(x)
    // untuk basis 2 -> log2(x)

    // x = sin(x); Sinus; contoh: sin(0) -> 0.0
    // x = cos(x); Kosinus; contoh: cos(0) -> 1.0
    // x = tan(x); Tangen; contoh: tan(0) -> 0.0
    // sin, cos, tan memakai satuan radian, bukan derajat. Untuk mengubah derajat ke radian: radian = derajat * M_PI / 180. Jadi sin(90) bukan 1, tapi sin(90 * M_PI / 180) baru hasilnya 1. 

    printf("%lf", x);



    return 0;
}