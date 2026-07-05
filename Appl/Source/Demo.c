/* ***************************************************************************
| Project Name: MSR4 Demo
|    Asr: File Name: Demo.c
|
|  Description: Implementation of the MSR4 Ethernet Demo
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
| 2018-06-14  1.00.00   Get     - Initial version
|************************************************************************* */

/***************************************************************************/
/* Include files                                                           */
/***************************************************************************/
#include "Os.h"

/* MCAL */
#include "Fls.h"
#include "Gpt.h"
#include "Mcu.h"
#include "Eth.h"

/* Interfaces */
#include "EthIf.h"
#include "FrIf.h"

/* Misc / Libs */
#include "VttCntrl_SysVar_Cfg.h"
#include "VStdLib.h"
#include "Rtm.h"
#include "ESLib.h"
#include <time.h>

/* Service Components */
#include "Dcm.h"
#include "EcuM.h"

/* Application */
#include "Rte_Main.h"
#include "Demo.h"

/***************************************************************************/
/* Macros                                                                  */
/***************************************************************************/
/* None */

/***************************************************************************/
/* Global data                                                             */
/***************************************************************************/
/* None */

/***************************************************************************/
/* Local data                                                              */
/***************************************************************************/
CONST(uint8, DEMOMAIN_CONST) Demo_VinBuffer[17] = { 0xFF, 0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8,
                                                    0xF7, 0xF6, 0xF5, 0xF4, 0xF3, 0xF2, 0xF1, 0xF0,
                                                    0xEF };
VAR(uint32, AUTOMATIC) FrameDiscarded;

/***************************************************************************/
/***************************************************************************/
/* Implementation                                                          */
/***************************************************************************/
/***************************************************************************/

/***************************************************************************/
/* Common functions                                                        */
/***************************************************************************/

/* Some additional initialization. Configured in Mode Management "Auto Configuration: Module Initialization" */
FUNC(void, DEMOMAIN_CODE) Demo_Init(void)
{
  FrameDiscarded = 0;

  VttSysVar_Write_uint64(VttCntrlConf_VttCntrl_SysVar_VttSysVar_ResetRequest, 0);

  /* Initialization routine to be called after all BSW modules have been initialized */
  Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannel_RandomGenerator, 65535);
  Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannel_AmdRtm, 4294967295);
  Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannel_WdgTrigger, 15000);
  Gpt_EnableNotification(GptConf_GptChannelConfiguration_GptChannel_WdgTrigger);
  Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannel_XcpTimeStamp, 4294967295);

#if defined( _MICROSOFT_C_VTT_ )
  /* On VTT delay initialization to avoid concurrent calls of CANoeAPI_ResetFlexRayCC (one by VTT, the other by CANoe) */
  CANoeAPI_ConsumeTicks(700);
#endif
}

/***************************************************************************/
/* Callback functions required by EthFw "Ethernet Firewall"                */
/***************************************************************************/

/*
typedef struct
{
P2CONST(uint8, AUTOMATIC, AUTOMATIC) DstMacAddrPtr;   !< Destionation MAC address contained in Ethernet header >
P2CONST(uint8, AUTOMATIC, AUTOMATIC) SrcMacAddrPtr;   !< Soruce MAC address contained in Ethernet header >
Eth_FrameType                EtherType;               !< EtherType contained in Ethernet header >
uint16                       VlanId;                  !< VLAN ID contained in VLAN tag of Ethernet header - if not VLAN tagged it holds ETHIF_INV_VLAN_ID >
uint8                        Priority;                !< VLAN PCP contained in VLAN tag of Ethernet header - only valid if VlanId is not equal ETHIF_INV_VLAN_ID >
} EthIf_FrameHdrType;
*/

