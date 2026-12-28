#include <stdio.h>
#include <stdbool.h>

int main() {
   bool isOnline = true;
   bool isStudent = false;
   bool forSale = false;

   if(forSale) {
    printf("That item is for sale");
   }
   else{
    printf("That item is NOT for sale");
   }
    return 0;
}