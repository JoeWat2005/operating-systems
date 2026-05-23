#include <stdio.h>

int main(void)
{    
    unsigned int size = 100;

    printf("Enter a size: ");
    scanf("%d", &size);
    printf("Sure, making an array with %d elements...\n", size);
    char array[size];
    printf("Last element is %02x\n", array[size-1]);
    return 0;
}