FUNC(void, ETHFW_CODE) EthFw_CB_RxFrameDiscarded(
  uint8 CtrlIdx,
  P2CONST(EthIf_FrameHdrType, AUTOMATIC, AUTOMATIC) FrameHdrPtr,
  P2CONST(uint8, AUTOMATIC, AUTOMATIC) PayloadPtr,
  uint16 PayloadLen)
{
#if defined( _MICROSOFT_C_VTT_ )
  uint8 i, j, lownibble, highnibble;
  uint8 buf[256];

  FrameDiscarded++;

  j = 0;
  for (i = 0; i < PayloadLen; i++)
  {
    lownibble = PayloadPtr[i] & 0x0f;
    highnibble = (PayloadPtr[i] & 0xf0) >> 4;

    if (lownibble < 10)
    {
      lownibble += '0';
    }
    else
    {
      lownibble += 'a' - 10;
    }

    if (highnibble < 10)
    {
      highnibble += '0';
    }
    else
    {
      highnibble += 'a' - 10;
    }

    buf[j] = highnibble;
    j++;
    buf[j] = lownibble;
    j++;
  }

  if (FrameHdrPtr->VlanId != 0xFFF)
  {
    CANoeAPI_Printf("RxFrameDiscarded FrameType: %X VLAN: %X SrcMac: %02X:%02X:%02X:%02X:%02X:%02X DestMac: %02X:%02X:%02X:%02X:%02X:%02X  Payload: %s", FrameHdrPtr->EtherType, FrameHdrPtr->VlanId, FrameHdrPtr->SrcMacAddrPtr[0], FrameHdrPtr->SrcMacAddrPtr[1], FrameHdrPtr->SrcMacAddrPtr[2], FrameHdrPtr->SrcMacAddrPtr[3], FrameHdrPtr->SrcMacAddrPtr[4], FrameHdrPtr->SrcMacAddrPtr[5], FrameHdrPtr->DstMacAddrPtr[0], FrameHdrPtr->DstMacAddrPtr[1], FrameHdrPtr->DstMacAddrPtr[2], FrameHdrPtr->DstMacAddrPtr[3], FrameHdrPtr->DstMacAddrPtr[4], FrameHdrPtr->DstMacAddrPtr[5], buf);
  }
  else
  {
    CANoeAPI_Printf("RxFrameDiscarded FrameType: %X SrcMac: %02X:%02X:%02X:%02X:%02X:%02X DestMac: %02X:%02X:%02X:%02X:%02X:%02X  Payload: %s", FrameHdrPtr->EtherType, FrameHdrPtr->SrcMacAddrPtr[0], FrameHdrPtr->SrcMacAddrPtr[1], FrameHdrPtr->SrcMacAddrPtr[2], FrameHdrPtr->SrcMacAddrPtr[3], FrameHdrPtr->SrcMacAddrPtr[4], FrameHdrPtr->SrcMacAddrPtr[5], FrameHdrPtr->DstMacAddrPtr[0], FrameHdrPtr->DstMacAddrPtr[1], FrameHdrPtr->DstMacAddrPtr[2], FrameHdrPtr->DstMacAddrPtr[3], FrameHdrPtr->DstMacAddrPtr[4], FrameHdrPtr->DstMacAddrPtr[5], buf);
  }
#endif

  Xcp_Event(XcpConf_XcpEventChannel_XcpEventChannel_Firewall);
}

