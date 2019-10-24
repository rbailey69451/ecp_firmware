/*
 * UDS_DTC.h
 *
 *  Created on: Oct 22, 2019
 *      Author: RBailey
 */

#ifndef SHARED_UDS_DTC_H_
#define SHARED_UDS_DTC_H_

#include <stdbool.h>
#include <stdint.h>

void boardTestStatus(bool pass);
void valveTestStatus(bool pass, uint8_t valve);




#endif /* SHARED_UDS_DTC_H_ */
