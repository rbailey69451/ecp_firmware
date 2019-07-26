/*
 * securityAccess.h
 *
 *  Created on: Jul 25, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_SECURITYACCESS_H_
#define SRC_SECURITYACCESS_H_

#include <stdbool.h>

#define SECURITY_KEY_A 0x3B81
#define SECURITY_KEY_B 0x6F2E
#define SECURITY_KEY_C 0x81A4

uint16_t securityAccess_RequestSeed();
bool securityAccess_SendKey(uint16_t givenKey);
bool securityAccess_isLocked();


#endif /* SRC_SECURITYACCESS_H_ */