FUNC(void, ETHFW_CODE) EthFw_CB_TxFrameDiscarded(
  uint8 CtrlIdx,
  P2CONST(EthIf_FrameHdrType, AUTOMATIC, AUTOMATIC) FrameHdrPtr,
  P2CONST(uint8, AUTOMATIC, AUTOMATIC) PayloadPtr,
  uint16 PayloadLen)
{
#if defined( _MICROSOFT_C_VTT_ )
  uint8 i, j, lownibble, highnibble;
  uint16 buf[256];

  FrameDiscarded++;

  if ((FrameHdrPtr->DstMacAddrPtr[5] == 0) &&
    (FrameHdrPtr->DstMacAddrPtr[4] == 0) &&
    (FrameHdrPtr->DstMacAddrPtr[3] == 0) &&
    (FrameHdrPtr->DstMacAddrPtr[2] == 0) &&
    (FrameHdrPtr->DstMacAddrPtr[1] == 0) &&
    (FrameHdrPtr->DstMacAddrPtr[0] == 0))
  {
    //Cancel Transmit
  }
  else
  {

    j = 0;
    for (i = 0; (i < PayloadLen) && (i <= 200); i++)
    {
      lownibble = PayloadPtr[i] & 0x0f;
      highnibble = (PayloadPtr[i] & 0xf0) >> 4;

      if (lownibble < 10)
      {
        lownibble += '0';
      }
      else
      {
        lownibble += 'a' - 10;
      }

      if (highnibble < 10)
      {
        highnibble += '0';
      }
      else
      {
        highnibble += 'a' - 10;
      }

      buf[j] = highnibble;
      j++;
      buf[j] = lownibble;
      j++;
    }

    if (FrameHdrPtr->VlanId != 0xFFF)
      CANoeAPI_Printf("TxFrameDiscarded FrameType: %X VLAN: %X SrcMac: %02X:%02X:%02X:%02X:%02X:%02X DestMac: %02X:%02X:%02X:%02X:%02X:%02X  Payload: %s", FrameHdrPtr->EtherType, FrameHdrPtr->VlanId, FrameHdrPtr->SrcMacAddrPtr[0], FrameHdrPtr->SrcMacAddrPtr[1], FrameHdrPtr->SrcMacAddrPtr[2], FrameHdrPtr->SrcMacAddrPtr[3], FrameHdrPtr->SrcMacAddrPtr[4], FrameHdrPtr->SrcMacAddrPtr[5], FrameHdrPtr->DstMacAddrPtr[0], FrameHdrPtr->DstMacAddrPtr[1], FrameHdrPtr->DstMacAddrPtr[2], FrameHdrPtr->DstMacAddrPtr[3], FrameHdrPtr->DstMacAddrPtr[4], FrameHdrPtr->DstMacAddrPtr[5], buf);
    else
      CANoeAPI_Printf("TxFrameDiscarded FrameType: %X SrcMac: %02X:%02X:%02X:%02X:%02X:%02X DestMac: %02X:%02X:%02X:%02X:%02X:%02X  Payload: %s", FrameHdrPtr->EtherType, FrameHdrPtr->SrcMacAddrPtr[0], FrameHdrPtr->SrcMacAddrPtr[1], FrameHdrPtr->SrcMacAddrPtr[2], FrameHdrPtr->SrcMacAddrPtr[3], FrameHdrPtr->SrcMacAddrPtr[4], FrameHdrPtr->SrcMacAddrPtr[5], FrameHdrPtr->DstMacAddrPtr[0], FrameHdrPtr->DstMacAddrPtr[1], FrameHdrPtr->DstMacAddrPtr[2], FrameHdrPtr->DstMacAddrPtr[3], FrameHdrPtr->DstMacAddrPtr[4], FrameHdrPtr->DstMacAddrPtr[5], buf);
  }
#endif
}

void ApplFr_ISR_Timer0(void)
{
  /* Execute Flexray job lists ISR context on Flexray Timer Interrupt */
  FrIf_JobListExec_0();
}

void ApplFr_ISR_CycleStart(void)
{
  /* Might be used to synchronize OS clock and Flexray clock */
  TickType ticks;
  if (E_OK == GetAlarm(Rte_Al_TE2_Default_BSW_Sync_Task_0_5ms, &ticks)) {
    /* Restart alarm only, if it is already running */
    (void)CancelAlarm(Rte_Al_TE2_Default_BSW_Sync_Task_0_5ms);
    (void)SetRelAlarm(Rte_Al_TE2_Default_BSW_Sync_Task_0_5ms, OS_MS2TICKS_SystemTimer(1), OS_MS2TICKS_SystemTimer(5));
  }
}

VSECPRIM_FUNC(eslt_ErrorCode) esl_getBytesRNG(const eslt_Length targetLength, VSECPRIM_P2VAR_PARA(eslt_Byte) target)
{
  uint8 i;
  uint8 rnd[2];

  Appl_Crypto_GetRandArray(rnd, 2);
  for (i = 0; i < targetLength; i += 2)
  {
    target[i] = (uint8)(((rnd[1]) + i) & 0xFF);
    if (targetLength - i > 1)
    {
      target[i + 1] = (uint8)((rnd[0] + i) & 0xFF);
    }
  }

  return ESL_ERC_NO_ERROR;
}

/***************************************************************************/
/* Callback function required by Crypto/TLS                                */
/***************************************************************************/
FUNC(void, DEMOMAIN_CODE) Appl_Crypto_GetRandArray(uint8* TgtDataPtr, uint16 TgtLen)
{
  uint8 rndVal;

  /* use lower byte of counter. this byte is least predictable */
  rndVal = (uint8)Gpt_GetTimeElapsed(GptConf_GptChannelConfiguration_GptChannel_RandomGenerator);
  while (TgtLen > 0) {
    /* just for demonstration: fill all random bytes identically at cost of low entropy */
    TgtLen -= 1;
    TgtDataPtr[TgtLen] = rndVal;
  }
}

