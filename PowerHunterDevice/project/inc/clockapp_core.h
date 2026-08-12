#ifndef CLOCK_APP_COMMON_H
#define CLOCK_APP_COMMON_H
/********************************************************************************************/
/** <!-- Copyright (C) Mini Solution, Inc. All rights reserved. ------------------------>
 *
 *	\file			clockapp_core.h
 *	\date			2016/11/6
 *	\author
 *	\model
 *	\description	Clock App Common Function (Header file)
 *	\version		0.500
 *
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001	2011/02/24	K.Yoshii		All NEW
 ********************************************************************************************/

/********************************************************************************************/
/*							Include File Section											*/
/********************************************************************************************/
/* Standard includes. */
#include <stdio.h>


#include "clockapp_if.h"

/********************************************************************************************/
/*							Macro Definition Section										*/
/********************************************************************************************/
/* Set Value						*/
#define	CLOCKAPP_CLEAR								(0U)
#define	CLOCKAPP_0_VALUE							(0U)/* move start*/
#define	CLOCKAPP_1_VALUE							(1U)
#define	CLOCKAPP_2_VALUE							(2U)
#define	CLOCKAPP_3_VALUE							(3U)/* move start*/
#define	CLOCKAPP_4_VALUE							(4U)
/* move start*/
#define	CLOCKAPP_5_VALUE							(5U)
#define	CLOCKAPP_6_VALUE							(6U)
#define	CLOCKAPP_7_VALUE							(7U)
#define	CLOCKAPP_8_VALUE							(8U)
#define	CLOCKAPP_9_VALUE							(9U)
#define	CLOCKAPP_10_VALUE							(10U)
#define	CLOCKAPP_11_VALUE							(11U)
#define	CLOCKAPP_12_VALUE							(12U)
#define	CLOCKAPP_30_VALUE							(30U)/*11.5yangweiguo change*/
#define	CLOCKAPP_31_VALUE							(30U)
#define	CLOCKAPP_60_VALUE							(60U)
/* move end*/
#define	CLOCKAPP_100_VALUE							(100U)
#define	CLOCKAPP_400_VALUE							(400U)
/* move start*/
#define	CLOCKAPP_500_VALUE							(500U)

#define	CLOCKAPP_FB_VALUE							(0xFBU)
#define	CLOCKAPP_FA_VALUE							(0xFAU)
#define	CLOCKAPP_F7_VALUE							(0xF7U)
#define	CLOCKAPP_F4_VALUE							(0xF4U)
#define	CLOCKAPP_EF_VALUE							(0xEFU)
#define	CLOCKAPP_EA_VALUE							(0xEAU)
#define	CLOCKAPP_E3_VALUE							(0xE3U)
#define	CLOCKAPP_68_VALUE							(0x68U)
#define	CLOCKAPP_5C_VALUE							(0x5CU)
#define	CLOCKAPP_51_VALUE							(0x51U)
#define	CLOCKAPP_47_VALUE							(0x47U)
#define	CLOCKAPP_40_VALUE							(0x40U)
#define	CLOCKAPP_1C_VALUE							(0x1CU)
#define	CLOCKAPP_7200_VALUE							(7200U)
#define	CLOCKAPP_3600_VALUE							(3600U)
#define	CLOCKAPP_INVALID_VALUE							(0xFFFFFFFFU)

#define	CLOCKAPP_LOW_BYTE_MAST							(0x0FU)
#define	CLOCKAPP_UP_BYTE_MAST							(0xF0U)
/* move end*/
/* Current Time Initialize			*/
#define	CLOCKAPP_TM_INIT_YEAR						(2010U)
#define	CLOCKAPP_TM_INIT_MONTH						(8U)
#define	CLOCKAPP_TM_INIT_DAY						(26U)
/* Mod by wanglin for init time 20111012 */
#define	CLOCKAPP_TM_INIT_HOUR						(1U)

