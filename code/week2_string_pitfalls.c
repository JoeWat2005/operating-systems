#include <stdio.h>
#include <string.h>

void pitfall_1()
{
	char src[] = "Hello, World";
	char dst[10]; // made a typo here
	
	strncpy(dst, src, 100);
	
	printf("Dst = %s\n", dst);
	
}

void pitfall_2()
{
	char src[] = "Hello, World";
	char dst[12]; 
	printf("len(src) = %ld, len(dst) = %ld\n", 
		strlen(src), sizeof(dst));
	strncpy(dst, src, sizeof(dst));
	printf("Dst = %s\n", dst);
}


int main(void)
{
	pitfall_2();
	
	return 0;
}