/*
 * test.c
 *
 *  Created on: Jun 24, 2019
 *      Author: levi danzer
 */

//This code assumes uint8_t, int32_t, unit32_t, uint64_t, bool, true, false, has been defined to match the compiler/CPU in an included header file
//this allows the code to be more portable across platforms, prevents confusion, and issues with overflows with large input numbers
#include <stdint.h>
#include <stdbool.h>

/* Function: isPalindrome
 * Input: 	uint32_t number
 * Return: 	bool
 * Notes: Function to check whether the given number is palindrome or not (in binary).
 * 		  Tested this with the input values 0xF906609F results True and 0xF100001F results False
 */
bool isPalindrome(uint32_t input) {
	uint32_t abs_input = 0;
	uint32_t reversed = 0;

	//lets consider 0 a Palindrome number - could expand this for all single digit numbers....
	if (0 == input) {
		return true;
	}

	//Find the absolute value - strip the negative sign, could use a compiler/CPU specific call for absolute value if optimization doesn't do the trick
	if (0 > input) {
		abs_input = 0 - input;
	} else {
		abs_input = input;
	}

	//Find the number of bits (in binary) in absolute value of input
	uint32_t num_of_bits = sizeof(abs_input) * 8;

    //Reverse the bits
	for (int i = 0; i < num_of_bits; i++)
    {
		if ((abs_input & (1 << i)))
			reversed |= 1 << ((num_of_bits - 1) - i);
	}

	if (reversed == input) {
		return true;
	} else {
		return false;
	}
}

//created to hold test cases
struct palindromTest
{
	int32_t numberToTest;
	bool isAPalindrom;
};

#define NUMBEROFTESTS 19
//test to be called to test
bool testPalindromePassed(void)
{
	//create tests
	struct palindromTest testCase[NUMBEROFTESTS];

	//test edge case
	testCase[0].numberToTest = 0;
	testCase[0].isAPalindrom = true;
	//palindromes of each digit length a few negatives as well
	testCase[1].numberToTest = 11;
	testCase[1].isAPalindrom = true;

	testCase[2].numberToTest = -202;
	testCase[2].isAPalindrom = true;

	testCase[3].numberToTest = -3003;
	testCase[3].isAPalindrom = true;

	testCase[4].numberToTest = 40004;
	testCase[4].isAPalindrom = true;

	testCase[5].numberToTest = 504405;
	testCase[5].isAPalindrom = true;

	testCase[6].numberToTest = 6001006;
	testCase[6].isAPalindrom = true;

	testCase[7].numberToTest = -70088007;
	testCase[7].isAPalindrom = true;

	testCase[8].numberToTest = -800070008;
	testCase[8].isAPalindrom = true;

	testCase[9].numberToTest = 2002002002;
	testCase[9].isAPalindrom = true;

	//not palindroms of each digit length a few negatives
	testCase[10].numberToTest = 12;
	testCase[10].isAPalindrom = false;

	testCase[11].numberToTest = 201;
	testCase[11].isAPalindrom = false;

	testCase[12].numberToTest = 3043;
	testCase[12].isAPalindrom = false;

	testCase[13].numberToTest = -7004;
	testCase[13].isAPalindrom = false;

	testCase[14].numberToTest = 204405;
	testCase[14].isAPalindrom = false;

	testCase[15].numberToTest = -6034006;
	testCase[15].isAPalindrom = false;

	testCase[16].numberToTest = 70,000,001;
	testCase[16].isAPalindrom = false;

	testCase[17].numberToTest = 800302008;
	testCase[17].isAPalindrom = false;
	//also checks the app can handle possible overflow on flip withour crashing
	testCase[18].numberToTest = 2002002009;
	testCase[18].isAPalindrom = false;

	//should also find a none palindrome number that would cause an overflow when reversed, that created a palindrome


	//run through test cases
	for (uint8_t x = 0; x<NUMBEROFTESTS; x++)
	{
		if (isPalindrome(testCase[x].numberToTest) != testCase[x].isAPalindrom )
		{
			//if the platform allowed also print out the test number that failed.
			//or print out/save the results of all tests instead of exiting on first failure
			return false;

		}
	}



	return true;
}
