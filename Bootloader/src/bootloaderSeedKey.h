/*
 * bootloaderSeedKey.h
 *
 *  Created on: Sep 5, 2019
 *      Author: jcrannell-ash
 */

#ifndef SRC_BOOTLOADERSEEDKEY_H_
#define SRC_BOOTLOADERSEEDKEY_H_

void BootloaderSeedKey_Init();
uint64_t BootloaderSeedKey_RequestSeed( SecurityAccessResponse_t* outputResponse);
SecurityAccessResponse_t BootloaderSeedKey_SendKey(uint32_t givenKey);
bool BootloaderSeedKey_isLocked();
void BootloaderSeedKey_ResetSecurity();


#endif /* SRC_BOOTLOADERSEEDKEY_H_ */
