/*
 * MIC24045.h
 *
 *  Created on: Jul 9, 2023
 *      Author: user
 */

#ifndef __LED_H_
#define __LED_H_

#ifdef __cplusplus
extern "C" {
#endif

void LED_Init(void);
void LED_lightRed(void);
void LED_lightGreen(void);
void LED_lightBlue(void);
void LED_Alarm(void);

void Led_ConnectStatus(void);
void Led_DisconnectStatus(void);

#ifdef __cplusplus
}
#endif

#endif /* __LED_H_ */
