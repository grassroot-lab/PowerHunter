/********************************************************************************************/
/** <!-- Copyright (C) Mini Solution, Inc. All rights reserved. ------------------------>
 *
 *	\file			clockapp_os.c
 *	\date		2016/11/6
 *	\author
 *	\model			HM13MY
 *	\description	Process that relates OS
 *	\version
 *
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001                                            All NEW
 ********************************************************************************************/

/********************************************************************************************/
/*                      	Include File Section                           				    */
/********************************************************************************************/

#include "clockapp_core.h"


/********************************************************************************************/
/*                      	Macro Definition Section                                		*/
/********************************************************************************************/

/********************************************************************************************/
/*							Type Definition Section											*/
/********************************************************************************************/

/********************************************************************************************/
/*							Enumeration Type Definition Section								*/
/********************************************************************************************/

/********************************************************************************************/
/*							Structure/Union Type Definition Section							*/
/********************************************************************************************/

/********************************************************************************************/
/*							Global Variable Definition Section								*/
/********************************************************************************************/
ClockAppTime_ts wstClockApp_CurrentTime;
ClockAppTime_ts wstClockApp_UpdateTime;


/********************************************************************************************/
/*							Static Variable Definition Section								*/
/********************************************************************************************/

/********************************************************************************************/
/*							Static Prototype Declaration Section							*/
/********************************************************************************************/

/********************************************************************************************/
/*							ROM Table Section												*/
/********************************************************************************************/

/* Day Max Table		*/
static const uint8_t nubClockApp_DayMax_Tbl[CLOCKAPP_TM_MONTH_MAX] =
{
	CLOCKAPP_TM_31_DAY_MAX,		/* 1 Month		*/
	CLOCKAPP_TM_28_DAY_MAX,		/* 2 Month		*/
	CLOCKAPP_TM_31_DAY_MAX,		/* 3 Month		*/
	CLOCKAPP_TM_30_DAY_MAX,		/* 4 Month		*/
	CLOCKAPP_TM_31_DAY_MAX,		/* 5 Month		*/
	CLOCKAPP_TM_30_DAY_MAX,		/* 6 Month		*/
	CLOCKAPP_TM_31_DAY_MAX,		/* 7 Month		*/
	CLOCKAPP_TM_31_DAY_MAX,		/* 8 Month		*/
	CLOCKAPP_TM_30_DAY_MAX,		/* 9 Month		*/
	CLOCKAPP_TM_31_DAY_MAX,		/* 10 Month		*/
	CLOCKAPP_TM_30_DAY_MAX,		/* 11 Month		*/
	CLOCKAPP_TM_31_DAY_MAX		/* 12 Month		*/
};


/********************************************************************************************/
/*							Function Definition Section										*/
/********************************************************************************************/
uint8_t	wubClockApp_MonthCheck(uint8_t aubMonth);
uint8_t	wubClockApp_DayCheck(uint8_t aubDay, uint8_t aubMonth, uint16_t auhYear);
uint8_t	wubClockApp_HourCheck(uint8_t aubHour);
uint8_t	wubClockApp_MinuteCheck(uint8_t aubMinute);
uint8_t	wubClockApp_SecondCheck(uint8_t aubSecond);
void wvdClockApp_UpdateTmUpdate(const ClockAppTime_ts* astUpdateTime_p);


extern uint16_t wuhClockapp_TimerCount;


/********************************************************************************************/
/**	\function		nubClockApp_1CntUpdateCrrntTm
 *	\date
 *	\author
 *	\description	Current Time 1 Count Update
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		none
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			none
 *
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *
 ********************************************************************************************/
void	wvdClockApp_CrrntTm1CntUpdate(void)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	
	wstClockApp_UpdateTime.ubSecond ++;
	aubReturnCode = wubClockApp_SecondCheck(wstClockApp_UpdateTime.ubSecond);
	
	/* Second Check Result Check */
	if (aubReturnCode == RES_OK){
		/* No Action */
		;
	}
	else{
		wstClockApp_UpdateTime.ubSecond = 0;
		
		wstClockApp_UpdateTime.ubMinute ++;
		
		aubReturnCode = wubClockApp_MinuteCheck(wstClockApp_UpdateTime.ubMinute);
		
		/* Minute Check Result Check */
		if (aubReturnCode == RES_OK){
			/* No Action */
			;
		}
		else{
			wstClockApp_UpdateTime.ubMinute = 0;
			
			wstClockApp_UpdateTime.ubHour ++;
			
			aubReturnCode = wubClockApp_HourCheck(wstClockApp_UpdateTime.ubHour);
			
			/* Hour Check Result Check */
			if (aubReturnCode == RES_OK){
				/* No Action */
				;
			}
			else{
				wstClockApp_UpdateTime.ubHour = 0;
				
				wstClockApp_UpdateTime.ubDay ++;
				
				aubReturnCode = wubClockApp_DayCheck(wstClockApp_UpdateTime.ubDay, wstClockApp_UpdateTime.ubMonth, wstClockApp_UpdateTime.uhYear);
				
				/* Day Check Result Check */
				if (aubReturnCode == RES_OK){
					/* No Action */
					;
				}
				else{
					wstClockApp_UpdateTime.ubDay = CLOCKAPP_TM_DAY_MIN;
					
					wstClockApp_UpdateTime.ubMonth ++;
					
					aubReturnCode = wubClockApp_MonthCheck(wstClockApp_UpdateTime.ubMonth);
					
					/* Month Check Result Check */
					if (aubReturnCode == RES_OK){
						/* No Action */
						;
					}
					else{
						wstClockApp_UpdateTime.ubMonth = CLOCKAPP_TM_MONTH_MIN;
						
						/* Year Check (0-65535) */
						if (wstClockApp_UpdateTime.uhYear < CLOCKAPP_TM_YEAR_MAX){
							wstClockApp_UpdateTime.uhYear ++;
						}
						else{
							wstClockApp_UpdateTime.uhYear = 0;
						}
					}
				}
			}
		}
	}
}

