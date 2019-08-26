#include <stdint.h>
#include <stdio.h>
#include "bigd.h"

void main()
{
   static int i;
   int j;
   for(j = 0; j< 10;j++)
   {
      printf("%d and %d\r\n",j,i);
   }



	  BIGD sig, PublicKey, moduleSize, result, temp, tempMath;
	  /* Create new BIGD objects */
	  sig = bdNew();
	  PublicKey = bdNew();
	  tempMath = bdNew();
	  moduleSize = bdNew();
	  result  = bdNew();

	  bdConvFromHex(tempMath, "2");
	  bdPower(moduleSize,tempMath,1023);

	  bdConvFromHex(moduleSize, "00cbfb45e6b09f1af40df60ddc865b6f98a1fd724678b583bfb5ae8539627bffdcd930d7c3f996f75e15172a017f143101ecd28fc629b800e24f0a83665d77c0a3");

	  /* Signature */
	  bdConvFromHex(sig, "9139be98f16cf53d22da63cb559bb06a93338da6a344e28a4285c2da33facb7080d26e7a09483779a016eebc207602fc3f90492c2f2fb8143f0fe30fd855593d");	
  /* Public key */

	  bdConvFromHex(PublicKey, "d94d889e88853dd89769a18015a0a2e6bf82bf356fe14f251fb4f5e2df0d9f9a94a68a30c428b39e3362fb3779a497eceaea37100f264d7fb9fb1a97fbf621133de55fdcb9b1ad0d7a31b379216d79252f5c527b9bc63d83d4ecf4d1d45cbf843e8474babc655e9bb6799cba77a47eafa838296474afc24beb9c825b73ebf549");


	  bdModSquare(tempMath, sig, moduleSize);
int tC=1;
	  printf("%d \r\n",tC);
	  for(int i = 0; i < 14;i++)
	  {
		  bdModSquare(result, tempMath, moduleSize);
		
	  bdPrintHex("0x", result, "\n");
		temp = tempMath;
		tempMath = result;
		result = temp;
		  //bdModSquare(tempMath, result, moduleSize);
		  //bdSquare_s(result, tempMath);
		tC++;
	  printf("%d \r\n",tC);
		  //bdModulo_s(tempMath,result,moduleSize);
	  }
	  bdModMult(result,tempMath,sig,moduleSize);

	  /* Display the result in hex and decimal */
	  bdPrintHex("0x", result, "\n");

	  /* Free all objects we made */
	  bdFree(&sig);
	  bdFree(&PublicKey);
	  bdFree(&tempMath);
	  bdFree(&moduleSize);
	  bdFree(&result);

}
