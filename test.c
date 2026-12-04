#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
	char *arg[] = {"123","abc"};

	printf("%s\n", arg[0]);
	printf("%s\n", *arg);
	printf("%s\n", *(arg+1));

	return 0;
}
