/* ***************************************************************************
| Project Name: MSR4 Demo
|    Asr: File Name: Demo.h
|
|  Description: Implementation of the MICROSAR4 Ethernet Demo
|-----------------------------------------------------------------------------
|               C O P Y R I G H T
|-----------------------------------------------------------------------------
| Copyright (c) 1996-2018 by Vector Informatik GmbH.       All rights reserved.
|
| This software is copyright protected and proprietary 
| to Vector Informatik GmbH. Vector Informatik GmbH 
| grants to you only those rights as set out in the 
| license conditions. All other rights remain with 
| Vector Informatik GmbH.
|
|-----------------------------------------------------------------------------
|               A U T H O R   I D E N T I T Y
|-----------------------------------------------------------------------------
| Initials     Name                      Company
| --------     ---------------------     -------------------------------------
| Get          Matthias Gette            Vector Informatik GmbH
|-----------------------------------------------------------------------------
|               R E V I S I O N   H I S T O R Y
|-----------------------------------------------------------------------------
| Date        Ver       Author  Description
| ----------  --------  ------  ----------------------------------------------
| 2015-10-01  1.00.00   Get     - Initial version
|************************************************************************* */

/***************************************************************************/
/* Includes                                                                */
/***************************************************************************/
#include "Std_Types.h"

/***************************************************************************/
/* Macros                                                                  */
/***************************************************************************/
/* None */

/***************************************************************************/
/* Typedefs                                                                */
/***************************************************************************/
typedef P2CONST(uint8, TYPEDEF, DEMOMAIN_CONST) DemoMain_BytePtr;

/***************************************************************************/
/* Global Function Prototypes                                              */
/***************************************************************************/

/* additional initialization */
extern FUNC(void, DEMOMAIN_CODE) Demo_Init(void);

/* function declarations copied from _Appl_DoIP.h and adapted */
extern FUNC(Std_ReturnType, DEMOMAIN_CODE) Demo_DoIpGetVin(P2VAR(uint8, AUTOMATIC, DOIP_APPL_VAR));
extern FUNC(Std_ReturnType, DEMOMAIN_CODE) Demo_DoIpGetDiagPowerMode(P2VAR(uint8, AUTOMATIC, DOIP_APPL_VAR) PowerStateReady);

/* function declaration copied from _Appl_Rand.h and adapted */
extern FUNC(uint16, DEMOMAIN_CODE) Demo_GetRandNo(void);
extern FUNC(void, DEMOMAIN_CODE) Appl_Crypto_GetRandArray(uint8* TgtDataPtr, uint16 TgtLen);
extern FUNC(void, DEMOMAIN_CODE) Appl_TlsGetTime32(uint32* time);