/********************************************************************************************/
/**	\function		wubClockApp_MonthCheck
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Month Check
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		aubMonth
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *
 ********************************************************************************************/
uint8_t	wubClockApp_MonthCheck(uint8_t aubMonth)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	
	/* Month Check (1-12) */
	if ((aubMonth >= CLOCKAPP_TM_MONTH_MIN) && (aubMonth <= CLOCKAPP_TM_MONTH_MAX)){
		aubReturnCode = RES_OK;
	}
	else{
		aubReturnCode = RES_NG;
	}
	
	return aubReturnCode;
}

/********************************************************************************************/
/**	\function		wubClockApp_DayCheck
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Day Check
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		aubDay
 *					aubMonth
 *					aubYear
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001	2011/02/24	K.Yoshii		New
 ********************************************************************************************/
uint8_t	wubClockApp_DayCheck(uint8_t aubDay, uint8_t aubMonth, uint16_t auhYear)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	uint8_t	aubDayMax;			/* Day Max			*/
	
	/* Auto Variable Initialize */
	aubDayMax = CLOCKAPP_CLEAR;
	
	/* Month Check (1, 3-12) */
	if (aubMonth != CLOCKAPP_2_VALUE){
		if ((aubMonth >= CLOCKAPP_TM_MONTH_MIN) && (aubMonth <= CLOCKAPP_TM_MONTH_MAX)){
			aubDayMax = nubClockApp_DayMax_Tbl[aubMonth - CLOCKAPP_1_VALUE];
		}
		else{
			/* No Action */
			;
		}
	}
	else{
		/* Leap Year Check */
		if((((auhYear % CLOCKAPP_4_VALUE) == 0) && ((auhYear % CLOCKAPP_100_VALUE) != 0)) || ((auhYear % CLOCKAPP_400_VALUE) == 0)){
			aubDayMax = CLOCKAPP_TM_29_DAY_MAX;
		}
		else{
			aubDayMax = CLOCKAPP_TM_28_DAY_MAX;
		}
	}
	
	/* Day Check (1-xx) */
	if ((aubDay >= CLOCKAPP_TM_DAY_MIN) && (aubDay <= aubDayMax)){
		aubReturnCode = RES_OK;
	}
	else{
		aubReturnCode = RES_NG;
	}
	
	return aubReturnCode;
}

/********************************************************************************************/
/**	\function		wubClockApp_HourCheck
 *	\date			2011/02/24
 *	\author
 *	\description	Hour Check
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		aubHour
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *
 ********************************************************************************************/
uint8_t	wubClockApp_HourCheck(uint8_t aubHour)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	
	/* Hour Check (0-23) */
	if (aubHour <= CLOCKAPP_TM_HOUR_MAX)
	{
		aubReturnCode = RES_OK;
	}
	else
	{
		aubReturnCode = RES_NG;
	}
	
	return aubReturnCode;
}

/********************************************************************************************/
/**	\function		wubClockApp_MinuteCheck
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Minute Check
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		aubMinute
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *
 ********************************************************************************************/
uint8_t	wubClockApp_MinuteCheck(uint8_t aubMinute)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	
	/* Minute Check (0-59) */
	if (aubMinute <= CLOCKAPP_TM_MINUTE_MAX)
	{
		aubReturnCode = RES_OK;
	}
	else{
		aubReturnCode = RES_NG;
	}
	
	return aubReturnCode;
}

/********************************************************************************************/
/**	\function		wubClockApp_SecondCheck
 *	\date
 *	\author
 *	\description	Second Check
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		aubSecond
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *
 ********************************************************************************************/