/* Current Time Min					*/
#define	CLOCKAPP_TM_MONTH_MIN						(1U)
#define	CLOCKAPP_TM_DAY_MIN							(1U)
#define	CLOCKAPP_TM_HOUR_24H_MIN					(0U)
#define	CLOCKAPP_TM_HOUR_12H_MIN					(1U)
#define	CLOCKAPP_CTRL_12_VALUE						(12U)

/* Current Time Max					*/
#define	CLOCKAPP_TM_YEAR_MAX						(65535U)
#define	CLOCKAPP_TM_MONTH_MAX						(12U)

#define	CLOCKAPP_TM_28_DAY_MAX						(28U)
#define	CLOCKAPP_TM_29_DAY_MAX						(29U)
#define	CLOCKAPP_TM_30_DAY_MAX						(30U)
#define	CLOCKAPP_TM_31_DAY_MAX						(31U)

#define	CLOCKAPP_TM_HOUR_MAX						(23U)
#define	CLOCKAPP_TM_HOUR_12H_MAX					(12U)
#define	CLOCKAPP_TM_MINUTE_MAX						(59U)
#define	CLOCKAPP_TM_SECOND_MAX						(59U)
#define CLOCKAPP_NUM_2								(2U)

/* Mask								*/
#define	CLOCKAPP_TM_SET_TYP_MASK					(0x01U)

/* Event Flag						*/
#define	CLOCKAPP_FLAG_CLOCK_UPDATE					(0x01U)


#define	CLOCKAPP_FLAG_PTN						(0x01U)

#define	CLOCKAPP_FLAG_NON							(0x00U)

/* Semaphore Set					*/
#define	CLOCKAPP_SEM_COUNT							(1U)
#define	CLOCKAPP_SEM_TIMEOUT						(5U)

/* Flg Set							*/
#define	CLOCKAPP_FLG_OFF							(0U)
#define	CLOCKAPP_FLG_ON								(1U)

/* Retry Count						*/
#define	CLOCKAPP_SND_RETRY_CNT_MAX					(3U)
/*standby clock revise*/
#define  CLOCKAPP_STANDBY_REVISE_JUDGE				(0x0BU)
/* Ext Clock						*/

#define	CLOCKAPP_STANDBUIN_TIME_MAX					(0x7E900U)

#define	RES_NG							(0x01U)
#define	RES_OK							(0U)

/********************************************************************************************/
/*							Type Definition Section											*/
/********************************************************************************************/


/********************************************************************************************/
/*							Enumeration Type Definition Section								*/
/********************************************************************************************/
/* Clock App State					*/
enum{
/* 0 */		CLOCKAPP_STATE_STANDBYIN =				(0U),
/* 1 */		CLOCKAPP_STATE_STANDBYOUT
};

/* Current Time Update Status		*/
enum{
/* 0 */		CLOCKAPP_UPDATE_STS_NON =				(0U),
/* 1 */		CLOCKAPP_UPDATE_STS_1COUNT,
/* 2 */		CLOCKAPP_UPDATE_STS_SEND
};

/* Event							*/
enum{
/* 0 */		CLOCKAPP_EVENT_NON =					(0U),
/* 1 */		CLOCKAPP_EVENT_SET_CRRNT_TM
};

/********************************************************************************************/
/*							Structure/Union Type Definition Section							*/
/********************************************************************************************/

/********************************************************************************************/
/*							Extern Declaration												*/
/********************************************************************************************/
extern ClockAppTime_ts			wstClockApp_CurrentTime;			/* Current Time						*/



/********************************************************************************************/
/*							Global Function Prototype Declaration							*/
/********************************************************************************************/
extern uint8_t wubClockApp_SetCurrentTime(const ClockAppTime_ts* astUpdateTime_p);
extern void wvdClockApp_CrrntTm1CntUpdate(void);
extern void wvdClockApp_CurrentTmSet(void);

#endif	/* CLOCK_APP_COMMON_H */