/***************************************************************************/
/* Callback function required by TLS                                       */
/***************************************************************************/
FUNC(void, DEMOMAIN_CODE) Appl_TlsGetTime32(uint32* TgtDataPtr)
{
  *TgtDataPtr = 1585659482; /* 2020-03-31, 14:58:02 (UTC) */
}

/***************************************************************************/
/* Callback functions required by DoIP "Diagnostics over IP"               */
/***************************************************************************/
FUNC(Std_ReturnType, DEMOMAIN_CODE) Demo_DoIpGetVin(P2VAR(uint8, AUTOMATIC, DOIP_APPL_VAR) Vin)
{
  uint8 i = 0;

  for (i = 0; i < sizeof(Demo_VinBuffer); i++)
  {
    Vin[i] = Demo_VinBuffer[i];
  }

  return E_OK;
}

FUNC(Std_ReturnType, DEMOMAIN_CODE) Demo_DoIpGetDiagPowerMode(P2VAR(uint8, AUTOMATIC, DOIP_APPL_VAR) PowerStateReady)
{
  *PowerStateReady = 1;

  return E_OK;
}

/***************************************************************************/
/* Callback function for retrieving some random data                       */
/***************************************************************************/
FUNC(uint16, DEMOMAIN_CODE) Demo_GetRandNo(void)
{
  uint16 retval;

  retval = (uint16)Gpt_GetTimeElapsed(GptConf_GptChannelConfiguration_GptChannel_RandomGenerator);

  return retval;
}

/***************************************************************************/
/* Callback functions used by Det "Development Error Tracer"               */
/* used to ignore already known DET errors reported by BSW                 */
/***************************************************************************/
FUNC(uint8, DET_CODE) Demo_DetErrorHook(uint16 ModuleId, uint8 InstanceId, uint8 ApiId, uint8 ErrorId)
{
  uint8 result = 0;

#if (defined( V_USE_DUMMY_STATEMENT ) && (V_USE_DUMMY_STATEMENT == STD_ON))
  (void)InstanceId;
  (void)ApiId;
#endif

  if (ModuleId == 0xFF && ApiId == 0x02 && ErrorId == 0x09)
  {
	  result = E_NOT_OK;
  }
  if (((ModuleId == 0x0021) && (ApiId == 0x20) && (ErrorId == 0x21)) ||   /* UdpNm reports UDPNM_E_PDUR_TRIGGERTX_ERROR, might happen when UdpNm tries to send NM user data, but corresponding Tx-PDU-Group has not been started */
      ((ModuleId == 0x0023) && ((ApiId == 0x04) || (ApiId == 0x34) || (ApiId == 0x35))) ||   /* CanTp reports several errors, for which the tester may blamed */
      ((ModuleId == 0x003C) && (ApiId == 0x14) && (ErrorId == 0x3D)) ||   /* CanIf reports CANIF_E_INVALID_DLC, for which the tester may blamed */
      ((ModuleId == 0x003E) && (ApiId == 0x80) && (ErrorId == 0x60)))     /* LinIf reports LINIF_E_RESPONSE, might happen when LinIf waits for Slave response simulated by CANoe, and CANoe has not started fast enough */
  {
    result = 1;
  }

  return result;
}

/***************************************************************************/
/* Callback function for executing reset by external event                 */
/***************************************************************************/
void Demo_RequestReset(uint64 value)
{
  if (value > 0) {
    Mcu_PerformReset();
  }
}

/***************************************************************************/
/* Callback function required by Rtm "Runtime Measurement Module"          */
/***************************************************************************/
#define RTM_START_SEC_CODE
#include "MemMap.h" /* PRQA S 5087 */  /* MD_MSR_19.1 */
/* Using function name RTM_GET_TIME_MEASUREMENT_FCT the configured name will always match */
uint32 RTM_GET_TIME_MEASUREMENT_FCT(void)
{
  uint32 elapsedTime;

  elapsedTime = (uint32)Gpt_GetTimeElapsed(GptConf_GptChannelConfiguration_GptChannel_AmdRtm);
# if (defined( V_PROCESSOR_CANOEEMU ) && !defined( VTTCNTRL_CFG_H ))
  /* on CANoeEmu GPT does not work properly => use windows timer instead */
  GetCounterValue(SystemTimer, &elapsedTime);
# endif

  return elapsedTime;
}
#define RTM_STOP_SEC_CODE
#include "MemMap.h" /* PRQA S 5087 */  /* MD_MSR_19.1 */
