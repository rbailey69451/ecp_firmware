#include <stdint.h>
#include <stdio.h>
void main()
{
   static int i;
   int j;
   for(j = 0; j< 10;j++)
   {
      printf("%d and %d\r\n",j,i);
   }

}