uint8_t	wubClockApp_SecondCheck(uint8_t aubSecond)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;		/* Return Code		*/
	
	if (aubSecond <= CLOCKAPP_TM_SECOND_MAX)
	{
		aubReturnCode = RES_OK;
	}
	else
	{
		aubReturnCode = RES_NG;
	}
	
	return aubReturnCode;
}


/********************************************************************************************/
/**	\function		nubClockApp_SetCurrentTime
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Set Current Time Event
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		astCurrentTime_p
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			RES_OK
 *					RES_NG
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001	2011/02/24	K.Yoshii		New
 ********************************************************************************************/
uint8_t wubClockApp_SetCurrentTime(const ClockAppTime_ts* astUpdateTime_p)
{
	/* Auto Variable Definition */
	uint8_t	aubReturnCode;			/* Return Code					*/
	
	/* Auto Variable Initialize */
	aubReturnCode = RES_NG;
	
	/* Pointer Null Check */
	if (astUpdateTime_p != NULL){
		aubReturnCode = wubClockApp_MonthCheck(astUpdateTime_p->ubMonth);
		
		/* Month Check Result Check */
		if (aubReturnCode == RES_OK){
			aubReturnCode = wubClockApp_DayCheck(astUpdateTime_p->ubDay, astUpdateTime_p->ubMonth, astUpdateTime_p->uhYear);
			
			/* Day Check Result Check */
			if (aubReturnCode == RES_OK){
				aubReturnCode = wubClockApp_HourCheck(astUpdateTime_p->ubHour);
				
				/* Hour Check Result Check */
				if (aubReturnCode == RES_OK){

					aubReturnCode = wubClockApp_MinuteCheck(astUpdateTime_p->ubMinute);
					
					/* Minute Check Result Check */
					if (aubReturnCode == RES_OK){
						aubReturnCode = wubClockApp_SecondCheck(astUpdateTime_p->ubSecond);
						
						/* Second Check Result Check */
						if (aubReturnCode == RES_OK){
							/* Current Time Update */
							wvdClockApp_UpdateTmUpdate(astUpdateTime_p);
							
						}
						else{
							/* No Action */
							;
						}
					}
					else{
						/* No Action */
						;
					}
				}
				else{
					/* No Action */
					;
				}
			}
			else{
				/* No Action */
				;
			}
		}
		else{
			/* No Action */
			;
		}
	}
	else{
		/* No Action */
		;
	}
	
	return aubReturnCode;
}


/********************************************************************************************/
/**	\function		wvdClockApp_UpdateTmUpdate
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Update Time Update
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		none
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			none
 *
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001	2011/02/24	K.Yoshii		New
 *			0002	2011/06/09	yang.wg			aubTimer initialized [issueB #68965B]
 ********************************************************************************************/
void wvdClockApp_UpdateTmUpdate(const ClockAppTime_ts* astUpdateTime_p)
{	
	wstClockApp_UpdateTime.uhYear			= astUpdateTime_p->uhYear;
	wstClockApp_UpdateTime.ubMonth			= astUpdateTime_p->ubMonth;
	wstClockApp_UpdateTime.ubDay			= astUpdateTime_p->ubDay;
	wstClockApp_UpdateTime.ubHour			= astUpdateTime_p->ubHour;
	wstClockApp_UpdateTime.ubMinute			= astUpdateTime_p->ubMinute;
	wstClockApp_UpdateTime.ubSecond			= astUpdateTime_p->ubSecond;
	wuhClockapp_TimerCount                  = astUpdateTime_p->uhMsec;
}

/********************************************************************************************/
/**	\function		wvdClockApp_CurrentTmSet
 *	\date			2011/02/24
 *	\author			K.Yoshii
 *	\description	Current Time Set
 *
 *	<!-------------	Argument Code ----------------------------------------------------------->
 *	\param[in]		none
 *	<!-------------	Return Code ------------------------------------------------------------->
 *	\return			none
 *
 *********************************************************************************************
 *	\par	Revision History:
 *	<!-----	No.		Date		Revised by		Details	------------------------------------->
 *			0001	2011/02/24	K.Yoshii		New
 ********************************************************************************************/
void wvdClockApp_CurrentTmSet(void)
{
	wstClockApp_CurrentTime.uhYear			= wstClockApp_UpdateTime.uhYear;
	wstClockApp_CurrentTime.ubMonth			= wstClockApp_UpdateTime.ubMonth;
	wstClockApp_CurrentTime.ubDay			= wstClockApp_UpdateTime.ubDay;
	wstClockApp_CurrentTime.ubHour			= wstClockApp_UpdateTime.ubHour;
	wstClockApp_CurrentTime.ubMinute		= wstClockApp_UpdateTime.ubMinute;
	wstClockApp_CurrentTime.ubSecond		= wstClockApp_UpdateTime.ubSecond;
}


