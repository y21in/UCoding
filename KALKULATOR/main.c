#include <stdio.h>

int main() {
    double angka1, angka2, hasil;
    char lanjut;

    do {
        printf("\n===================================\n");
        printf("       KALKULATOR INTERAKTIF C     \n");
        printf("===================================\n");
        
        // Input angka pertama
        printf("Masukkan angka pertama : ");
        scanf("%lf", &angka1);

        // Input operator
        printf("Pilih operator (+, -, *, /): ");
        char op;
        scanf(" %c", &op);

        // Input angka kedua
        printf("Masukkan angka kedua   : ");
        scanf("%lf", &angka2);

        // Proses perhitungan
        switch (op) {
            case '+':
                hasil = angka1 + angka2;
                printf("-> Hasil: %.2lf + %.2lf = %.2lf\n", angka1, angka2, hasil);
                break;
            case '-':
                hasil = angka1 - angka2;
                printf("-> Hasil: %.2lf - %.2lf = %.2lf\n", angka1, angka2, hasil);
                break;
            case '*':
                hasil = angka1 * angka2;
                printf("-> Hasil: %.2lf * %.2lf = %.2lf\n", angka1, angka2, hasil);
                break;
            case '/':
                if (angka2 != 0) {
                    hasil = angka1 / angka2;
                    printf("-> Hasil: %.2lf / %.2lf = %.2lf\n", angka1, angka2, hasil);
                } else {
                    printf("-> Error: Pembagian dengan nol!\n");
                }
                break;
            default:
                printf("-> Error: Operator tidak valid!\n");
        }

        // Konfirmasi apakah ingin menghitung lagi
        printf("\nMau hitung lagi? (y/n): ");
        scanf(" %c", &lanjut);

    } while (lanjut == 'y' || lanjut == 'Y');

    printf("\nProgram selesai. Terima kasih!\n");
    return 0;
}