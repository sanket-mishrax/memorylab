#include <stdio.h>

int main() {
    int arr[10];
    arr[2000] = 5; // Accessing memory far outside designated segment
    return 0;
}
