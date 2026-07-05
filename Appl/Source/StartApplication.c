/**********************************************************************************************************************
 *  COPYRIGHT
 *  -------------------------------------------------------------------------------------------------------------------
 *  \verbatim
 *  Copyright (c) 2023 by Vector Informatik GmbH.                                            All rights reserved.
 *              This software is copyright protected and proprietary to Vector Informatik GmbH.
 *              Vector Informatik GmbH grants to you only those rights as set out in the license conditions.
 *              All other rights remain with Vector Informatik GmbH.
 *  \endverbatim
 *
 *  -------------------------------------------------------------------------------------------------------------------
 *  EXAMPLE CODE ONLY
 *  -------------------------------------------------------------------------------------------------------------------
 *              This Example Code is only intended for illustrating an example of a possible BSW integration and BSW
 *              configuration. The Example Code has not passed any quality control measures and may be incomplete. The
 *              Example Code is neither intended nor qualified for use in series production. The Example Code as well
 *              as any of its modifications and/or implementations must be tested with diligent care and must comply
 *              with all quality requirements which are necessary according to the state of the art before their use.
 *
 *  -------------------------------------------------------------------------------------------------------------------
 *  FILE DESCRIPTION
 *  -------------------------------------------------------------------------------------------------------------------
 *              File: StartApplication.c
 *       Description: This StartApplication demonstrates following use cases:
 *                    COM with SECOC, DIAG, MEM, NM, SECURITY, WDG, XCP
 *********************************************************************************************************************/

#define STARTAPPLICATION_SOURCE

/**********************************************************************************************************************
  INCLUDES
**********************************************************************************************************************/
#include "Xcp.h"
#include "CanIf.h"
#include "PduR.h"
#include "Can.h"
#include "Can_DrvGeneralTypes.h"
#include "ComStack_Types.h"
#include "CANoeApi.h"
#include "Com_Cfg.h"
#include "ComM_Cfg.h"
#include "ComM.h"
#include "Com.h"
#include "Std_Types.h"
#define STARTAPPLICATION_TIMEOUT_LIMIT 10U
#include "Rte_StartApplication.h" /* PRQA S 0857 */ /* MD_MSR_1.1_857 */
#include "App_BusOff.h"
#include "App_CanIf.h"
#include "CanSM_Cbk.h"
#include "CanSM.h"
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           <USERBLOCK User Includes>
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           </USERBLOCK>
 *********************************************************************************************************************/

/**********************************************************************************************************************
  LOCAL MACROS
**********************************************************************************************************************/
/*-----------------------------
  General
-----------------------------*/
#define STARTAPPLICATION_INVALID_SIGNAL_VALUE 0xFFU
#if !defined (STARTAPPLICATION_LOCAL)
# define STARTAPPLICATION_LOCAL static
#endif

/* Bit masks */
#define STARTAPPLICATION_MASK_1_BIT                                      0x01u
#define STARTAPPLICATION_MASK_2_BIT                                      0x03u
#define STARTAPPLICATION_MASK_3_BIT                                      0x07u
#define STARTAPPLICATION_MASK_4_BIT                                      0x0Fu
#define STARTAPPLICATION_MASK_5_BIT                                      0x1Fu
#define STARTAPPLICATION_MASK_6_BIT                                      0x3Fu
#define STARTAPPLICATION_MASK_7_BIT                                      0x7Fu
#define STARTAPPLICATION_MASK_8_BIT                                      0xFFu

/*-----------------------------
  MEM use case
-----------------------------*/
#define STARTAPPLICATION_MEM_BLOCK_ID_BLOCK1                             0u
#define STARTAPPLICATION_MEM_BLOCK_ID_BLOCK2                             1u

/* Control and data signal layout handling */
#define STARTAPPLICATION_RX_DATA_MEM_POS_DATA_VALUE                      0u
#define STARTAPPLICATION_RX_DATA_MEM_POS_WRITE_SELECTED                  5u
#define STARTAPPLICATION_RX_DATA_MEM_POS_BLOCK_ID                        6u

#define STARTAPPLICATION_TX_DATA_MEM_POS_DATA_VALUE                      0u
#define STARTAPPLICATION_TX_DATA_MEM_POS_BLOCK_ID                        7u
#define STARTAPPLICATION_TX_CTRL_MEM_POS_BLOCK_STATE                     0u
#define STARTAPPLICATION_TX_CTRL_MEM_POS_BLOCK_ID                        7u

#define STARTAPPLICATION_RX_DATA_MEM_DATA_VALUE(value)                   (((value) >> STARTAPPLICATION_RX_DATA_MEM_POS_DATA_VALUE) & STARTAPPLICATION_MASK_5_BIT) /* PRQA S 3453 */ /* MD_MSR_19.7 */
#define STARTAPPLICATION_RX_DATA_MEM_WRITE_SELECTED(value)               (((value) >> STARTAPPLICATION_RX_DATA_MEM_POS_WRITE_SELECTED) & STARTAPPLICATION_MASK_1_BIT) /* PRQA S 3453 */ /* MD_MSR_19.7 */
#define STARTAPPLICATION_RX_DATA_MEM_BLOCK_ID(value)                     (((value) >> STARTAPPLICATION_RX_DATA_MEM_POS_BLOCK_ID) & STARTAPPLICATION_MASK_1_BIT) /* PRQA S 3453 */ /* MD_MSR_19.7 */

#define STARTAPPLICATION_TX_DATA_MEM_DATA_VALUE(value)                   (((value) & STARTAPPLICATION_MASK_5_BIT) << STARTAPPLICATION_TX_DATA_MEM_POS_DATA_VALUE) /* PRQA S 3453 */ /* MD_MSR_19.7 */
#define STARTAPPLICATION_TX_DATA_MEM_BLOCK_ID(value)                     (((value) & STARTAPPLICATION_MASK_1_BIT) << STARTAPPLICATION_TX_DATA_MEM_POS_BLOCK_ID) /* PRQA S 3453 */ /* MD_MSR_19.7 */
#define STARTAPPLICATION_TX_CTRL_MEM_BLOCK_STATE(value)                  (((value) & STARTAPPLICATION_MASK_3_BIT) << STARTAPPLICATION_TX_CTRL_MEM_POS_BLOCK_STATE) /* PRQA S 3453 */ /* MD_MSR_19.7 */
#define STARTAPPLICATION_TX_CTRL_MEM_BLOCK_ID(value)                     (((value) & STARTAPPLICATION_MASK_1_BIT) << STARTAPPLICATION_TX_CTRL_MEM_POS_BLOCK_ID) /* PRQA S 3453 */ /* MD_MSR_19.7 */

/*-----------------------------
  NM use case
-----------------------------*/
#define STARTAPPLICATION_NM_COMM_CHANNEL_INVALID                         0xFFu
#define STARTAPPLICATION_NM_NUMBER_OF_CHANNELS                           4u
#define STARTAPPLICATION_NM_COMM_MODE_MASK                               0x80u
#define STARTAPPLICATION_NM_COMM_CHANNEL_MASK                            0x7Fu
#define STARTAPPLICATION_NM_MAX_COMMUSERS                                5u

/* Timer for Bus Sleep Mode */
#define STARTAPPLICATION_NM_DURATION_T1                                  20u /* T1 as multiples of cyclic runnable period 250ms */
#define STARTAPPLICATION_NM_DURATION_T2                                  20u /* T2 as multiples of cyclic runnable period 250ms */

/*-----------------------------
  WDG use case
-----------------------------*/
#define STARTAPPLICATION_WDG_CHECKPOINT_ID                               0u

/*-----------------------------
  Security use case
-----------------------------*/
#define STARTAPPLICATION_SECURITY_COMMAND_SIZE                           1u
#define STARTAPPLICATION_SECURITY_KEY_SIZE                               16u
#define STARTAPPLICATION_SECURITY_MAC_SIZE                               16u
#define STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE                   17u
#define STARTAPPLICATION_SECURITY_PAYLOAD_SIZE_WITHOUT_COMMAND_AND_KEY   491u
#define STARTAPPLICATION_SECURITY_MAX_PAYLOAD_SIZE                       508u

#ifndef STARTAPPLICATION_DUMMY_STATEMENT
# define STARTAPPLICATION_DUMMY_STATEMENT(v)  /* PRQA S 3453 */ /* MD_MSR_19.7 */  /* /MICROSAR/VTT/VTTvSet/vSetGeneral/vSetDummyStatementKind */
#endif
#ifndef STARTAPPLICATION_DUMMY_STATEMENT_CONST
# define STARTAPPLICATION_DUMMY_STATEMENT_CONST(v)  /* PRQA S 3453 */ /* MD_MSR_19.7 */  /* /MICROSAR/VTT/VTTvSet/vSetGeneral/vSetDummyStatementKind */
#endif
/**********************************************************************************************************************
  LOCAL DATA TYPES
**********************************************************************************************************************/
/* Represents Set-/Reset-Action of DEM Monitor event */
typedef enum { STARTAPPLICATION_DIAG_SETEVENTTOPASSED = 0, STARTAPPLICATION_DIAG_SETEVENTTOFAILED = 1, STARTAPPLICATION_DIAG_RESETCOUNTER = 2 } StartApplicationEnumDiagEventType;
/* Represents all supported return codes which are transmitted by DUT via TX control signal */
typedef enum { STARTAPPLICATION_RETURN_CODE_OK = 0, STARTAPPLICATION_RETURN_CODE_ERROR = 1, STARTAPPLICATION_RETURN_CODE_UNKNOWN_COMPONENT = 2, STARTAPPLICATION_RETURN_CODE_PENDING = 3 } StartApplication_EnumCtrlReturnCodeType;
/* Represents the Security use case specific commands */
typedef enum { STARTAPPLICATION_SECURITY_COMMAND_GETDECKEY = 0, STARTAPPLICATION_SECURITY_COMMAND_GETENCKEY = 1, STARTAPPLICATION_SECURITY_COMMAND_SETDECKEY = 2, STARTAPPLICATION_SECURITY_COMMAND_SETENCKEY = 3, STARTAPPLICATION_SECURITY_COMMAND_REPLY = 4, STARTAPPLICATION_SECURITY_COMMAND_DECRYPTANDENCRYPT = 5, STARTAPPLICATION_SECURITY_COMMAND_GETMACKEY = 6, STARTAPPLICATION_SECURITY_COMMAND_SETMACKEY = 7, STARTAPPLICATION_SECURITY_COMMAND_MACVERIFY = 8, STARTAPPLICATION_SECURITY_COMMAND_MACGENERATE = 9 } StartApplication_EnumSecurityCommandType;

/**********************************************************************************************************************
  LOCAL DATA PROTOTYPES
**********************************************************************************************************************/
#define StartApplication_START_SEC_CONST_UNSPECIFIED
#include "StartApplication_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_19.1 */

CONST(uint8, StartApplication_CONST) StartApplication_SecOCKey[] = { 0x29, 0x4C, 0xA7, 0x96, 0x15, 0x64, 0x22, 0xA6, 0x62, 0xC5, 0x53, 0x61, 0xE8, 0x41, 0xF9, 0xEB };

#define StartApplication_STOP_SEC_CONST_UNSPECIFIED
//#include "StartApplicatG_uint8_startapplication_active114 ion_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_19.1 */

#include "StartApplication_MemMap.h"

#define StartApplication_START_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

static VAR(uint64, StartApplication_VAR) G_uint64_startapplication_time = 0U;

#define StartApplication_STOP_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

#define FIVE_SEC_COUNT_1000MS 5U

#define StartApplication_START_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

VAR(uint8, StartApplication_VAR) G_uint8_startapplication_active114 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_expected   = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_counter5sec = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_active = 0u;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_deactive = 0U;

#define StartApplication_STOP_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"


/**********************************************************************************************************************
 *  LOCAL FUNCTION PROTOTYPES
 *********************************************************************************************************************/
#define StartApplication_START_SEC_CODE
#include "StartApplication_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_19.1 */

STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_SendCtrl(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_SendData(void);
STARTAPPLICATION_LOCAL FUNC(uint8, StartApplication_CODE) StartApplication_ReadData(void);
STARTAPPLICATION_LOCAL FUNC(uint8, StartApplication_CODE) StartApplication_ReadCtrl(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_CalculateRxData(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_CalculateTxData(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_RXTX_Cyclic(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_ReadRxData(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_TXONLY_Cyclic(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_WriteTxData(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_DIAG_Cyclic(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_DIAG_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxDataBuffer);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_XCP_Cyclic(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_Cyclic(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxDataBuffer);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_DetermineTxCtrlSignal(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_DetermineTxDataSignal(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_OnDataRec_RxCtrl(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_JobFinished(VAR(NvM_ServiceIdType, AUTOMATIC) ServiceId, VAR(NvM_RequestResultType, AUTOMATIC) JobResult, VAR(uint8, AUTOMATIC) blockId);
STARTAPPLICATION_LOCAL FUNC(P2VAR(EnumMEM_BlockStateType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR), StartApplication_CODE) StartApplication_MEM_GetBlockStatePim(VAR(uint8, AUTOMATIC) blockId);
STARTAPPLICATION_LOCAL FUNC(P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR), StartApplication_CODE) StartApplication_MEM_GetDataBufferPim(VAR(uint8, AUTOMATIC) blockId);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_WriteBlock(VAR(uint8, AUTOMATIC) blockId, VAR(uint8, AUTOMATIC) dataValue);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_RequestComMode(uint8 channel, ComM_ModeType comMode);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_RequestComMUser(uint8 user);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_SetActiveComMUser(uint8 channel);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_GetCurrentComMode(uint8 channel, ComM_ModeType* comMode);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_OnDataRec_RxData(uint8 rxDataBuffer);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_DetermineTxCtrlSignal(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_HandleActiveChannel(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_HandleInactiveChannels(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_DetermineTxDataSignal(void);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_HandleCheckpoint(void);
STARTAPPLICATION_LOCAL FUNC(boolean, StartApplication_CODE) StartApplication_SecOC_IsFreshnessValueIdSupported(uint16 freshnessValueId);
STARTAPPLICATION_LOCAL FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_Local_GetRxFreshness(P2CONST(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) truncatedFreshnessValue, uint32 truncatedFreshnessValueLength, P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue, P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength);
STARTAPPLICATION_LOCAL FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_Local_GetTxFreshness(uint16 freshnessValueId, P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue, P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetDecryptionKey(P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetEncryptionKey(P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetDecryptionKey(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetEncryptionKey(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_DecryptAndEncryptData(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetMACKey(P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetMACKey(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_MacVerify(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_MacGenerate(P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData, P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData);
static FUNC(void, StartApplication_CODE) VoidFUNC_MonitorMsg300Series(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_MonitorCANFDReception(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_ControlTxByMsg301(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Request_ComM_Mode(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Start_Communication(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Update1SecCounter(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_UpdateMsg300TimeoutStatus(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_UpdateComModeStatus(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_UpdateBusOffStatus(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_TriggerMsg127_On301Change(void);
FUNC(void, StartApplication_CODE) Msg300_RxNotification(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Trigger_EventMsgs_On_112(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_BusOff_SYS_REQ_019(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Start_Communication_check(void);
extern void VoidFUNC_My_RxIndication(PduIdType RxPduId, const PduInfoType* PduInfoPtr);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_cases(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_NO(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_SILENT(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_FULL(void);
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_Invalid_State(void);
void App_BusOffHandler(uint8 ControllerId);
/**********************************************************************************************************************
 *  RUNNABLES
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_Init
 * Description: Called during startup
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_Init(void)
{
    *Rte_Pim_ActiveComponent() = STARTAPPLICATION_ACTIVE_COMPONENT_WDG;
    *Rte_Pim_Uptime() = 0u;
    *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
    *Rte_Pim_TxDataSigValue() = 0;
    *Rte_Pim_COM_RxSigValue0() = 0;
    *Rte_Pim_COM_TxSigValue0() = 0;
    *Rte_Pim_COM_RxSigValue1() = 0;
    *Rte_Pim_COM_TxSigValue1() = 0;
    *Rte_Pim_COM_RxSigValue2() = 0;
    *Rte_Pim_COM_TxSigValue2() = 0;
    *Rte_Pim_COM_RxSigValue3() = 0;
    *Rte_Pim_COM_TxSigValue3() = 0;
    *Rte_Pim_COM_RxDataControlCommunicationBuffer() = 0;

    /*
     * Set Keys for SecOC PDUs
     * WARNING: Predefined values on start up are used here for demo purposes only. NEVER do this in SWCs used on production ECUs.
     */
    (void)Rte_Call_PpCsmKeyManagement_StartApplication_CsmKey_KeyElementSet(1, StartApplication_SecOCKey, 16);
    (void)Rte_Call_PpCsmKeyManagement_StartApplication_CsmKey_KeySetValid();

    /*
     * Initialize Tx freshnessValues
     * WARNING: Predefined values on start up are used here for demo purposes only. NEVER do this in SWCs used on production ECUs.
     */
    *Rte_Pim_SecOCTxFreshnessValue0() = 0;

    *Rte_Pim_NM_ActiveComMChannel() = STARTAPPLICATION_NM_COMM_CHANNEL_INVALID;
    *Rte_Pim_NM_BusSleepModeTimer() = 0u;
    *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_EXTERN;
    *Rte_Pim_NM_ActiveChannelHasFullComRequest() = FALSE;
    *Rte_Pim_NM_ActiveComMUsers() = 0u;

    *Rte_Pim_WDG_AliveCycle() = 1u;
    *Rte_Pim_WDG_AliveTimer() = 0u;

    *Rte_Pim_MEM_ActiveBlock() = 0u;
    *Rte_Pim_MEM_DataBuffer1() = 0xFFu;
    *Rte_Pim_MEM_DataBuffer2() = 0xFFu;
    *Rte_Pim_MEM_BlockState1() = MEM_STATE_UNKNOWN;
    *Rte_Pim_MEM_BlockState2() = MEM_STATE_UNKNOWN;

    *Rte_Pim_DIAG_LastRxData() = STARTAPPLICATION_INVALID_SIGNAL_VALUE;

    *Rte_Pim_XcpPimDownload() = 0u;
    *Rte_Pim_XcpPimUpload() = 0u;

    /* Request full communication for all ComM Users */
    (void)Rte_Call_UR_CN_FlexRay_oChannel_A_8b187a93_RequestComMode (COMM_FULL_COMMUNICATION);
    (void)Rte_Call_UR_CN_LIN00_0a7bdc9c_RequestComMode (COMM_FULL_COMMUNICATION);
    (void)Rte_Call_UR_CN_CAN_52ce3533_RequestComMode (COMM_FULL_COMMUNICATION);
    (void)Rte_Call_UR_MyECU_EEI_V10_NM_507fc7ae_RequestComMode (COMM_FULL_COMMUNICATION);
    (void)Rte_Call_UR_MyECU_EEI_U_2cc5e3dc_RequestComMode (COMM_FULL_COMMUNICATION);
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           <USERBLOCK StartApplication_Init>
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           </USERBLOCK>
 *********************************************************************************************************************/

} /* PRQA S 6050 */ /* MD_StartApplication_STCAL_6050 */

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_Cyclic10ms
 * Description: Called every 0.01 seconds
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_Cyclic10ms(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    if(STARTAPPLICATION_ACTIVE_COMPONENT_WDG == *Rte_Pim_ActiveComponent())
    {
        StartApplication_WDG_HandleCheckpoint();
    }
    else
    {
        (void)Rte_Call_PpAliveWdgMSupervisedEntity_StartApplication_CheckpointReached(STARTAPPLICATION_WDG_CHECKPOINT_ID);
    }
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_Cyclic1000ms
 * Description: Called every 1.0 seconds
 *
 *********************************************************************************************************************/

FUNC(void, StartApplication_CODE) StartApplication_Cyclic1000ms(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    if(*Rte_Pim_Uptime() < 255)
    {
        (*Rte_Pim_Uptime())++;
    }
    
    /* ================= STATE LOGIC ================= */
    if (G_uint8_startapplication_active == 1U)
    {
        if (G_uint8_startapplication_counter5sec >= FIVE_SEC_COUNT_1000MS )
        {
            VoidFUNC_Validate_Comm_States_cases();
            G_uint8_startapplication_counter5sec = 0U;
        }
        else
        {
            G_uint8_startapplication_counter5sec++;
        }
    }
    else
    {
        // [1] No action required
    }

    /* ================= START COMM ================= */
    VoidFUNC_Start_Communication();
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_Cyclic1ms
 * Description: Called every 0.001 seconds
 *
 *********************************************************************************************************************/


FUNC(void, StartApplication_CODE) StartApplication_Cyclic1ms(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    /* nothing to be done cyclically every 1 ms */
    G_uint64_startapplication_time++;
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_Cyclic250ms
 * Description: Called every 0.25 seconds
 *
 *********************************************************************************************************************/
static uint8 G_uint8_startapplication_counter250ms = 0U;
static uint8 G_uint8_startapplication_noCommCheck = 0U;
#define STARTAPPLICATION_TIMEOUT_LIMIT_10S 40U
 FUNC(void, StartApplication_CODE) StartApplication_Cyclic250ms(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    switch(*Rte_Pim_ActiveComponent())
    {
        case STARTAPPLICATION_ACTIVE_COMPONENT_COM_RXTX:
        {
            StartApplication_COM_RXTX_Cyclic();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_COM_TXONLY:
        {
            StartApplication_COM_TXONLY_Cyclic();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_MEM:
        {
            StartApplication_MEM_Cyclic();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_DIAG:
        {
            StartApplication_DIAG_Cyclic();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_NM:
        {
            StartApplication_NM_HandleActiveChannel();
            StartApplication_NM_DetermineTxCtrlSignal();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_WDG:
        {
            StartApplication_WDG_DetermineTxDataSignal();
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_XCP:
        {
            StartApplication_XCP_Cyclic();
            break;
        }
        default:
        {
            break;
        }
    }

    StartApplication_NM_HandleInactiveChannels();
    if((*Rte_Pim_ActiveComponent() != STARTAPPLICATION_ACTIVE_COMPONENT_COM_RXTX)
      && (*Rte_Pim_ActiveComponent() != STARTAPPLICATION_ACTIVE_COMPONENT_COM_TXONLY))
    {
        StartApplication_SendData();
        StartApplication_SendCtrl();
    }

/* ================= PERIODIC EXECUTION ================= */

    VoidFUNC_Request_ComM_Mode();
    VoidFUNC_Start_Communication_check();

    if (G_uint8_startapplication_counter250ms >= STARTAPPLICATION_TIMEOUT_LIMIT_10S)
    {
        /* Execute every 10 seconds */

        VoidFUNC_MonitorMsg300Series();
        VoidFUNC_MonitorCANFDReception();
        VoidFUNC_ControlTxByMsg301();
        VoidFUNC_Update1SecCounter();
        VoidFUNC_UpdateMsg300TimeoutStatus();
        VoidFUNC_UpdateComModeStatus();
        VoidFUNC_UpdateBusOffStatus();
        VoidFUNC_TriggerMsg127_On301Change();
        VoidFUNC_Trigger_EventMsgs_On_112();
        VoidFUNC_Validate_Comm_States();
        VoidFUNC_Validate_BusOff_SYS_REQ_019();

        /* Reset counter */
        // G_uint8_startapplication_counter250ms = 0U;
    }
    else
    {
        G_uint8_startapplication_counter250ms++;
    }

} /* PRQA S 6050 */ /* MD_StartApplication_STCAL_6050 */
/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_DIAG_ConditionCheckRead
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_DIAG_ConditionCheckRead(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) ErrorCode) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *ErrorCode = E_OK;
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_DIAG_DcmReadData
 *
 *********************************************************************************************************************/
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
FUNC(void, StartApplication_CODE)StartApplication_DIAG_DcmReadData(P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) Data) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# else
FUNC(void, StartApplication_CODE)StartApplication_DIAG_DcmReadData(P2VAR(Dcm_Data2ByteType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) Data) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# endif /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
    Data[0] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DcmReadData_IrvOccuranceCounterDid() >> 8);
    Data[1] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DcmReadData_IrvOccuranceCounterDid() & 0xFF);
# else
    (*Data)[0] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DcmReadData_IrvOccuranceCounterDid() >> 8);
    (*Data)[1] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DcmReadData_IrvOccuranceCounterDid() & 0xFF);
# endif
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_DIAG_DcmWriteData
 *
 *********************************************************************************************************************/
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
FUNC(void, StartApplication_CODE)StartApplication_DIAG_DcmWriteData(P2CONST(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) Data, P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) ErrorCode) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# else
FUNC(void, StartApplication_CODE) StartApplication_DIAG_DcmWriteData(P2CONST(Dcm_Data2ByteType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) Data, P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) ErrorCode) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# endif /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
    Rte_IrvWrite_StartApplication_DIAG_DcmWriteData_IrvOccuranceCounterDid((uint16)(((uint16)Data[0] << 8) | (Data[1] & 0xFF)));
# else
    Rte_IrvWrite_StartApplication_DIAG_DcmWriteData_IrvOccuranceCounterDid((uint16)(((uint16)(*Data)[0] << 8) | ((*Data)[1] & 0xFF)));
# endif
    *ErrorCode = E_OK;
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_DIAG_DemReadData
 *
 *********************************************************************************************************************/
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
FUNC(void, StartApplication_CODE)StartApplication_DIAG_DemReadData(P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) Data) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# else
FUNC(void, StartApplication_CODE)StartApplication_DIAG_DemReadData(P2VAR(Dcm_Data2ByteType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) Data) /* PRQA S 0850 */ /* MD_MSR_19.8 */
# endif /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
# ifdef RTE_PTR2ARRAYBASETYPE_PASSING
    Data[0] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DemReadData_IrvOccuranceCounterDid() >> 8);
    Data[1] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DemReadData_IrvOccuranceCounterDid() & 0xFF);
# else
    (*Data)[0] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DemReadData_IrvOccuranceCounterDid() >> 8);
    (*Data)[1] = (uint8) (Rte_IrvRead_StartApplication_DIAG_DemReadData_IrvOccuranceCounterDid() & 0xFF);
# endif
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_MEM_JobFinished_StartApplication_NvMBlock1
 * Description: Called by NvM BSW Module if a job for the StartApplication NvM block was processed
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_MEM_JobFinished_StartApplication_NvMBlock1(VAR(NvM_ServiceIdType, AUTOMATIC) ServiceId, VAR(NvM_RequestResultType, AUTOMATIC) JobResult) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    StartApplication_MEM_JobFinished(ServiceId, JobResult, STARTAPPLICATION_MEM_BLOCK_ID_BLOCK1);
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_MEM_JobFinished_StartApplication_NvMBlock2
 * Description: Called by NvM BSW Module if a job for the StartApplication NvM block was processed
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_MEM_JobFinished_StartApplication_NvMBlock2(VAR(NvM_ServiceIdType, AUTOMATIC) ServiceId, VAR(NvM_RequestResultType, AUTOMATIC) JobResult) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    StartApplication_MEM_JobFinished(ServiceId, JobResult, STARTAPPLICATION_MEM_BLOCK_ID_BLOCK2);
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_OnDataRec_RxCtrl
 * Description: the value of the ctrl rx signal determines which use case is active
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_OnDataRec_RxCtrl(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 channel;
    uint8 rxCtrlBuffer = StartApplication_ReadCtrl();
    if(*Rte_Pim_ActiveComponent() == (EnumActiveComponentType)rxCtrlBuffer)
    {
        return;
    }
    switch((EnumActiveComponentType)rxCtrlBuffer)
    {
        case STARTAPPLICATION_ACTIVE_COMPONENT_COM_RXTX:
        case STARTAPPLICATION_ACTIVE_COMPONENT_COM_TXONLY:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_MEM:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            StartApplication_MEM_OnDataRec_RxCtrl();
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_DIAG:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_DIAG_LastRxData() = STARTAPPLICATION_INVALID_SIGNAL_VALUE;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            (void)Rte_Call_PpDemOpCycle_PowerCycle_SetOperationCycleState (DEM_CYCLE_STATE_START);
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_NM:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_WDG:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_XCP:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_SECURITY:
        {
            *Rte_Pim_ActiveComponent() = (EnumActiveComponentType)rxCtrlBuffer;
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_OK;
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_INVALID:
        {
            /* [1] No action required */
            break;
        }
        default:
        {
            *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_RETURN_CODE_UNKNOWN_COMPONENT;
            break;
        }
    }
    /* Switch the test application state of all channels to the init state NM_APPL_STATE_FULL_COMM_EXTERN */
    for (channel=0; channel<STARTAPPLICATION_NM_NUMBER_OF_CHANNELS; channel++)
    {
        *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_EXTERN;
    }
    StartApplication_SendCtrl();

} /* PRQA S 2006, 6030 */ /* MD_MSR_14.7, MD_MSR_STCYC */

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_OnDataRec_RxData
 * Description: handle received data dependent on the active use case
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_OnDataRec_RxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 rxDataBuffer = StartApplication_ReadData();
    if(rxDataBuffer == STARTAPPLICATION_INVALID_SIGNAL_VALUE)
    {
        return;
    }
    switch(*Rte_Pim_ActiveComponent())
    {
        case STARTAPPLICATION_ACTIVE_COMPONENT_MEM:
        {
            StartApplication_MEM_OnDataRec_RxData(rxDataBuffer);
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_DIAG:
        {
            StartApplication_DIAG_OnDataRec_RxData(rxDataBuffer);
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_NM:
        {
            StartApplication_NM_OnDataRec_RxData(rxDataBuffer);
            break;
        }
        case STARTAPPLICATION_ACTIVE_COMPONENT_WDG:
        {
            StartApplication_WDG_OnDataRec_RxData(rxDataBuffer);
            break;
        }
        default:
        {
            break;
        }
    }

} /* PRQA S 2006 */ /* MD_MSR_14.7 */

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplication_OnDataRec_RxLargeData
 * Description: handle received rx large data dependent on the active use case
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplication_OnDataRec_RxLargeData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    DtLargeDataControlCommunicationDataElementType rxLargeDataBuffer = { .Value = { 0 }, .Length = 0 };
    DtLargeDataControlCommunicationDataElementType txLargeDataBuffer = { .Value = { 0 }, .Length = 0 };
    StartApplication_EnumSecurityCommandType command;
    uint16 length;
    Std_ReturnType retVal = Rte_Receive_PpRxLargeData_DeLargeDataControlCommunication(&rxLargeDataBuffer);
    command = rxLargeDataBuffer.Value[0];
    length = rxLargeDataBuffer.Length;
    if ( (retVal != RTE_E_OK) || (length == 0) )
    {
        return;
    }
    switch (*Rte_Pim_ActiveComponent())
    {
        case STARTAPPLICATION_ACTIVE_COMPONENT_SECURITY:
        {
            if (command == STARTAPPLICATION_SECURITY_COMMAND_GETDECKEY)
            {
                StartApplication_Security_GetDecryptionKey(&txLargeDataBuffer);
            }
            else if (command == STARTAPPLICATION_SECURITY_COMMAND_GETENCKEY)
            {
                StartApplication_Security_GetEncryptionKey(&txLargeDataBuffer);
            }
            else if ( (command == STARTAPPLICATION_SECURITY_COMMAND_SETDECKEY) && (length >= STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE) )
            {
                StartApplication_Security_SetDecryptionKey(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            else if ( (command == STARTAPPLICATION_SECURITY_COMMAND_SETENCKEY) && (length >= STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE) )
            {
                StartApplication_Security_SetEncryptionKey(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            else if (command == STARTAPPLICATION_SECURITY_COMMAND_REPLY)
            {
                /* This case handles the simple reply scenario where nothing is done with the data. */
                txLargeDataBuffer = rxLargeDataBuffer;
            }
            else if (command == STARTAPPLICATION_SECURITY_COMMAND_DECRYPTANDENCRYPT)
            {
                StartApplication_Security_DecryptAndEncryptData(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            else if (command == STARTAPPLICATION_SECURITY_COMMAND_GETMACKEY)
            {
                StartApplication_Security_GetMACKey(&txLargeDataBuffer);
            }
            else if ( (command == STARTAPPLICATION_SECURITY_COMMAND_SETMACKEY) && (length >= STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE) )
            {
                StartApplication_Security_SetMACKey(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            else if ( (command == STARTAPPLICATION_SECURITY_COMMAND_MACVERIFY) && (length >= STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE) )
            {
                StartApplication_Security_MacVerify(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            else if (command == STARTAPPLICATION_SECURITY_COMMAND_MACGENERATE)
            {
                StartApplication_Security_MacGenerate(&rxLargeDataBuffer, &txLargeDataBuffer);
            }
            break;
        }
        default:
        {
            break;
        }
    }
    Rte_Send_PpTxLargeData_DeLargeDataControlCommunication(&txLargeDataBuffer);
}

/**********************************************************************************************************************
*
* Runnable Entity Name: StartApplication_SecOC_FreshnessManagement_GetRxFreshness
* Description: Called by SecOC before AuthInfo calculation when a SecOC PDU was received.
*              We always use the received freshness as freshnessValue.
* WARNING: Accepting every received freshnessValue is used here for demo purposes only.
*          NEVER do this in SWCs used on production ECUs.
*
*********************************************************************************************************************/
#ifdef RTE_PTR2ARRAYBASETYPE_PASSING
FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_FreshnessManagement_GetRxFreshness(
    uint16 freshnessValueId,
    P2CONST(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) truncatedFreshnessValue,
    uint32 truncatedFreshnessValueLength,
    uint16 authVerifyAttempts,
    P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue,
    P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
#else
FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_FreshnessManagement_GetRxFreshness(
    uint16 freshnessValueId,
    P2CONST(freshnessValueType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) truncatedFreshnessValue,
    uint32 truncatedFreshnessValueLength,
    uint16 authVerifyAttempts,
    P2VAR(freshnessValueType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue,
    P2VAR(freshnessValueLengthType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
#endif
{
    Std_ReturnType result = RTE_E_PiFreshnessManagement_E_NOT_OK;
    boolean freshnessValueIdSupported = StartApplication_SecOC_IsFreshnessValueIdSupported(freshnessValueId);

    if (freshnessValueIdSupported == TRUE)
    {
#ifdef RTE_PTR2ARRAYBASETYPE_PASSING
        result = StartApplication_SecOC_Local_GetRxFreshness(truncatedFreshnessValue, truncatedFreshnessValueLength, freshnessValue, freshnessValueLength);
#else
        result = StartApplication_SecOC_Local_GetRxFreshness(*truncatedFreshnessValue, truncatedFreshnessValueLength, *freshnessValue, *freshnessValueLength);
#endif
    }

    STARTAPPLICATION_DUMMY_STATEMENT(authVerifyAttempts);

    return result;
}

/**********************************************************************************************************************
*
* Runnable Entity Name: StartApplication_SecOC_FreshnessManagement_GetTxFreshness
* Description: Called by SecOC before AuthInfo calculation when a SecOC PDU shall be transmitted.
*              The freshnessValue for AuthInfo calculation is limited to truncatedFreshnessValue.
* WARNING: For AuthInfo calculation this implementation sets only the first byte of the freshnessValue.
*          NEVER do this in SWCs used on production ECUs.
*
*********************************************************************************************************************/
#ifdef RTE_PTR2ARRAYBASETYPE_PASSING
FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_FreshnessManagement_GetTxFreshness(
    uint16 freshnessValueId,
    P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue,
    P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
#else
FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_FreshnessManagement_GetTxFreshness(
    uint16 freshnessValueId,
    P2VAR(freshnessValueType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue,
    P2VAR(freshnessValueLengthType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
#endif
{
    Std_ReturnType result;

#ifdef RTE_PTR2ARRAYBASETYPE_PASSING
    result = StartApplication_SecOC_Local_GetTxFreshness(freshnessValueId, freshnessValue, freshnessValueLength);
#else
    result = StartApplication_SecOC_Local_GetTxFreshness(freshnessValueId, *freshnessValue, *freshnessValueLength);
#endif

    return result;
}

/**********************************************************************************************************************
 *  LOCAL FUNCTIONS
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *  START OF FUNCTIONS FOR INTER ECU COMMUNICATION
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_SendCtrl(void)
{
    (void)Rte_Write_PpTxCtrl_DeGeneric(*Rte_Pim_TxCtrlSigValue());
}

STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_SendData(void)
{
    (void)Rte_Write_PpTxData_DeGeneric(*Rte_Pim_TxDataSigValue());
}

STARTAPPLICATION_LOCAL FUNC(uint8, StartApplication_CODE) StartApplication_ReadData(void)
{
    uint8 result = 0;
    (void)Rte_Read_PpRxData_DeGeneric(&result);
    return result;
}

STARTAPPLICATION_LOCAL FUNC(uint8, StartApplication_CODE) StartApplication_ReadCtrl(void)
{
    uint8 result = 0;
    (void)Rte_Read_PpRxCtrl_DeGeneric(&result);
    return result;
}

/**********************************************************************************************************************
 *  END OF FUNCTIONS FOR INTER ECU COMMUNICATION
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_SecOC_IsFreshnessValueIdSupported
 * Description: Verifies if the freshnessValueId is supported/configured.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(boolean, StartApplication_CODE) StartApplication_SecOC_IsFreshnessValueIdSupported(
    uint16 freshnessValueId) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    boolean isFreshnessValueIdSupported = FALSE;

    /* 0 is the freshnessValueId of msg_SecOC_MyECU_Rx_oCAN */
    if ( (freshnessValueId == 0) )
    {
        isFreshnessValueIdSupported = TRUE;
    }

    return isFreshnessValueIdSupported;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_SecOC_Local_GetRxFreshness
 * Description: Copies the truncatedFreshnessValue to the freshnessValue.
 *              Unused bits are ignored because both truncatedFreshnessValue and freshnessValue remain '0' all the time.
 * WARNING: Accepting every received freshnessValue is used here for demo purposes only.
 *          Copying of truncatedFreshnessValue to freshnessValue without considering
 *          bit size is used here for demo purpose only.
 *          NEVER do this in SWCs used on production ECUs.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_Local_GetRxFreshness(
    P2CONST(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_DATA) truncatedFreshnessValue,
    uint32 truncatedFreshnessValueLength,
    P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue,
    P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Std_ReturnType result = RTE_E_PiFreshnessManagement_E_NOT_OK;

    if (truncatedFreshnessValueLength <= (*freshnessValueLength))
    {
        uint32 truncatedFreshnessValueLengthInBytes = ((truncatedFreshnessValueLength + 7) >> 3);
        uint32 freshnessValueLengthInBytes = (((*freshnessValueLength) + 7) >> 3);
        uint32_least index;

        /* Copy relevant bytes of truncatedFreshnessValue to the freshnessValue
         * Higher bits of freshnessValue and truncatedFreshnessValue are unused (remain '0') all the time
         */
        for (index = 0; index < truncatedFreshnessValueLengthInBytes; index++)
        {
            /* truncatedFreshnessValue is zero for unused bits, therefore no mask necessary in this demo */
            freshnessValue[freshnessValueLengthInBytes - truncatedFreshnessValueLengthInBytes + index] = truncatedFreshnessValue[index];
        }

        result = RTE_E_PiFreshnessManagement_E_OK;
    }

    return result;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_SecOC_Local_GetTxFreshness
 * Description: Called by StartApplication_SecOC_FreshnessManagement_GetTxFreshness to generate the freshnessValue
 * WARNING: For AuthInfo calculation this implementation sets only the first byte of the freshnessValue.
 *          NEVER do this in SWCs used on production ECUs.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(Std_ReturnType, StartApplication_CODE) StartApplication_SecOC_Local_GetTxFreshness(uint16 freshnessValueId, P2VAR(uint8, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValue, P2VAR(uint32, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR) freshnessValueLength) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Std_ReturnType result = RTE_E_PiFreshnessManagement_E_NOT_OK;
    uint32 freshnessValueLengthInBytes = (((*freshnessValueLength) + 7u) >> 3u);

    if(freshnessValueLengthInBytes > 0u)
    {
        switch (freshnessValueId)
        {
            case 0: /* FreshnessValueId of msg_SecOC_MyECU_Tx_oCAN */
            {
                /* Increase sender freshnessValue and handle wrap around based on actual bit size */
                *Rte_Pim_SecOCTxFreshnessValue0() = (*Rte_Pim_SecOCTxFreshnessValue0() < 255u) ? *Rte_Pim_SecOCTxFreshnessValue0() + 1u : 0u;
                /* Fill first byte of 32 bit freshnessValue since application freshness counter is limited to 8 bit */
                /* freshnessValue is zero for unused bits, therefore no mask necessary in this demo */
                freshnessValue[freshnessValueLengthInBytes - 1u] = *Rte_Pim_SecOCTxFreshnessValue0();
                /* Higher 24 bits of 32 bit freshnessValue are unused (remain '0' all the time) */
                result = RTE_E_PiFreshnessManagement_E_OK;
                break;
            }
            default:
            {
                break;
            }
        }
    }
    else
    {
        result = RTE_E_PiFreshnessManagement_E_OK;
    }

    return result;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_CalculateRxData
 * Description: Calculate a substitute value for the RX signals with the same algorithm as the Tester based on the current value of the RxData signal.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_CalculateRxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 rxDataBuffer;
    rxDataBuffer = StartApplication_ReadData();
    if (rxDataBuffer != STARTAPPLICATION_INVALID_SIGNAL_VALUE)
    {
        *Rte_Pim_COM_RxDataControlCommunicationBuffer() = rxDataBuffer;
    }
    *Rte_Pim_COM_RxSigValue0() = *Rte_Pim_COM_RxDataControlCommunicationBuffer();  /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_RxSigValue1() = *Rte_Pim_COM_RxDataControlCommunicationBuffer();  /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_RxSigValue2() = *Rte_Pim_COM_RxDataControlCommunicationBuffer();  /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_RxSigValue3() = *Rte_Pim_COM_RxDataControlCommunicationBuffer()*0x100;/* Scale uint8 [0 ... 0xff] to uint16 [0 ... 0xffff] */
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_CalculateTxData
 * Description: Calculate the value of the Tx signals based on the current value of the corresponding Rx signals.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_CalculateTxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *Rte_Pim_COM_TxSigValue0() = *Rte_Pim_COM_RxSigValue0();                       /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_TxSigValue1() = *Rte_Pim_COM_RxSigValue1();                       /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_TxSigValue2() = *Rte_Pim_COM_RxSigValue2();                       /* Scale uint8 [0 ... 0xff] to uint8 [0 ... 0xff] */
    *Rte_Pim_COM_TxSigValue3() = *Rte_Pim_COM_RxSigValue3();                       /* Scale uint16 [0 ... 0xffff] to uint16 [0 ... 0xffff] */
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_RXTX_Cyclic
 * Description: Called by StartApplication_Cyclic250ms runnable if COM RxTx use case is active
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_RXTX_Cyclic(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    StartApplication_COM_ReadRxData();
    StartApplication_COM_CalculateTxData();
    StartApplication_COM_WriteTxData();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_ReadRxData
 * Description: Read the current value of the RX signals from the sender/receiver ports
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_ReadRxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    (void)Rte_Read_PpSignal_MyECU_SecOC_Rx1_omsg_SecOC_MyECU_Rx_oCAN_985386a6_Rx_DeSignal_MyECU_SecOC_Rx1_omsg_SecOC_MyECU_Rx_oCAN_985386a6_Rx(Rte_Pim_COM_RxSigValue0());
    (void)Rte_Read_PpSignal_StartAppl_RxData_MyECU_omsg_StartAppl_Rx_MyECU_oCAN_315f9453_Rx_DeSignal_StartAppl_RxData_MyECU_omsg_StartAppl_Rx_MyECU_oCAN_315f9453_Rx(Rte_Pim_COM_RxSigValue1());
    (void)Rte_Read_PpSig_StartAppl_LinData_Rx_oFrame_LinTr_Slave1_oLIN00_149fe319_Rx_DeSig_StartAppl_LinData_Rx_oFrame_LinTr_Slave1_oLIN00_149fe319_Rx(Rte_Pim_COM_RxSigValue2());
    (void)Rte_Read_PpStartAppl_Fr_BothECU_RX_Data_oPDU_Fr_StartAppl_BothECU_RX_052b6b3f_Rx_DeStartAppl_Fr_BothECU_RX_Data_oPDU_Fr_StartAppl_BothECU_RX_052b6b3f_Rx(Rte_Pim_COM_RxSigValue3());
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_TXONLY_Cyclic
 * Description: Called by StartApplication_Cyclic250ms runnable if COM TxOnly use case is active
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_TXONLY_Cyclic(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    StartApplication_COM_CalculateRxData();
    StartApplication_COM_CalculateTxData();
    StartApplication_COM_WriteTxData();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_COM_WriteTxData
 * Description: Write the current value of the TX signals from the sender/receiver ports
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_COM_WriteTxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    (void)Rte_Write_PpSignal_MyECU_SecOC_Tx1_omsg_SecOC_MyECU_Tx_oCAN_fe3fbdd2_Tx_DeSignal_MyECU_SecOC_Tx1_omsg_SecOC_MyECU_Tx_oCAN_fe3fbdd2_Tx(*Rte_Pim_COM_TxSigValue0());
    (void)Rte_Write_PpSignal_StartAppl_TxData_MyECU_omsg_StartAppl_Tx_MyECU_oCAN_8c58228b_Tx_DeSignal_StartAppl_TxData_MyECU_omsg_StartAppl_Tx_MyECU_oCAN_8c58228b_Tx(*Rte_Pim_COM_TxSigValue1());
    (void)Rte_Write_PpSig_StartAppl_LinData_Tx_oFrame_LinTr_MyECU_oLIN00_d383dc6b_Tx_DeSig_StartAppl_LinData_Tx_oFrame_LinTr_MyECU_oLIN00_d383dc6b_Tx(*Rte_Pim_COM_TxSigValue2());
    (void)Rte_Write_PpStartAppl_Fr_MyECU_TX_Data_oPDU_Fr_StartAppl_MyECU_TX_6a5990c2_Tx_DeStartAppl_Fr_MyECU_TX_Data_oPDU_Fr_StartAppl_MyECU_TX_6a5990c2_Tx(*Rte_Pim_COM_TxSigValue3());
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_DIAG_Cyclic
 * Description: Called by StartApplication_Cyclic250ms runnable if DIAG use case is active
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_DIAG_Cyclic(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *Rte_Pim_TxDataSigValue() = (uint8) Rte_IrvRead_StartApplication_Cyclic250ms_IrvOccuranceCounterDid();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_DIAG_OnDataRec_RxData
 * Description: Called by StartApplication_OnDataRec_RxData runnable if DIAG use case is active
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_DIAG_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxDataBuffer) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    if( *Rte_Pim_DIAG_LastRxData() != rxDataBuffer )
    {
        *Rte_Pim_DIAG_LastRxData() = rxDataBuffer;
        switch ( (StartApplicationEnumDiagEventType) (rxDataBuffer & 0x03) ) /* use last two bits only */
        {
            case STARTAPPLICATION_DIAG_SETEVENTTOPASSED:
            {
                VAR(uint16, RTE_VAR_NOINIT) tempCounter;
                (void)Rte_Call_PpDiagnosticMonitor_DEM_EVENT_StartApplication_SetEventStatus(DEM_EVENT_STATUS_PASSED);
                tempCounter = Rte_IrvRead_StartApplication_OnDataRec_RxData_IrvOccuranceCounterDid();
                tempCounter++;
                Rte_IrvWrite_StartApplication_OnDataRec_RxData_IrvOccuranceCounterDid(tempCounter);
                break;
            }
            case STARTAPPLICATION_DIAG_SETEVENTTOFAILED:
            {
                VAR(uint16, RTE_VAR_NOINIT) tempCounter;
                (void)Rte_Call_PpDiagnosticMonitor_DEM_EVENT_StartApplication_SetEventStatus(DEM_EVENT_STATUS_FAILED);
                tempCounter = Rte_IrvRead_StartApplication_OnDataRec_RxData_IrvOccuranceCounterDid();
                tempCounter++;
                Rte_IrvWrite_StartApplication_OnDataRec_RxData_IrvOccuranceCounterDid(tempCounter);
                break;
            }
            case STARTAPPLICATION_DIAG_RESETCOUNTER:
            {
                Rte_IrvWrite_StartApplication_OnDataRec_RxData_IrvOccuranceCounterDid(0);
                break;
            }
            default: break;
        }
    }

}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_XCP_Cyclic
 * Description: Called by StartApplication_Cyclic250ms runnable if XCP use case is active
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_XCP_Cyclic(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *Rte_Pim_XcpPimUpload() = *Rte_Pim_XcpPimDownload();
    Xcp_Event(XcpConf_XcpEventChannel_XcpEventChannel_StartApplication);
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_Cyclic
 * Description: Called by StartApplication_Cyclic250ms runnable if MEM use case is active.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_Cyclic(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    /* if no transaction is active for block 1 and the last transaction was not a read job */
    if ( (*Rte_Pim_MEM_BlockState1() == MEM_STATE_WRITE_FINISHED) || (*Rte_Pim_MEM_BlockState1() == MEM_STATE_WRITE_FAILED) )
    {
        /* signalize read pending */
        *Rte_Pim_MEM_BlockState1() = MEM_STATE_READ_PENDING;
        /* reset data buffer start read job */
        *Rte_Pim_MEM_DataBuffer1() = 0xFFu;
        (void)Rte_Call_PpPS_StartApplication_NvMBlock1_ReadBlock(Rte_Pim_MEM_DataBuffer1());
    }

    /* if no transaction is active for block 2 and the last transaction was not a read job */
    if ( (*Rte_Pim_MEM_BlockState2() == MEM_STATE_WRITE_FINISHED) || (*Rte_Pim_MEM_BlockState2() == MEM_STATE_WRITE_FAILED) )
    {
        /* signalize read pending */
        *Rte_Pim_MEM_BlockState2() = MEM_STATE_READ_PENDING;
        /* reset data buffer start read job */
        *Rte_Pim_MEM_DataBuffer2() = 0xFFu;
        (void)Rte_Call_PpPS_StartApplication_NvMBlock2_ReadBlock(Rte_Pim_MEM_DataBuffer2());
    }
    StartApplication_MEM_DetermineTxCtrlSignal();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_DetermineTxCtrlSignal
 * Description: Set the values for the TxCtrl signal.
 *              Following data is set:
 *
 *              Bit       0     1     2     3     4     5     6     7
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *              TxCtrl | BlockState      | -                     |Block|
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *
 *              BlockState: The block state of the currently active block.
 *              Block:      The currently active block.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_DetermineTxCtrlSignal(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    EnumMEM_BlockStateType* blockState = StartApplication_MEM_GetBlockStatePim(*Rte_Pim_MEM_ActiveBlock());
    *Rte_Pim_TxCtrlSigValue() = STARTAPPLICATION_TX_CTRL_MEM_BLOCK_STATE(*blockState);
    *Rte_Pim_TxCtrlSigValue() |= STARTAPPLICATION_TX_CTRL_MEM_BLOCK_ID(*Rte_Pim_MEM_ActiveBlock());
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_DetermineTxDataSignal
 * Description: Set the values for the TxData signal.
 *              Following data is set:
 *
 *              Bit       0     1     2     3     4     5     6     7
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *              TxData | DataValue                   | -         |Block|
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *
 *              DataValue: The value which was read from the currently active block.
 *              Block:     The currently active block.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_DetermineTxDataSignal(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8* dataBuffer = StartApplication_MEM_GetDataBufferPim(*Rte_Pim_MEM_ActiveBlock());
    *Rte_Pim_TxDataSigValue() = STARTAPPLICATION_TX_DATA_MEM_DATA_VALUE(*dataBuffer);
    *Rte_Pim_TxDataSigValue() |= STARTAPPLICATION_TX_DATA_MEM_BLOCK_ID(*Rte_Pim_MEM_ActiveBlock());

}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_OnDataRec_RxData
 * Description: Called by StartApplication_OnDataRec_RxData runnable if MEM use case is active.
 *              Following data is received:
 *
 *              Bit       0     1     2     3     4     5     6     7
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *              RxData | DataValue                   |Write|Block|  -  |
 *                     +-----+-----+-----+-----+-----+-----+-----+-----+
 *
 *              DataValue: The value which will be written to the active block.
 *              Write:     If set the data value will be written to the active block.
 *              Block:     Sets the active block.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxDataBuffer) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 dataValue;
    uint8 writeBlock;
    EnumMEM_BlockStateType* blockStateOfActiveBlock;

    *Rte_Pim_MEM_ActiveBlock() = STARTAPPLICATION_RX_DATA_MEM_BLOCK_ID(rxDataBuffer);
    writeBlock = STARTAPPLICATION_RX_DATA_MEM_WRITE_SELECTED(rxDataBuffer);
    dataValue = STARTAPPLICATION_RX_DATA_MEM_DATA_VALUE(rxDataBuffer);
    blockStateOfActiveBlock = StartApplication_MEM_GetBlockStatePim(*Rte_Pim_MEM_ActiveBlock());

    if (writeBlock == 1)
    {
        /* if a write is requested and if no transaction is made on the block and the last transaction was not a write job */
        if ( (*blockStateOfActiveBlock == MEM_STATE_READ_FINISHED) || (*blockStateOfActiveBlock == MEM_STATE_READ_FAILED) )
        {
            /* signalize write pending */
            *blockStateOfActiveBlock = MEM_STATE_WRITE_PENDING;
            /* start write job */
            StartApplication_MEM_WriteBlock(*Rte_Pim_MEM_ActiveBlock(), dataValue);
        }
    }
    else
    {
        /* if only the active block was changed and a read job already finished */
        if (*blockStateOfActiveBlock == MEM_STATE_READ_FINISHED)
        {
            /* send the last read value */
            StartApplication_MEM_DetermineTxDataSignal();
        }
    }

    StartApplication_MEM_DetermineTxCtrlSignal();
    StartApplication_SendCtrl();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_OnDataRec_RxCtrl
 * Description: Called by StartApplication_OnDataRec_RxCtrl runnable if MEM use case is active.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_OnDataRec_RxCtrl(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *Rte_Pim_TxDataSigValue() = 0u;

    /* activate initial read after use case activation for both blocks */
    if ( (*Rte_Pim_MEM_BlockState1() != MEM_STATE_READ_PENDING) && (*Rte_Pim_MEM_BlockState1() != MEM_STATE_WRITE_PENDING) )
    {
        *Rte_Pim_MEM_BlockState1() = MEM_STATE_WRITE_FINISHED;
    }
    if ( (*Rte_Pim_MEM_BlockState2() != MEM_STATE_READ_PENDING) && (*Rte_Pim_MEM_BlockState2() != MEM_STATE_WRITE_PENDING) )
    {
        *Rte_Pim_MEM_BlockState2() = MEM_STATE_WRITE_FINISHED;
    }
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_JobFinished
 * Description: Called from the StartApplication_MEM_JobFinished_XXX runnables.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_JobFinished(
    VAR(NvM_ServiceIdType, AUTOMATIC) ServiceId,
    VAR(NvM_RequestResultType, AUTOMATIC) JobResult,
    VAR(uint8, AUTOMATIC) blockId) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    EnumMEM_BlockStateType* blockState = StartApplication_MEM_GetBlockStatePim(blockId);

    switch (ServiceId)
    {
        case NVM_WRITE_BLOCK:
            /* write job finished */
            if (JobResult == NVM_REQ_OK)
            {
                *blockState = MEM_STATE_WRITE_FINISHED;
            }
            else
            {
                *blockState = MEM_STATE_WRITE_FAILED;
            }
            break;
        case NVM_READ_BLOCK:
            /* read job finished */
            if (JobResult == NVM_REQ_OK)
            {
                if (*Rte_Pim_MEM_ActiveBlock() == blockId)
                {
                    StartApplication_MEM_DetermineTxDataSignal();
                    StartApplication_SendData();
                }
                *blockState = MEM_STATE_READ_FINISHED;
            }
            else
            {
                *blockState = MEM_STATE_READ_FAILED;
            }
            break;
        default:
            /* nothing to do for other ServiceIDs */
            break;
    }
    if ( (*Rte_Pim_ActiveComponent() == STARTAPPLICATION_ACTIVE_COMPONENT_MEM) && (*Rte_Pim_MEM_ActiveBlock() == blockId) )
    {
        StartApplication_MEM_DetermineTxCtrlSignal();
        StartApplication_SendCtrl();
    }
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_GetBlockStatePim
 * Description: Return a pointer to the PIM containing with current state of the given block ID.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(P2VAR(EnumMEM_BlockStateType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR), StartApplication_CODE) StartApplication_MEM_GetBlockStatePim(
    VAR(uint8, AUTOMATIC) blockId) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    EnumMEM_BlockStateType* result;
    if (blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK1)
    {
        result = Rte_Pim_MEM_BlockState1();
    }
    else /* blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK2 */
    {
        result = Rte_Pim_MEM_BlockState2();
    }
    return result;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_GetDataBufferPim
 * Description: Return a pointer to the PIM for the data buffer of the given block ID.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(P2VAR(EnumMEM_BlockStateType, AUTOMATIC, RTE_STARTAPPLICATION_APPL_VAR), StartApplication_CODE) StartApplication_MEM_GetDataBufferPim(
    VAR(uint8, AUTOMATIC) blockId) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8* result;
    if (blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK1)
    {
        result = Rte_Pim_MEM_DataBuffer1();
    }
    else /* blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK2 */
    {
        result = Rte_Pim_MEM_DataBuffer2();
    }
    return result;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_MEM_WriteBlock
 * Description: Write the given data value to the given block ID using the corresponding data buffer.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_MEM_WriteBlock(
    VAR(uint8, AUTOMATIC) blockId,
    VAR(uint8, AUTOMATIC) dataValue) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    if (blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK1)
    {
        *Rte_Pim_MEM_DataBuffer1() = dataValue;
        (void)Rte_Call_PpPS_StartApplication_NvMBlock1_WriteBlock(Rte_Pim_MEM_DataBuffer1());
    }
    else /* blockId == STARTAPPLICATION_MEM_BLOCK_ID_BLOCK2 */
    {
        *Rte_Pim_MEM_DataBuffer2() = dataValue;
        (void)Rte_Call_PpPS_StartApplication_NvMBlock2_WriteBlock(Rte_Pim_MEM_DataBuffer2());
    }
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_NM_OnDataRec_RxData
 * Description: handle received data dependent on the active NM use case
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_OnDataRec_RxData(uint8 rxDataBuffer) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 requestedChannel;

    /* Activate the requested communication channel which is set in the remaining bits of the 8bit RxData signal and request the communication mode */
    requestedChannel = rxDataBuffer & (uint8)STARTAPPLICATION_NM_COMM_CHANNEL_MASK;

    if (requestedChannel < STARTAPPLICATION_NM_NUMBER_OF_CHANNELS)
    {
        if (*Rte_Pim_NM_ActiveComMChannel() != requestedChannel)
        {
            /* The channel under test has changed */
            *Rte_Pim_NM_ActiveComMChannel() = requestedChannel;
            /* The new channel is currently in mode FULL_COMM_EXTERN */
            *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_EXTERN;
            /* The channel requires one or more ComM Users */
            StartApplication_NM_SetActiveComMUser(*Rte_Pim_NM_ActiveComMChannel());
        }
        /* Get the communication mode from the highest bit of the 8bit RxData signal: 1 = FULL communication, 0 = no communication */
        *Rte_Pim_NM_ActiveChannelHasFullComRequest() = (rxDataBuffer & (uint8)STARTAPPLICATION_NM_COMM_MODE_MASK) != 0;
        StartApplication_NM_DetermineTxCtrlSignal();
    }
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_NM_RequestComMode
 * Description: Request the given ComM communication mode for the given channel.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_RequestComMode(uint8 channel, ComM_ModeType comMode) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Std_ReturnType retValue = E_OK;
    if (channel >= STARTAPPLICATION_NM_NUMBER_OF_CHANNELS)
    {
        return;
    }
    switch(channel)
    {
        case 0: /* CAN*/
        {
            retValue |= Rte_Call_UR_CN_CAN_52ce3533_RequestComMode (comMode);
            break;
        }
        case 1: /* LIN*/
        {
            retValue |= Rte_Call_UR_CN_LIN00_0a7bdc9c_RequestComMode (comMode);
            break;
        }
        case 2: /* FlexRay*/
        {
            retValue |= Rte_Call_UR_CN_FlexRay_oChannel_A_8b187a93_RequestComMode (comMode);
            break;
        }
        case 3: /* Ethernet*/
        {
            break;
        }
        default: /* PRQA S 2018 */ /* MD_StartApplication_2018 */
        {
            retValue = E_NOT_OK;
            break;
        }
    }

} /* PRQA S 2006 */ /* MD_MSR_14.7 */

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_NM_RequestComMUser
 * Description: Request the COMM_FULL_COMMUNICATION for given ComMUser.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_RequestComMUser(uint8 user) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Std_ReturnType retValue = E_OK;
    switch(user)
    {
        case 0:
        {
            retValue |= Rte_Call_UR_CN_FlexRay_oChannel_A_8b187a93_RequestComMode (COMM_FULL_COMMUNICATION);
            break;
        }
        case 1:
        {
            retValue |= Rte_Call_UR_CN_LIN00_0a7bdc9c_RequestComMode (COMM_FULL_COMMUNICATION);
            break;
        }
        case 2:
        {
            retValue |= Rte_Call_UR_CN_CAN_52ce3533_RequestComMode (COMM_FULL_COMMUNICATION);
            break;
        }
        case 3:
        {
            retValue |= Rte_Call_UR_MyECU_EEI_V10_NM_507fc7ae_RequestComMode (COMM_FULL_COMMUNICATION);
            break;
        }
        case 4:
        {
            retValue |= Rte_Call_UR_MyECU_EEI_U_2cc5e3dc_RequestComMode (COMM_FULL_COMMUNICATION);
            break;
        }
        default:
        {
            retValue = E_NOT_OK;
            break;
        }
    }
} /* PRQA S 6030, 6050 */ /* MD_MSR_STCYC, MD_StartApplication_STCAL_6050 */

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_NM_GetCurrentComMode
 * Description: Get the highest ComM mode of all users mapped to the given channel.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_GetCurrentComMode(uint8 channel, ComM_ModeType* comMode)
{
    *comMode = COMM_NO_COMMUNICATION;
    switch(channel)
    {
        case 0: /* CAN*/
        {
            Std_ReturnType retValue;
            ComM_ModeType userComMode = COMM_NO_COMMUNICATION;
            retValue = Rte_Call_UR_CN_CAN_52ce3533_GetCurrentComMode (&userComMode);
            if ( (retValue == E_OK) && (userComMode > *comMode) )
            {
                *comMode = userComMode;
            }
            break;
        }
        case 1: /* LIN*/
        {
            Std_ReturnType retValue;
            ComM_ModeType userComMode = COMM_NO_COMMUNICATION;
            retValue = Rte_Call_UR_CN_LIN00_0a7bdc9c_GetCurrentComMode (&userComMode);
            if ( (retValue == E_OK) && (userComMode > *comMode) )
            {
                *comMode = userComMode;
            }
            break;
        }
        case 2: /* FlexRay*/
        {
            Std_ReturnType retValue;
            ComM_ModeType userComMode = COMM_NO_COMMUNICATION;
            retValue = Rte_Call_UR_CN_FlexRay_oChannel_A_8b187a93_GetCurrentComMode (&userComMode);
            if ( (retValue == E_OK) && (userComMode > *comMode) )
            {
                *comMode = userComMode;
            }
            break;
        }
        case 3: /* Ethernet*/
        {
            break;
        }
        default:
        {
            break;
        }
    }
} /* PRQA S 2006 */ /* MD_MSR_14.7 */

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_NM_SetActiveComMUser
 * Description: Set the active ComM Users for the given channel.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_SetActiveComMUser(uint8 channel) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    switch (channel)
    {
        case 0: /* CAN*/
        {
            *Rte_Pim_NM_ActiveComMUsers() = 1 << 2;
            break;
        }
        case 1: /* LIN*/
        {
            *Rte_Pim_NM_ActiveComMUsers() = 1 << 1;
            break;
        }
        case 2: /* FlexRay*/
        {
            *Rte_Pim_NM_ActiveComMUsers() = 1 << 0;
            break;
        }
        case 3: /* Ethernet*/
        {
            break;
        }
        default:
        {
            *Rte_Pim_NM_ActiveComMUsers() = 0;
            break;
        }
    }
}

/**********************************************************************************************************************
 * StartApplication_NM_HandleActiveChannel()
 *********************************************************************************************************************/
/*! \brief       Execute the state machine for the active channel.
 *  \details     In case NoCom is requested for the active channel
 *               Otherwise calling the function has no effect.
 *  \pre         The NM use case is active and the active channel is valid
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_HandleActiveChannel(void)
{
    if (STARTAPPLICATION_ACTIVE_COMPONENT_NM != *Rte_Pim_ActiveComponent())
    {
        return;
    }
    if ( STARTAPPLICATION_NM_COMM_CHANNEL_INVALID == *Rte_Pim_NM_ActiveComMChannel())
    {
        return;
    }
    if (FALSE != *Rte_Pim_NM_ActiveChannelHasFullComRequest())
    {
        *Rte_Pim_NM_BusSleepModeTimer() = 0;
        *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_EXTERN;
        StartApplication_NM_RequestComMode(*Rte_Pim_NM_ActiveComMChannel(), COMM_FULL_COMMUNICATION);
    }
    else
    {
        switch(*Rte_Pim_NM_ApplState())
        {
            case NM_APPL_STATE_FULL_COMM_EXTERN:
            {
                /* Tester has switched to no communication */
                StartApplication_NM_RequestComMode(*Rte_Pim_NM_ActiveComMChannel(), COMM_NO_COMMUNICATION);
                *Rte_Pim_NM_ApplState() = NM_APPL_STATE_NO_COMM_EXTERN;
                *Rte_Pim_NM_BusSleepModeTimer() = 0;
                break;
            }
            case NM_APPL_STATE_NO_COMM_EXTERN:
            {
                ComM_ModeType comMMode;
                StartApplication_NM_GetCurrentComMode(*Rte_Pim_NM_ActiveComMChannel(), &comMMode);
                if (0 == *Rte_Pim_NM_BusSleepModeTimer())
                {
                    /* Timer T1 is not running */
                    if (COMM_NO_COMMUNICATION == comMMode)
                    {
                        /* Bus is in NoCom --> start timer T1 */
                        *Rte_Pim_NM_BusSleepModeTimer() = STARTAPPLICATION_NM_DURATION_T1;
                    }
                }
                else
                {
                    /* Timer T1 is running */
                    if (*Rte_Pim_NM_BusSleepModeTimer() > 1)
                    {
                        (*Rte_Pim_NM_BusSleepModeTimer())--;
                        if (COMM_FULL_COMMUNICATION == comMMode)
                        {
                            /* Bus is in FullCom although it was not requested --> wakeup by bus occurred */
                            /* Stop timer T1, it will be restarted once the channel is in NoCom */
                            *Rte_Pim_NM_BusSleepModeTimer() = 0;
                        }
                    }
                    else
                    {
                        /* T1 timer has expired, request full communication, restart the T2 timer, switch to the internal full communication state */
                        StartApplication_NM_RequestComMode(*Rte_Pim_NM_ActiveComMChannel(), COMM_FULL_COMMUNICATION);
                        *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_INTERN;
                        *Rte_Pim_NM_BusSleepModeTimer() = STARTAPPLICATION_NM_DURATION_T2;
                    }
                }
                break;
            }
            case NM_APPL_STATE_FULL_COMM_INTERN:
            {
                if (0 != *Rte_Pim_NM_BusSleepModeTimer())
                {
                    /* Timer T2 is running */
                    if (*Rte_Pim_NM_BusSleepModeTimer() > 1)
                    {
                        (*Rte_Pim_NM_BusSleepModeTimer())--;
                        StartApplication_NM_DetermineTxCtrlSignal();
                    }
                    else
                    {
                        /* T2 timer has expired, request no communication, restart the T1 timer, send the TxCtrl signal with value 0 (=no communication) and switch to the external no communication state */
                        StartApplication_NM_RequestComMode(*Rte_Pim_NM_ActiveComMChannel(), COMM_NO_COMMUNICATION);
                        *Rte_Pim_NM_BusSleepModeTimer() = 0;
                        *Rte_Pim_NM_ApplState() = NM_APPL_STATE_NO_COMM_EXTERN;
                        StartApplication_NM_DetermineTxCtrlSignal();
                    }
                }
                break;
            }
            default:
            {
                *Rte_Pim_NM_ApplState() = NM_APPL_STATE_FULL_COMM_EXTERN; /* Set to init state */
                break;
            }
        } /* end of switch(*Rte_Pim_NM_ApplState()[channel]) */
    }
} /* PRQA S 2006, 6030, 6080 */ /* MD_MSR_14.7, MD_MSR_STCYC, MD_MSR_STMIF */

/**********************************************************************************************************************
 * StartApplication_NM_HandleInactiveChannels
 *********************************************************************************************************************/
/*! \brief       Request FullCommunication for each channel unless the channel is the active channel in the NM use case.
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_HandleInactiveChannels(void)
{
    uint8 i;
    if (*Rte_Pim_ActiveComponent() == STARTAPPLICATION_ACTIVE_COMPONENT_NM)
    {
        for (i = 0; i < STARTAPPLICATION_NM_MAX_COMMUSERS; i++)
        {
            if (0 == (*Rte_Pim_NM_ActiveComMUsers() & (uint32)(1 << i)))
            {
                StartApplication_NM_RequestComMUser(i);
            }
        }
    }
    else
    {
        for (i = 0; i < STARTAPPLICATION_NM_NUMBER_OF_CHANNELS; i++)
        {
            StartApplication_NM_RequestComMode(i, COMM_FULL_COMMUNICATION);
        }
    }
}


/**********************************************************************************************************************
 * StartApplication_NM_DetermineTxCtrlSignal()
 *********************************************************************************************************************/
/*! \brief       Set the TxCtrl signal as follows: Bits 0..5 = channel, Bit 6 = internal NW request, Bit 7: external NW request
 *  \pre         The NM use case is active
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_NM_DetermineTxCtrlSignal(void)
{
    *Rte_Pim_TxCtrlSigValue() = *Rte_Pim_NM_ActiveComMChannel();
    if (NM_APPL_STATE_FULL_COMM_INTERN == *Rte_Pim_NM_ApplState())
    {
        *Rte_Pim_TxCtrlSigValue() |= 0x40u;
    }
    if (NM_APPL_STATE_FULL_COMM_EXTERN == *Rte_Pim_NM_ApplState())
    {
        *Rte_Pim_TxCtrlSigValue() |= 0x80u;
    }
}


/**********************************************************************************************************************
 * StartApplication_WDG_OnDataRec_RxData()
 *********************************************************************************************************************/
/*! \brief       Set the alive indication cycle time to the value received via RxData signal.
 *  \details     Called by StartApplication_OnDataRec_RxData runnable.
 *  \pre         The WDG use case is active
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_OnDataRec_RxData(VAR(uint8, AUTOMATIC) rxData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    /* Ignore RxData values for 1 second after startup to prevent a possible reset caused by old too high RxData values */
    if(0 < *Rte_Pim_Uptime())
    {
        *Rte_Pim_WDG_AliveCycle() = rxData/10;
    }
}

/**********************************************************************************************************************
 * StartApplication_WDG_DetermineTxDataSignal()
 *********************************************************************************************************************/
/*! \brief       Set the TxData signal to the current uptime.
 *  \pre         The WDG use case is active
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_DetermineTxDataSignal(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    *Rte_Pim_TxDataSigValue() = *Rte_Pim_Uptime();
}

/**********************************************************************************************************************
 * StartApplication_WDG_HandleCheckpoint()
 *********************************************************************************************************************/
/*! \brief       Call CheckpointReached of the WdgM depending on the given cycle time.
 *  \pre         The WDG use case is active
 *  \context     ANY
 *  \reentrant   TRUE
 *  \synchronous TRUE
*********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_WDG_HandleCheckpoint(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    if(*Rte_Pim_WDG_AliveTimer() >= *Rte_Pim_WDG_AliveCycle())
    {
        (void)Rte_Call_PpAliveWdgMSupervisedEntity_StartApplication_CheckpointReached(STARTAPPLICATION_WDG_CHECKPOINT_ID);
        *Rte_Pim_WDG_AliveTimer() = 0;
    }
    (*Rte_Pim_WDG_AliveTimer())++;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_GetDecryptionKey
 * Description: Update the output data with the decryption key and set the command byte at position zero.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetDecryptionKey(
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData)  /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 keyReturn[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    (void)Rte_Call_PpStartApplication_CsmKey_Dec_KeyElementGet(1, keyReturn, &keyLength);
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_GETDECKEY;
    for (uint32 i = 0; i < keyLength; i++)
    {
        outputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE] = keyReturn[i];
    }
    outputData->Length = (uint16)keyLength + STARTAPPLICATION_SECURITY_COMMAND_SIZE;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_GetEncryptionKey
 * Description: Update the output data with the encryption key and set the command byte at position zero.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetEncryptionKey(
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 keyReturn[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    (void)Rte_Call_PpStartApplication_CsmKey_Enc_KeyElementGet(1, keyReturn, &keyLength);
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_GETENCKEY;
    for (uint32 i = 0; i < keyLength; i++)
    {
        outputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE] = keyReturn[i];
    }
    outputData->Length = (uint16)keyLength + STARTAPPLICATION_SECURITY_COMMAND_SIZE;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_SetDecryptionKey
 * Description: Update the Csm decryption key based on the input data and set it as valid key afterwards.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetDecryptionKey(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 key[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    Std_ReturnType ret;
    for (uint32 i = 0; i < keyLength; i++)
    {
        key[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    (void)Rte_Call_PpStartApplication_CsmKey_Dec_KeyElementSet(1, key, keyLength);
    ret = Rte_Call_PpStartApplication_CsmKey_Dec_KeySetValid();
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_SETDECKEY;
    outputData->Value[1] = ret;
    outputData->Length = STARTAPPLICATION_SECURITY_COMMAND_SIZE + 1;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_SetEncryptionKey
 * Description: Update the Csm encryption key based on the input data and set it as valid key afterwards.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetEncryptionKey(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 key[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    Std_ReturnType ret;
    for (uint32 i = 0; i < keyLength; i++)
    {
        key[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    (void)Rte_Call_PpStartApplication_CsmKey_Enc_KeyElementSet(1, key, keyLength);
    ret = Rte_Call_PpStartApplication_CsmKey_Enc_KeySetValid();
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_SETENCKEY;
    outputData->Value[1] = ret;
    outputData->Length = STARTAPPLICATION_SECURITY_COMMAND_SIZE + 1;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_DecryptAndEncryptData
 * Description: Decrypt the content of the input data buffer. Use the resulting decryption buffer as input for an
 *              encryption. Update the output data buffer with the encryption result and set the command byte at 
 *              position zezo.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_DecryptAndEncryptData(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    IdtUint8Array_508 encryptedData = {0};
    IdtUint8Array_508 decryptedData = {0};
    uint32 decryptedLength = STARTAPPLICATION_SECURITY_MAX_PAYLOAD_SIZE;
    uint32 encryptedLength = inputData->Length - STARTAPPLICATION_SECURITY_COMMAND_SIZE;

    for (uint32 i = 0; i < encryptedLength; i++)
    {
        encryptedData[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    (void)Rte_Call_PpStartApplication_ECB_AES_Decrypt_Decrypt(encryptedData, encryptedLength, decryptedData, &decryptedLength);

    encryptedLength = STARTAPPLICATION_SECURITY_MAX_PAYLOAD_SIZE;
    (void)Rte_Call_PpStartApplication_ECB_AES_Encrypt_Encrypt(decryptedData, decryptedLength, encryptedData, &encryptedLength);

    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_DECRYPTANDENCRYPT;
    for (uint32 i = 0; i < encryptedLength; i++)
    {
        outputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE] = encryptedData[i];
    }

    outputData->Length = (uint16)encryptedLength + STARTAPPLICATION_SECURITY_COMMAND_SIZE;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_GetMACKey
 * Description: Update the output data with the MAC key and set the command byte at position zero.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_GetMACKey(
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 keyReturn[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    (void)Rte_Call_PpStartApplication_CsmKey_MAC_KeyElementGet(1, keyReturn, &keyLength);
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_GETMACKEY;
    for (uint32 i = 0; i < keyLength; i++)
    {
        outputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE] = keyReturn[i];
    }
    outputData->Length = (uint16)keyLength + STARTAPPLICATION_SECURITY_COMMAND_SIZE;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_SetMACKey
 * Description: Update the Csm MAC key based on the input data and set it as valid key afterwards.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_SetMACKey(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 key[STARTAPPLICATION_SECURITY_KEY_SIZE];
    uint32 keyLength = STARTAPPLICATION_SECURITY_KEY_SIZE;
    Std_ReturnType ret;
    for (uint32 i = 0; i < keyLength; i++)
    {
        key[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    (void)Rte_Call_PpStartApplication_CsmKey_MAC_KeyElementSet(1, key, keyLength);
    ret = Rte_Call_PpStartApplication_CsmKey_MAC_KeySetValid();
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_SETMACKEY;
    outputData->Value[1] = ret;
    outputData->Length = STARTAPPLICATION_SECURITY_COMMAND_SIZE + 1;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_MacVerify
 * Description: Perform the MAC verification for the provided input data buffer.
 *              Therefore split the input data buffer into the MAC key and the remaining payload.
 *              Store the MAC verify result in the output data buffer.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_MacVerify(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint16 lengthWithoutKeyAndCommand = inputData->Length - STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE;
    uint8 mac[STARTAPPLICATION_SECURITY_MAC_SIZE] = {0};
    uint8 payload[STARTAPPLICATION_SECURITY_PAYLOAD_SIZE_WITHOUT_COMMAND_AND_KEY] = {0};

    Crypto_VerifyResultType verifyResult;

    for (uint32 i = 0; i < STARTAPPLICATION_SECURITY_MAC_SIZE; i++)
    {
        mac[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    for (uint16 i = 0; i < lengthWithoutKeyAndCommand; i++)
    {
        payload[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_KEY_AND_COMMAND_SIZE];
    }
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_MACVERIFY;
    (void)Rte_Call_PpStartApplication_MAC_Verify_MacVerify(payload, lengthWithoutKeyAndCommand, mac, STARTAPPLICATION_SECURITY_MAC_SIZE * 8, &verifyResult);
    outputData->Value[1] = verifyResult;
    outputData->Length = 2;
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplication_Security_MacGenerate
 * Description: Perform the MAC generation for the provided input data buffer.
 *              Therefore split the input data buffer into the CMAC and the remaining payload.
 *              Store the MAC generate result in the output data buffer.
 *
 *********************************************************************************************************************/
STARTAPPLICATION_LOCAL FUNC(void, StartApplication_CODE) StartApplication_Security_MacGenerate(
    P2CONST(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) inputData,
    P2VAR(DtLargeDataControlCommunicationDataElementType, AUTOMATIC, StartApplication_CODE) outputData) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint16 lengthWithoutCommand = inputData->Length - STARTAPPLICATION_SECURITY_COMMAND_SIZE;
    uint8 resultBuffer[STARTAPPLICATION_SECURITY_MAC_SIZE] = {0};
    IdtUint8Array_508 payload = {0};
    uint32 resultLength = STARTAPPLICATION_SECURITY_MAC_SIZE;

    for (uint16 i = 0; i < lengthWithoutCommand; i++)
    {
        payload[i] = inputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE];
    }
    outputData->Value[0] = STARTAPPLICATION_SECURITY_COMMAND_MACGENERATE;
    (void)Rte_Call_PpStartApplication_MAC_Generate_MacGenerate(payload, lengthWithoutCommand, resultBuffer, &resultLength);
    for (uint32 i = 0; i < resultLength; i++)
    {
        outputData->Value[i + STARTAPPLICATION_SECURITY_COMMAND_SIZE] = resultBuffer[i];
    }
    outputData->Length = (uint16)resultLength + STARTAPPLICATION_SECURITY_COMMAND_SIZE;
}

#define StartApplication_STOP_SEC_CODE
#include "StartApplication_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_19.1 */


#define INVALID_SIGNAL                255U
#define REQUEST_NOT_SENT              0U
#define START_DELAY_COUNT             5U
#define CHECK_START_COUNT             20U
#define CHECK_FAIL_LIMIT              24U
#define ONE_SEC_COUNT                 4U
#define STARTAPPLICATION_MASK         0x01U
#define CHECK_START_COUNT_TIMEOUT     2U

#define MSG301_STOP_ALL               0x02U
#define MSG301_RESUME_1               0x01U
#define MSG301_RESUME_2               0x03U
#define MSG301_SPECIAL                0x04U

#define TIMEOUT_STATE_IDLE            0U
#define TIMEOUT_STATE_ACTIVE          1U
#define TIMEOUT_STATE_DETECTED        2U
#define TIMEOUT_STATE_CLEARED         3U

#define COMM_STATUS_NO_COMM           0U
#define COMM_STATUS_SILENT            1U
#define COMM_STATUS_FULL              2U
#define COMM_STATUS_INVALID           3U

#define STATE_NO_COMM                 0U
#define STATE_FULL                    1U
#define STATE_SILENT                  2U
#define STATE_INVALID                 3U

#define BUSOFF_STATE_NORMAL           0U
#define BUSOFF_STATE_DETECTED         1U
#define BUSOFF_STATE_RECOVERY         2U
#define BUSOFF_STATE_STOPPED          3U

#define SIG4_MONITOR_NOT_STARTED      0U
#define SIG4_BUSOFF_DETECTED          1U
#define SIG4_NO_BUSOFF                2U
#define SIG4_RECOVERY                 3U

#define DLC_LIMIT_0X201               4U
#define DLC_EXPECTED_0X202            8U

#define DATA_PATTERN_AA               0xAAU

#define FLAG_TRUE                     1U
#define FLAG_FALSE                    0U

#define STARTAPPLICATION_INVALID_SIGNAL    0xFFU
#define STARTAPPLICATION_TRIGGER_VALUE     1U

#define TIMEOUT_FLAG_SET              1U

/**********************************************************************************************************************
 *  GLOBAL VARIABLES PROTOTYPES
 *********************************************************************************************************************/

#define StartApplication_START_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_300 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_301 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_302 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_600 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_601 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_timeout_602 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_Msg300_Received_Flag = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_monitoring_started = 1U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_Msg114 = 0U;
VAR(uint8, StartApplication_VAR) G_uint8_startapplication_prev114 = INVALID_SIGNAL;

#define StartApplication_STOP_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

/**********************************************************************************************************************
 *  STATIC VARIABLES PROTOTYPES
 *********************************************************************************************************************/

#define StartApplication_START_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_prev115 = INVALID_SIGNAL;
static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_state = BUSOFF_STATE_NORMAL;
static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_busoff_flag = 0U;
static VAR(uint8, StartApplication_VAR) G_sint8_startapplication_expected = 0U;
static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_one_time_run = 0U;
static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_comm_started = 0U;
static VAR(uint8, StartApplication_VAR) G_uint8_startapplication_busoffFlag = 0U;

#define StartApplication_STOP_SEC_VAR_INIT_UNSPECIFIED
#include "StartApplication_MemMap.h"

#define StartApplication_START_SEC_CODE
#include "StartApplication_MemMap.h"

/*******************************************************************
* Function Name     : VoidFUNC_MonitorMsg300Series
* DESCRIPTION       : Reads CAN messages 0x300–0x303 and validates timeout conditions
* PURPOSE           : Monitor reception and detect timeout
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_timeout_300,
*                     G_uint8_startapplication_timeout_301,
*                     G_uint8_startapplication_timeout_302
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg300_*,
*                     l_uint8_startapplication_Msg301_*,
*                     l_uint32_startapplication_Msg302_*,
*                     l_uint32_startapplication_Msg303_*,
*                     l_uint8_startapplication_currMsg113_Sig1
* Called Functions  : Com_ReceiveSignal, CANoeAPI_Printf
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_MonitorMsg300Series(void)
{
    /* ================= LOCAL VARIABLES ================= */
    uint8  l_uint8_startapplication_Msg300_Sig1 = 0;
    uint8  l_uint8_startapplication_Msg300_Sig2 = 0;
    uint8  l_uint8_startapplication_Msg300_Sig3 = 0;
    uint8  l_uint8_startapplication_Msg300_Sig4 = 0;

    uint8  l_uint8_startapplication_Msg301_Sig1 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig2 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig3 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig4 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig5 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig6 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig7 = 0;
    uint8  l_uint8_startapplication_Msg301_Sig8 = 0;

    uint32 l_uint32_startapplication_Msg302_Sig1 = 0;
    uint32 l_uint32_startapplication_Msg302_Sig2 = 0;

    uint32 l_uint32_startapplication_Msg303_Sig1 = 0;

    uint8 l_uint8_startapplication_PrevMsg113_Sig1 = INVALID_SIGNAL;

    static uint8 l_uint8_startapplication_counter = 0;

    uint8  l_uint8_startapplication_currMsg113_Sig1 = INVALID_SIGNAL;

    /* ================= READ SIGNALS ================= */

    Com_ReceiveSignal(ComConf_ComSignal_Msg300_Sig1_oMsg_0x300_oCAN_09117cb6_Rx, &l_uint8_startapplication_Msg300_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Msg300_Sig2_oMsg_0x300_oCAN_5a8b2732_Rx, &l_uint8_startapplication_Msg300_Sig2);
    Com_ReceiveSignal(ComConf_ComSignal_Msg300_Sig3_oMsg_0x300_oCAN_dd2dec71_Rx, &l_uint8_startapplication_Msg300_Sig3);
    Com_ReceiveSignal(ComConf_ComSignal_Msg300_Sig4_oMsg_0x300_oCAN_fdbf903a_Rx, &l_uint8_startapplication_Msg300_Sig4);

    /* ================= REAL RECEPTION CHECK ================= */

    if ((l_uint8_startapplication_Msg300_Sig2 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg300_Sig3 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg300_Sig4 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x300 -> S1:%d S2:%d S3:%d S4:%d",
                        l_uint8_startapplication_Msg300_Sig1,
                        l_uint8_startapplication_Msg300_Sig2,
                        l_uint8_startapplication_Msg300_Sig3,
                        l_uint8_startapplication_Msg300_Sig4);
    }
    else
    {
        // [1] No action required
    }

    /* ================= MSG 301 ================= */

    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig1_oMsg_0x301_oCAN_d565cbd3_Rx, &l_uint8_startapplication_Msg301_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig2_oMsg_0x301_oCAN_86ff9057_Rx, &l_uint8_startapplication_Msg301_Sig2);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig3_oMsg_0x301_oCAN_01595b14_Rx, &l_uint8_startapplication_Msg301_Sig3);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig4_oMsg_0x301_oCAN_21cb275f_Rx, &l_uint8_startapplication_Msg301_Sig4);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig5_oMsg_0x301_oCAN_a66dec1c_Rx, &l_uint8_startapplication_Msg301_Sig5);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig6_oMsg_0x301_oCAN_f5f7b798_Rx, &l_uint8_startapplication_Msg301_Sig6);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig7_oMsg_0x301_oCAN_72517cdb_Rx, &l_uint8_startapplication_Msg301_Sig7);
    Com_ReceiveSignal(ComConf_ComSignal_Msg301_Sig8_oMsg_0x301_oCAN_b4d34f0e_Rx, &l_uint8_startapplication_Msg301_Sig8);

    if ((l_uint8_startapplication_Msg301_Sig2 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig3 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig4 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig5 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig6 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig7 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg301_Sig8 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x301 -> S1:%d S2:%d S3:%d S4:%d S5:%d S6:%d S7:%d S8:%d",
                        l_uint8_startapplication_Msg301_Sig1,
                        l_uint8_startapplication_Msg301_Sig2,
                        l_uint8_startapplication_Msg301_Sig3,
                        l_uint8_startapplication_Msg301_Sig4,
                        l_uint8_startapplication_Msg301_Sig5,
                        l_uint8_startapplication_Msg301_Sig6,
                        l_uint8_startapplication_Msg301_Sig7,
                        l_uint8_startapplication_Msg301_Sig8);
    }
    else
    {
        // [1] No action required
    }

    /* ================= MSG 302 ================= */

    Com_ReceiveSignal(ComConf_ComSignal_Msg302_Sig1_oMsg_0x302_oCAN_6a89143d_Rx, &l_uint32_startapplication_Msg302_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Msg302_Sig2_oMsg_0x302_oCAN_39134fb9_Rx, &l_uint32_startapplication_Msg302_Sig2);

    if ((l_uint32_startapplication_Msg302_Sig1 != INVALID_SIGNAL) ||
        (l_uint32_startapplication_Msg302_Sig2 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x302 -> S1:%d S2:%d",
                        l_uint32_startapplication_Msg302_Sig1,
                        l_uint32_startapplication_Msg302_Sig2);
    }
    else
    {
        // [1] No action required
    }

    /* ================= MSG 303 ================= */

    Com_ReceiveSignal(ComConf_ComSignal_Msg303_Sig1_oMsg_0x303_oCAN_b6fda358_Rx, &l_uint32_startapplication_Msg303_Sig1);

    if (l_uint32_startapplication_Msg303_Sig1 != INVALID_SIGNAL)
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x303 -> S1:%d",
                        l_uint32_startapplication_Msg303_Sig1);
    }
    else
    {
        // [1] No action required
    }

    /* ================= TIMEOUT CHECK ================= */

    Com_ReceiveSignal(ComConf_ComSignal_Msg113_Sig1_oMsg_0x113_oCAN_10e7894a_Rx,
                      &l_uint8_startapplication_currMsg113_Sig1);

    if (l_uint8_startapplication_currMsg113_Sig1 != l_uint8_startapplication_PrevMsg113_Sig1)
    {
        if(l_uint8_startapplication_counter % CHECK_START_COUNT_TIMEOUT == FLAG_FALSE)
        {
            l_uint8_startapplication_PrevMsg113_Sig1 = l_uint8_startapplication_currMsg113_Sig1;
            if (G_uint8_startapplication_timeout_300)
            {
                CANoeAPI_Printf("APP TIMEOUT: Msg300");
                G_uint8_startapplication_timeout_300 = 0;
            }
            else
            {
                CANoeAPI_Printf("Msg300 TIMEOUT Not Detected: %d", l_uint8_startapplication_Msg300_Sig1);
            }

            if (G_uint8_startapplication_timeout_301)
            {
                CANoeAPI_Printf("APP TIMEOUT: Msg301");
                G_uint8_startapplication_timeout_301 = 0;
            }
            else
            {
                CANoeAPI_Printf("Msg301 TIMEOUT Not Detected: %d", l_uint8_startapplication_Msg301_Sig1);
            }

            if (G_uint8_startapplication_timeout_302)
            {
                CANoeAPI_Printf("APP TIMEOUT: Msg302"); G_uint8_startapplication_timeout_302 = 0;
            }
            else
            {
                CANoeAPI_Printf("Msg302 TIMEOUT Not Detected: %d", l_uint32_startapplication_Msg302_Sig1);
            }
        }
        else
        {
            l_uint8_startapplication_counter++;
        }
    }
    else
    {
        // [1] No action required
    }  
}

/*******************************************************************
* Function Name     : VoidFUNC_MonitorCANFDReception
* DESCRIPTION       : Reads CAN FD messages and validates timeout conditions
* PURPOSE           : Monitor reception and detect timeout
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_timeout_600, G_uint8_startapplication_timeout_601, G_uint8_startapplication_timeout_602
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg600_*, l_uint8_startapplication_Msg601_*, l_uint32_startapplication_Msg602_*, l_uint32_startapplication_Msg603_*
* Called Functions  : Com_ReceiveSignal, CANoeAPI_Printf
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_MonitorCANFDReception(void)
{
    uint8 l_uint8_startapplication_Msg600_Sig1 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig2 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig3 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig4 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig5 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig6 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig7 = 0;
    uint8 l_uint8_startapplication_Msg600_Sig8 = 0;

    uint8 l_uint8_startapplication_Msg601_Sig1 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig2 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig3 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig4 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig5 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig6 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig7 = 0;
    uint8 l_uint8_startapplication_Msg601_Sig8 = 0;

    uint32 l_uint32_startapplication_Msg602_Sig1 = 0;
    uint32 l_uint32_startapplication_Msg602_Sig2 = 0;

    uint32 l_uint32_startapplication_Msg603_Sig1 = 0;
    uint32 l_uint32_startapplication_Msg603_Sig2 = 0;

    Com_ReceiveSignal(ComConf_ComSignal_Sig1_0x600_oMsg_0x600_oCANFD_8d68265e_Rx, &l_uint8_startapplication_Msg600_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Sig2_0x600_oMsg_0x600_oCANFD_b885900d_Rx, &l_uint8_startapplication_Msg600_Sig2);
    Com_ReceiveSignal(ComConf_ComSignal_Sig3_0x600_oMsg_0x600_oCANFD_1d0e0003_Rx, &l_uint8_startapplication_Msg600_Sig3);
    Com_ReceiveSignal(ComConf_ComSignal_Sig4_0x600_oMsg_0x600_oCANFD_d35efcab_Rx, &l_uint8_startapplication_Msg600_Sig4);
    Com_ReceiveSignal(ComConf_ComSignal_Sig5_0x600_oMsg_0x600_oCANFD_76d56ca5_Rx, &l_uint8_startapplication_Msg600_Sig5);
    Com_ReceiveSignal(ComConf_ComSignal_Sig6_0x600_oMsg_0x600_oCANFD_4338daf6_Rx, &l_uint8_startapplication_Msg600_Sig6);
    Com_ReceiveSignal(ComConf_ComSignal_Sig7_0x600_oMsg_0x600_oCANFD_e6b34af8_Rx, &l_uint8_startapplication_Msg600_Sig7);
    Com_ReceiveSignal(ComConf_ComSignal_Sig8_0x600_oMsg_0x600_oCANFD_04e825e7_Rx, &l_uint8_startapplication_Msg600_Sig8);


    if ((l_uint8_startapplication_Msg600_Sig1 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig2 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig3 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg600_Sig4 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig5 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig6 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg600_Sig7 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig8 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x600 -> S1:%d S2:%d S3:%d S4:%d S5:%d S6:%d S7:%d S8:%d",
                        l_uint8_startapplication_Msg600_Sig1, l_uint8_startapplication_Msg600_Sig2, l_uint8_startapplication_Msg600_Sig3, l_uint8_startapplication_Msg600_Sig4,
                        l_uint8_startapplication_Msg600_Sig5, l_uint8_startapplication_Msg600_Sig6, l_uint8_startapplication_Msg600_Sig7, l_uint8_startapplication_Msg600_Sig8);
    }
    else
    {
        // [1] No action required
    }

    Com_ReceiveSignal(ComConf_ComSignal_Sig1_0x601_oMsg_0x601_oCANFD_9620a698_Rx, &l_uint8_startapplication_Msg601_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Sig2_0x601_oMsg_0x601_oCANFD_a3cd10cb_Rx, &l_uint8_startapplication_Msg601_Sig2);
    Com_ReceiveSignal(ComConf_ComSignal_Sig3_0x601_oMsg_0x601_oCANFD_064680c5_Rx, &l_uint8_startapplication_Msg601_Sig3);
    Com_ReceiveSignal(ComConf_ComSignal_Sig4_0x601_oMsg_0x601_oCANFD_c8167c6d_Rx, &l_uint8_startapplication_Msg601_Sig4);
    Com_ReceiveSignal(ComConf_ComSignal_Sig5_0x601_oMsg_0x601_oCANFD_6d9dec63_Rx, &l_uint8_startapplication_Msg601_Sig5);
    Com_ReceiveSignal(ComConf_ComSignal_Sig6_0x601_oMsg_0x601_oCANFD_58705a30_Rx, &l_uint8_startapplication_Msg601_Sig6);
    Com_ReceiveSignal(ComConf_ComSignal_Sig7_0x601_oMsg_0x601_oCANFD_fdfbca3e_Rx, &l_uint8_startapplication_Msg601_Sig7);
    Com_ReceiveSignal(ComConf_ComSignal_Sig8_0x601_oMsg_0x601_oCANFD_1fa0a521_Rx, &l_uint8_startapplication_Msg601_Sig8);


    if ((l_uint8_startapplication_Msg600_Sig1 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig2 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg600_Sig3 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg601_Sig4 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg601_Sig5 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg601_Sig6 != INVALID_SIGNAL) ||
        (l_uint8_startapplication_Msg601_Sig7 != INVALID_SIGNAL) || (l_uint8_startapplication_Msg601_Sig8 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x601 -> S1:%d S2:%d S3:%d S4:%d S5:%d S6:%d S7:%d S8:%d",
                        l_uint8_startapplication_Msg601_Sig1, l_uint8_startapplication_Msg601_Sig2, l_uint8_startapplication_Msg601_Sig3, l_uint8_startapplication_Msg601_Sig4,
                        l_uint8_startapplication_Msg601_Sig5, l_uint8_startapplication_Msg601_Sig6, l_uint8_startapplication_Msg601_Sig7, l_uint8_startapplication_Msg601_Sig8);
    }
    else
    {
        // [1] No action required
    }

    Com_ReceiveSignal(ComConf_ComSignal_Sig1_0x602_oMsg_0x602_oCANFD_bbf927d2_Rx, &l_uint32_startapplication_Msg602_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Sig2_0x602_oMsg_0x602_oCANFD_8e149181_Rx, &l_uint32_startapplication_Msg602_Sig2);


    if ((l_uint32_startapplication_Msg602_Sig1 != INVALID_SIGNAL) || (l_uint32_startapplication_Msg602_Sig2 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x602 -> S1:%d S2:%d",
                        l_uint32_startapplication_Msg602_Sig1, l_uint32_startapplication_Msg602_Sig2);
    }
    else
    {
        // [1] No action required
    }

    Com_ReceiveSignal(ComConf_ComSignal_Sig1_0x603_oMsg_0x603_oCANFD_a0b1a714_Rx, &l_uint32_startapplication_Msg603_Sig1);
    Com_ReceiveSignal(ComConf_ComSignal_Sig2_0x603_oMsg_0x603_oCANFD_955c1147_Rx, &l_uint32_startapplication_Msg603_Sig2);

    if ((l_uint32_startapplication_Msg603_Sig1 != INVALID_SIGNAL) || (l_uint32_startapplication_Msg603_Sig2 != INVALID_SIGNAL))
    {
        CANoeAPI_Printf("ECU RECEIVING Msg_0x603 -> S1:%d S2:%d", l_uint32_startapplication_Msg603_Sig1, l_uint32_startapplication_Msg603_Sig2);
    }
    else
    {
        // [1] No action required
    }

    uint8 l_uint8_startapplication_curr_Msg113_Sig1 = INVALID_SIGNAL;
    Com_ReceiveSignal(ComConf_ComSignal_Msg113_Sig1_oMsg_0x113_oCAN_10e7894a_Rx, &l_uint8_startapplication_curr_Msg113_Sig1);
    if(l_uint8_startapplication_curr_Msg113_Sig1 != INVALID_SIGNAL)
    {
        if(G_uint8_startapplication_timeout_600)
        {
            CANoeAPI_Printf("APP DETECTED TIMEOUT: Msg600");
            G_uint8_startapplication_timeout_600 = 0;
        }
        else
        {
            CANoeAPI_Printf("Msg600 TIMEOUT Not Detected: %d", l_uint8_startapplication_Msg600_Sig1);
        }

        if(G_uint8_startapplication_timeout_601)
        {
            CANoeAPI_Printf("APP DETECTED TIMEOUT: Msg601");
            G_uint8_startapplication_timeout_601 = 0;
        }
        else
        {
            CANoeAPI_Printf("Msg601 TIMEOUT Not Detected: %d", l_uint8_startapplication_Msg601_Sig1);
        }

        if(G_uint8_startapplication_timeout_602)
        {
            CANoeAPI_Printf("APP DETECTED TIMEOUT: Msg602");
            G_uint8_startapplication_timeout_602 = 0;
        }
        else
        {
            CANoeAPI_Printf("Msg602 TIMEOUT Not Detected: %d", l_uint32_startapplication_Msg602_Sig1);
        }
    }
    else
    {
        // [1] No action required
    }

}

/*******************************************************************
* Function Name     : VoidFUNC_Request_ComM_Mode
* DESCRIPTION       : Requests full communication mode for CAN channels
* PURPOSE           : Ensure communication is enabled once during initialization
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_requested
* Called Functions  : ComM_RequestComMode
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Request_ComM_Mode(void)
{
    static uint8 l_uint8_startapplication_requested = 0U;
    uint8 l_ComM_Mode_CAN_mode = 0U;
    Std_ReturnType l_retVal;

    if (l_uint8_startapplication_requested == REQUEST_NOT_SENT)
    {
        l_retVal = ComM_RequestComMode(ComMConf_ComMUser_CN_CANFD_efd90655, COMM_FULL_COMMUNICATION);
        if(l_retVal != E_NOT_OK)
        {
            CANoeAPI_Printf("Failed to request ComM mode for CANFD, error code: %d", l_retVal);
        }
        l_retVal = ComM_RequestComMode(ComMConf_ComMUser_CN_CAN02_02196b3a, COMM_FULL_COMMUNICATION);
        if(l_retVal != E_NOT_OK)
        {
            CANoeAPI_Printf("Failed to request ComM mode for CAN02, error code: %d", l_retVal);
        }
        l_retVal = ComM_RequestComMode(ComMConf_ComMUser_CN_CAN_52ce3533, COMM_FULL_COMMUNICATION);
        if(l_retVal != E_NOT_OK)
        {
            CANoeAPI_Printf("Failed to request ComM mode for CAN, error code: %d", l_retVal);
        }
        l_uint8_startapplication_requested++;
    }
    else
    {
        // [1] No action required
    }
}
/*******************************************************************
* Function Name     : VoidFUNC_Start_Communication
* DESCRIPTION       : Starts communication after delay based on ComM mode
* PURPOSE           : Enable IPDU groups once communication is available
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_comm_started
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_counter1000ms,
*                     l_ComM_ModeType_startapplication_mode1,
*                     l_ComM_ModeType_startapplication_mode2
* Called Functions  : ComM_GetCurrentComMode, Com_IpduGroupStart
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Start_Communication(void)
{
    static uint8 l_uint8_startapplication_counter1000ms = 0;

    ComM_ModeType l_ComM_ModeType_startapplication_mode1;
    ComM_ModeType l_ComM_ModeType_startapplication_mode2;

    ComM_GetCurrentComMode(ComMConf_ComMUser_CN_CANFD_efd90655, &l_ComM_ModeType_startapplication_mode1);
    ComM_GetCurrentComMode(ComMConf_ComMUser_CN_CAN02_02196b3a, &l_ComM_ModeType_startapplication_mode2);

    if (G_uint8_startapplication_comm_started == 0)
    {
        l_uint8_startapplication_counter1000ms++;

        if (l_uint8_startapplication_counter1000ms >= START_DELAY_COUNT)
        {
            if (l_ComM_ModeType_startapplication_mode1 == COMM_FULL_COMMUNICATION)
            {
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCANFD_Tx_882af4d5, TRUE);
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCANFD_Rx_de705353, TRUE);
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCAN_Tx_35f94448, TRUE);
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCAN_Rx_63a3e3ce, TRUE);
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_0x127_Tx, TRUE);
            }
            else
            {
                // [1] No action required
            }

            if (l_ComM_ModeType_startapplication_mode2 == COMM_FULL_COMMUNICATION)
            {
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCAN02_Tx_b0ec1efa, TRUE);
            }
            else
            {
                // [1] No action required
            }

            G_uint8_startapplication_comm_started = 1;
        }
        else
        {
            // [1] No action required
        }
    }
    else
    {
        // [1] No action required
    }
}
/*******************************************************************
* Function Name     : VoidFUNC_Start_Communication_check
* DESCRIPTION       : Checks communication status after delay
* PURPOSE           : Validate ComM and IPDU group activation
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_one_time_run,
*                     G_uint8_startapplication_comm_started
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_counter250ms
* Called Functions  : CANoeAPI_Printf
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Start_Communication_check(void)
{
    static uint8 l_uint8_startapplication_counter250ms = 0U;

    l_uint8_startapplication_counter250ms++;

    if (l_uint8_startapplication_counter250ms >= CHECK_START_COUNT)
    {
        if ((G_uint8_startapplication_comm_started == 1U) &&
            (G_uint8_startapplication_one_time_run == 0U))
        {
            CANoeAPI_Printf("==============================================================================================");
            CANoeAPI_Printf("==============================================================================================");

            if (l_uint8_startapplication_counter250ms < CHECK_FAIL_LIMIT)
            {
                CANoeAPI_Printf("5s passed: checking ComM modes and IPdu group states...");
            }
            else
            {
                CANoeAPI_Printf("5s Failed: checking ComM modes and IPdu group states...");
            }

            G_uint8_startapplication_one_time_run = 1U;

            CANoeAPI_Printf("==============================================================================================");
            CANoeAPI_Printf("==============================================================================================");
        }
        else
        {
            // [1] No action required
        }
    }
    else
    {
        // [1] No action required
    }
}
/*******************************************************************
* Function Name     : VoidFUNC_Update1SecCounter
* DESCRIPTION       : Updates signal every 1 second using 250ms counter
* PURPOSE           : Generate periodic increment for Msg123_Sig1
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_counter250ms,
*                     l_uint8_startapplication_Msg123_Sig1
* Called Functions  : Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Update1SecCounter(void)
{
    static uint8 l_uint8_startapplication_counter250ms = 0U;
    static uint8 l_uint8_startapplication_Msg123_Sig1 = 0U;

    l_uint8_startapplication_counter250ms++;

    if (l_uint8_startapplication_counter250ms >= ONE_SEC_COUNT)
    {
        l_uint8_startapplication_Msg123_Sig1++;
        l_uint8_startapplication_counter250ms = 0U;
    }
    else
    {
        // [1] No action required
    }

    Com_SendSignal(ComConf_ComSignal_Msg123_Sig1_oMsg_0x123_oCAN_57eaaaea_Tx,
                   &l_uint8_startapplication_Msg123_Sig1);

}

/*******************************************************************
* Function Name     : VoidFUNC_ControlTxByMsg301
* DESCRIPTION       : Controls Tx IPDU groups based on Msg301 signal
* PURPOSE           : Enable/disable transmission based on received command
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg301_S1,
*                     l_uint8_startapplication_last_state
* Called Functions  : Com_ReceiveSignal, Com_IpduGroupStart, Com_IpduGroupStop
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_ControlTxByMsg301(void)
{
    uint8 l_uint8_startapplication_Msg301_S1 = 0U;
    static uint8 l_uint8_startapplication_last_state = 0U;

    /* Read signal */
    Com_ReceiveSignal(
        ComConf_ComSignal_Msg301_Sig1_oMsg_0x301_oCAN_d565cbd3_Rx,
        &l_uint8_startapplication_Msg301_S1
    );

    /* Execute logic only when value changes */
    if (l_uint8_startapplication_Msg301_S1 != l_uint8_startapplication_last_state)
    {
        l_uint8_startapplication_last_state = l_uint8_startapplication_Msg301_S1;

        switch (l_uint8_startapplication_Msg301_S1)
        {
            case MSG301_STOP_ALL:
                Com_IpduGroupStop(ComConf_ComIPduGroup_MyECU_oCAN_Tx_35f94448);
                Com_IpduGroupStop(ComConf_ComIPduGroup_MyECU_0x123_Tx);
                break;

            case MSG301_RESUME_1:
            case MSG301_RESUME_2:
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_oCAN_Tx_35f94448, TRUE);
                break;

            case MSG301_SPECIAL:
                Com_IpduGroupStop(ComConf_ComIPduGroup_MyECU_oCAN_Tx_35f94448);
                Com_IpduGroupStart(ComConf_ComIPduGroup_MyECU_0x123_Tx, TRUE);
                break;

            default:
                // [1] No action required
                break;
        }
    }
    else
    {
        // [1] No action required
    }
}

/*******************************************************************
* Function Name     : Msg300_RxNotification
* DESCRIPTION       : Sets reception flag for Msg300
* PURPOSE           : Indicate reception of Msg300
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_Msg300_Received_Flag
* Global Structures :
* Local Structures  :
* Local Variables   : None
* Called Functions  : None
* AUTHOR            : Naveen
*******************************************************************/
FUNC(void, StartApplication_CODE) Msg300_RxNotification(void)
{
    G_uint8_startapplication_Msg300_Received_Flag = 1U;
}


/*******************************************************************
* Function Name     : VoidFUNC_UpdateMsg300TimeoutStatus
* DESCRIPTION       : Updates timeout state for Msg300
* PURPOSE           : Detect timeout and send status via signal
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_Msg300_Received_Flag
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_timeout_state,
*                     l_uint32_startapplication_timeout_counter
* Called Functions  : Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE)VoidFUNC_UpdateMsg300TimeoutStatus(void)
{
    static uint8  l_uint8_startapplication_startup = 0U;
    static uint8  l_uint8_startapplication_state = TIMEOUT_STATE_IDLE;
    static uint32 l_uint32_startapplication_timeout_counter = 0U;
    static uint8  l_uint8_startapplication_first_rx = 0U;
    static uint8  l_uint8_startapplication_clear = 0U;

    /* First 5 sec -> 0 */
    if (l_uint8_startapplication_startup < 20U)
    {
        l_uint8_startapplication_startup++;

        l_uint8_startapplication_state = TIMEOUT_STATE_IDLE;
    }
    else if (G_uint8_startapplication_Msg300_Received_Flag == 1U)
    {
        G_uint8_startapplication_Msg300_Received_Flag = 0U;

        l_uint8_startapplication_first_rx = 1U;

        l_uint8_startapplication_state =
            (l_uint8_startapplication_state == TIMEOUT_STATE_DETECTED) ?
            TIMEOUT_STATE_CLEARED :
            TIMEOUT_STATE_ACTIVE;

        l_uint8_startapplication_clear =
            (l_uint8_startapplication_state == TIMEOUT_STATE_CLEARED) ? 20U : 0U;

        l_uint32_startapplication_timeout_counter = 0U;
    }
    else if (l_uint8_startapplication_first_rx == 1U)
    {
        if (++l_uint32_startapplication_timeout_counter > STARTAPPLICATION_TIMEOUT_LIMIT)
        {
            l_uint8_startapplication_state = TIMEOUT_STATE_DETECTED;
        }
        else if (l_uint8_startapplication_clear > 0U)
        {
            l_uint8_startapplication_clear--;

            l_uint8_startapplication_state = TIMEOUT_STATE_CLEARED;
        }
        else
        {
            l_uint8_startapplication_state = TIMEOUT_STATE_ACTIVE;
        }
    }
    else
    {
        l_uint8_startapplication_state = TIMEOUT_STATE_ACTIVE;
    }

    Com_SendSignal(
        ComConf_ComSignal_Msg123_Sig2_oMsg_0x123_oCAN_0470f16e_Tx,
        &l_uint8_startapplication_state
    );
}

/*******************************************************************
* Function Name     : VoidFUNC_UpdateComModeStatus
* DESCRIPTION       : Updates communication mode status based on ComM
* PURPOSE           : Convert ComM mode into application signal value
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg123_Sig3,
*                     l_ComM_ModeType_startapplication_mode
* Called Functions  : ComM_GetCurrentComMode, Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_UpdateComModeStatus(void)
{
    uint8 l_uint8_startapplication_Msg123_Sig3 = COMM_STATUS_INVALID;
    ComM_ModeType l_ComM_ModeType_startapplication_mode;

    if (ComM_GetCurrentComMode(ComMConf_ComMUser_CN_CANFD_efd90655, &l_ComM_ModeType_startapplication_mode) == E_OK)
    {
        Com_SendSignal(ComConf_ComSignal_Msg123_Sig3_oMsg_0x123_oCAN_83d63a2d_Tx, &l_ComM_ModeType_startapplication_mode);
    }
    else
    {
        l_uint8_startapplication_Msg123_Sig3 = COMM_STATUS_INVALID;
        Com_SendSignal(ComConf_ComSignal_Msg123_Sig3_oMsg_0x123_oCAN_83d63a2d_Tx, &l_uint8_startapplication_Msg123_Sig3);
    }
}

/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States
* DESCRIPTION       : Validates communication state changes using Msg114
* PURPOSE           : Detect change in received signal
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_prev114,
*                     G_uint8_startapplication_active114,
*                     G_uint8_startapplication_Msg114
* Global Structures :
* Local Structures  :
* Local Variables   : None
* Called Functions  : Com_ReceiveSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States(void)
{
    Com_ReceiveSignal(
        ComConf_ComSignal_Msg114_Sig1_oMsg_0x114_oCAN_683b87b2_Rx,
        &G_uint8_startapplication_Msg114
    );

    if (G_uint8_startapplication_prev114 != G_uint8_startapplication_Msg114)
    {
        G_uint8_startapplication_active = 1U;
    }
    else if(G_uint8_startapplication_deactive == 1U)
    {
        G_uint8_startapplication_active = 0U;
        CANoeAPI_Printf("G_uint8_startapplication_active : %d", G_uint8_startapplication_active);
    }
    else
    {
        // [1] No action required
    }
    G_uint8_startapplication_prev114 = G_uint8_startapplication_Msg114;
}


/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States_NO
* DESCRIPTION       : Requests NO COMMUNICATION mode
* PURPOSE           : Set ComM to NO COMMUNICATION
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_NO(void)
{
    Std_ReturnType l_retVal;
    CANoeAPI_Printf("Request NO COMMUNICATION");
    l_retVal = ComM_RequestComMode(ComMConf_ComMUser_CN_CANFD_efd90655,
                                   COMM_NO_COMMUNICATION);
    if(l_retVal != E_NOT_OK)
    {
        CANoeAPI_Printf("Failed to request NO COMMUNICATION mode, error code: %d", l_retVal);
    }
    G_sint8_startapplication_expected++;
}


/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States_FULL
* DESCRIPTION       : Requests FULL COMMUNICATION mode
* PURPOSE           : Set ComM to FULL
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_FULL(void)
{
    Std_ReturnType l_retVal;
    CANoeAPI_Printf("Request FULL");
    l_retVal = ComM_RequestComMode(ComMConf_ComMUser_CN_CANFD_efd90655,
                                   COMM_FULL_COMMUNICATION);
    if(l_retVal != E_NOT_OK)
    {
        CANoeAPI_Printf("Failed to request FULL COMMUNICATION mode, error code: %d", l_retVal);
    }
    G_sint8_startapplication_expected++;
}


/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States_SILENT
* DESCRIPTION       : Requests SILENT COMMUNICATION mode
* PURPOSE           : Set ComM to SILENT
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_SILENT(void)
{
    G_sint8_startapplication_expected++;
}


/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States_Invalid_State
* DESCRIPTION       : Handles invalid communication state
* PURPOSE           : Placeholder for invalid state handling
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_Invalid_State(void)
{
    G_sint8_startapplication_expected++;
}

/*******************************************************************
* Function Name     : VoidFUNC_Validate_Comm_States_cases
* DESCRIPTION       : Executes communication state transitions based on expected value
* PURPOSE           : Trigger appropriate ComM state request functions
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_expected,
*                     G_uint8_startapplication_active114
* Global Structures :
* Local Structures  :
* Local Variables   : None
* Called Functions  : VoidFUNC_Validate_Comm_States_NO,
*                     VoidFUNC_Validate_Comm_States_FULL,
*                     VoidFUNC_Validate_Comm_States_SILENT,
*                     VoidFUNC_Validate_Comm_States_Invalid_State
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_Comm_States_cases(void)
{
    switch (G_sint8_startapplication_expected)
    {
        case STATE_NO_COMM:
            VoidFUNC_Validate_Comm_States_NO();
            break;

        case STATE_FULL:
            VoidFUNC_Validate_Comm_States_FULL();
            break;

        case STATE_SILENT:
            VoidFUNC_Validate_Comm_States_SILENT();
            break;

        case STATE_INVALID:
            VoidFUNC_Validate_Comm_States_Invalid_State();
            break;

        default:
            // [1] No action required
            break;
    }

    if (G_uint8_startapplication_expected == STATE_INVALID)
    {
        G_uint8_startapplication_expected = STATE_NO_COMM;
        G_uint8_startapplication_deactive = 1U;
    }
    else
    {
        // [1] No action required
    }
}


/*******************************************************************
* Function Name     : VoidFUNC_App_BusOffHandler
* DESCRIPTION       : Handles bus-off event for CAN controller
* PURPOSE           : Notify CanSM and set bus-off flag
* IN PARAMTERS      : par_in_uint8_ControllerId
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_busoff_flag
* Global Structures :
* Local Structures  :
* Local Variables   : None
* Called Functions  : CanSM_ControllerBusOff
* AUTHOR            : Naveen
*******************************************************************/
void VoidFUNC_App_BusOffHandler(uint8 par_in_uint8_ControllerId)
{
    G_uint8_startapplication_busoff_flag = 1U;
    CanSM_ControllerBusOff(par_in_uint8_ControllerId);
}

/*******************************************************************
* Function Name     : VoidFUNC_App_ModeIndication
* DESCRIPTION       : Handles controller mode indication
* PURPOSE           : Reset bus-off flag when controller starts
* IN PARAMTERS      : par_in_uint8_ControllerId,
*                     par_in_CanIf_ControllerModeType_mode
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_busoff_flag
* Global Structures :
* Local Structures  :
* Local Variables   : None
* Called Functions  : CanSM_ControllerModeIndication
* AUTHOR            : Naveen
*******************************************************************/
void VoidFUNC_App_ModeIndication(uint8 par_in_uint8_ControllerId,
                                CanIf_ControllerModeType par_in_CanIf_ControllerModeType_mode)
{
    if (par_in_CanIf_ControllerModeType_mode == CANIF_CS_STARTED)
    {
        G_uint8_startapplication_busoff_flag = 0U;
    }
    else
    {
        // [1] No action required
    }

    /* Forward to CanSM */
    CanSM_ControllerModeIndication(par_in_uint8_ControllerId,
                                  par_in_CanIf_ControllerModeType_mode);
}

/*******************************************************************
* Function Name     : VoidFUNC_UpdateBusOffStatus
* DESCRIPTION       : Updates bus-off monitoring state and signal
* PURPOSE           : Detect bus-off and recovery conditions
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_state,
*                     G_uint8_startapplication_busoff_flag,
*                     G_uint8_startapplication_monitoring_started
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg123_Sig4
* Called Functions  : Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_UpdateBusOffStatus(void)
{
    uint8 l_uint8_startapplication_Msg123_Sig4;

    /* Function called every 250ms */
    static uint8 l_uint8_startapplication_startup_timer = 0U;

    static uint8 l_uint8_startapplication_detect_timer = 0U;
    static uint8 l_uint8_startapplication_recovery_timer = 0U;

    /* ================= STARTUP HANDLING ================= */

    /*
     * First 5 seconds:
     * Signal4 = 0
     * Monitoring not started
     *
     * 250ms x 20 = 5 sec
     */
    if (l_uint8_startapplication_startup_timer < 20U)
    {
        l_uint8_startapplication_startup_timer++;

        G_uint8_startapplication_state =
            BUSOFF_STATE_STOPPED;
    }
    else
    {
        /* ================= STATE MACHINE ================= */

        /* Trigger DETECTED state */
        if (G_uint8_startapplication_busoff_flag == 1U)
        {
            /* State = 1 */
            G_uint8_startapplication_state =
                BUSOFF_STATE_DETECTED;

            /* Hold DETECTED state */
            l_uint8_startapplication_detect_timer = 10U;

            /* Clear trigger */
            G_uint8_startapplication_busoff_flag = 0U;
        }
        else
        {
            /* Hold DETECTED state */
            if (l_uint8_startapplication_detect_timer > 0U)
            {
                l_uint8_startapplication_detect_timer--;

                G_uint8_startapplication_state =
                    BUSOFF_STATE_DETECTED;

                /* Move to RECOVERY */
                if (l_uint8_startapplication_detect_timer == 0U)
                {
                    l_uint8_startapplication_recovery_timer = 10U;
                }
            }
            /* RECOVERY state */
            else if (l_uint8_startapplication_recovery_timer > 0U)
            {
                l_uint8_startapplication_recovery_timer--;

                G_uint8_startapplication_state =
                    BUSOFF_STATE_RECOVERY;
            }
            /* NORMAL state */
            else
            {
                G_uint8_startapplication_state =
                    BUSOFF_STATE_NORMAL;
            }
        }
    }

    /* ================= SIGNAL MAPPING ================= */

    switch (G_uint8_startapplication_state)
    {
        case BUSOFF_STATE_DETECTED:

            /* Value 1:
             * BusOff detected
             */
            l_uint8_startapplication_Msg123_Sig4 =
                SIG4_BUSOFF_DETECTED;
            break;

        case BUSOFF_STATE_RECOVERY:

            /* Value 3:
             * BusOff recovered recently
             */
            l_uint8_startapplication_Msg123_Sig4 =
                SIG4_RECOVERY;
            break;

        case BUSOFF_STATE_STOPPED:

            /* Value 0:
             * Monitoring not started
             */
            l_uint8_startapplication_Msg123_Sig4 =
                SIG4_MONITOR_NOT_STARTED;
            break;

        case BUSOFF_STATE_NORMAL:
        default:

            /* Value 2:
             * BusOff not detected
             */
            l_uint8_startapplication_Msg123_Sig4 =
                SIG4_NO_BUSOFF;
            break;
    }

    /* Send Signal */
    Com_SendSignal(
        ComConf_ComSignal_Msg123_Sig4_oMsg_0x123_oCAN_a3444666_Tx,
        &l_uint8_startapplication_Msg123_Sig4
    );
}

/*******************************************************************
* Function Name     : VoidFUNC_Validate_BusOff_SYS_REQ_019
* DESCRIPTION       : Validates bus-off sequence based on Msg115 input
* PURPOSE           : Execute timed state transitions for requirement 019
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : G_uint8_startapplication_state
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_Msg115,
*                     l_uint8_startapplication_counter
* Called Functions  : Com_ReceiveSignal, CANoeAPI_Printf
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_Validate_BusOff_SYS_REQ_019(void)
{
    uint8 l_uint8_startapplication_Msg115 = 0U;

    /* Read Msg115 */
    Com_ReceiveSignal(
        ComConf_ComSignal_Msg115_Sig1_oMsg_0x115_oCAN_b44f30d7_Rx,
        &l_uint8_startapplication_Msg115
    );


    /* Detect NEW signal */
    if (l_uint8_startapplication_Msg115 !=
        G_uint8_startapplication_prev115)
    {
        G_uint8_startapplication_prev115 =
            l_uint8_startapplication_Msg115;

        CANoeAPI_Printf(
            "Msg115 New Value -> Trigger BusOff"
        );

        /* Trigger SAME BusOff logic */
        G_uint8_startapplication_busoff_flag = 1U;
    }
    else
    {
        /* No action */
    }
}

/*******************************************************************
* Function Name     : VoidFUNC_TriggerMsg127_On301Change
* DESCRIPTION       : Triggers Msg127 transmission when Msg301 changes
* PURPOSE           : Detect change in Msg301_Sig1 and forward value
* IN PARAMTERS      : None
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_currMsg301_Sig1,
*                     l_uint8_startapplication_prevMsg301_Sig1
* Called Functions  : Com_ReceiveSignal, Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
static FUNC(void, StartApplication_CODE) VoidFUNC_TriggerMsg127_On301Change(void)
{
    uint8 l_uint8_startapplication_currMsg301_Sig1 = 0U;
    static uint8 l_uint8_startapplication_prevMsg301_Sig1 = INVALID_SIGNAL;
    uint32 l_uint32_startapplication_SendValue127_Sig1 = 0U;

    Com_ReceiveSignal(
        ComConf_ComSignal_Msg301_Sig1_oMsg_0x301_oCAN_d565cbd3_Rx,
        &l_uint8_startapplication_currMsg301_Sig1
    );

    l_uint32_startapplication_SendValue127_Sig1 = (uint32)l_uint8_startapplication_currMsg301_Sig1;

    if (l_uint8_startapplication_currMsg301_Sig1 != INVALID_SIGNAL)
    {
        if (l_uint8_startapplication_currMsg301_Sig1 !=
            l_uint8_startapplication_prevMsg301_Sig1)
        {
            Com_SendSignal(
                ComConf_ComSignal_Msg127_Sig1_oMsg_0x127_oCAN_90da7bfc_Tx,
                &l_uint32_startapplication_SendValue127_Sig1
            );

            l_uint8_startapplication_prevMsg301_Sig1 =
                l_uint8_startapplication_currMsg301_Sig1;
        }
        else
        {
            // [1] No action required
        }
    }
    else
    {
        // [1] No action required
    }
}

/*******************************************************************
* Function Name     : CanIf_RxIndicationSubDataChecksumRxVerify
* DESCRIPTION       : Verifies received CAN messages based on DLC and data
* PURPOSE           : Filter invalid frames before further processing
* IN PARAMTERS      : CanIfRxPduId, CanId, CanDlc, CanSduPtr
* OUT PARAMTERS     : None
* INOUT PARAMTERS   : None
* Global Variables  : None
* Global Structures :
* Local Structures  :
* Local Variables   : l_uint8_startapplication_index,
*                     l_uint8_startapplication_allAA
* Called Functions  : CANoeAPI_Printf
* AUTHOR            : Naveen
*******************************************************************/
FUNC(Std_ReturnType, CANIF_CODE)CanIf_RxIndicationSubDataChecksumRxVerify(
    PduIdType CanIfRxPduId,
    Can_IdType CanId,
    uint8 CanDlc,
    P2CONST(uint8, AUTOMATIC, CANIF_CBK_DRV_VAR) CanSduPtr
)
{
    uint8 l_uint8_startapplication_index;
    uint8 l_uint8_startapplication_allAA = FLAG_TRUE;

    
    /* Safety check */
    if (CanSduPtr == NULL_PTR)
    {
        return E_NOT_OK;
    }
    else
    {
        // [1] No action required
    }

    CANoeAPI_Printf("RxIndication: PDU=%d ID=0x%X DLC=%d",
                    CanIfRxPduId, CanId, CanDlc);

    /* ================= 0x201 ================= */
    if (CanIfRxPduId == CanIfConf_CanIfRxPduCfg_Msg_0x201_oCAN_2795c90d_Rx)
    {
        if (CanDlc < DLC_LIMIT_0X201)
        {
            CANoeAPI_Printf("ALLOW: 0x201 DLC=%d", CanDlc);
            return E_OK;
        }
        else
        {
            CANoeAPI_Printf("BLOCK: 0x201 DLC=%d", CanDlc);
            return E_NOT_OK;
        }
    }
    else if (CanIfRxPduId == CanIfConf_CanIfRxPduCfg_Msg_0x202_oCAN_e4fda7d7_Rx)
    {
        /* ================= 0x202 ================= */

        if (CanDlc == DLC_EXPECTED_0X202)
        {
            for (l_uint8_startapplication_index = 0U;
                 l_uint8_startapplication_index < DLC_EXPECTED_0X202;
                 l_uint8_startapplication_index++)
            {
                if (CanSduPtr[l_uint8_startapplication_index] != DATA_PATTERN_AA)
                {
                    l_uint8_startapplication_allAA = FLAG_FALSE;
                    break;
                }
                else
                {
                    // [1] No action required
                }
            }

            if (l_uint8_startapplication_allAA == FLAG_TRUE)
            {
                CANoeAPI_Printf("BLOCK: 0x202 ALL BYTES = 0xAA, DLC=8");
                return E_NOT_OK;
            }
            else
            {
                // [1] No action required
            }
        }
        else
        {
            // [1] No action required
        }

        CANoeAPI_Printf("ALLOW: 0x202");
        return E_OK;
    }
    else
    {
        /* ================= DEFAULT ================= */
        CANoeAPI_Printf("ALLOW: DEFAULT PDU");
        return E_OK;
    }
}

/*******************************************************************
* Function Name     : VoidFUNC_Trigger_EventMsgs_On_112
* DESCRIPTION       : Triggers event messages based on Msg112 signal
* PURPOSE           : Send event-based messages only when value changes
* IN PARAMETERS     : None
* OUT PARAMETERS    : None
* INOUT PARAMETERS  : None
* Global Variables  : None
* Local Variables   : l_uint8_startapplication_currVal,
*                     l_uint8_startapplication_prevVal,
*                     l_uint8_startapplication_value
* Called Functions  : Com_ReceiveSignal, Com_SendSignal
* AUTHOR            : Naveen
*******************************************************************/
#define MAX_SIGNAL_VALUE_CHECK 201U
#define MAX_SIGNAL_VALUE 4294967295U
#define MIN_SIGNAL_VALUE_CHECK 202U
#define MIN_SIGNAL_VALUE 0U
#define MID_SIGNAL_VALUE_CHECK 203U
#define MID_SIGNAL_VALUE 2147483647U
static FUNC(void, StartApplication_CODE) VoidFUNC_Trigger_EventMsgs_On_112(void)
{
    uint8 l_uint8_startapplication_currVal = STARTAPPLICATION_INVALID_SIGNAL;
    static uint8 l_uint8_startapplication_prevVal = STARTAPPLICATION_INVALID_SIGNAL;
    uint32 l_uint32_startapplication_value;

    Com_ReceiveSignal(
        ComConf_ComSignal_Msg112_Sig1_oMsg_0x112_oCAN_cc933e2f_Rx,
        &l_uint8_startapplication_currVal
    );

    if(l_uint8_startapplication_currVal == MAX_SIGNAL_VALUE_CHECK)
    {
        l_uint32_startapplication_value = MAX_SIGNAL_VALUE;
    }
    else if(l_uint8_startapplication_currVal == MIN_SIGNAL_VALUE_CHECK)
    {
        l_uint32_startapplication_value = MIN_SIGNAL_VALUE;
    }
    else if(l_uint8_startapplication_currVal == MID_SIGNAL_VALUE_CHECK)
    {
        l_uint32_startapplication_value = MID_SIGNAL_VALUE;
    }
    else
    {
        l_uint32_startapplication_value = (uint32)l_uint8_startapplication_currVal;
    }


    if (l_uint8_startapplication_currVal != l_uint8_startapplication_prevVal)
    {
        Com_SendSignal(ComConf_ComSignal_Msg125_Sig1_oMsg_0x125_oCAN_f3421377_Tx,
                       &l_uint32_startapplication_value);
        Com_SendSignal(ComConf_ComSignal_Msg126_Sig1_oMsg_0x126_oCAN_4caecc99_Tx,
                       &l_uint32_startapplication_value);
        Com_SendSignal(ComConf_ComSignal_Msg127_Sig1_oMsg_0x127_oCAN_90da7bfc_Tx,
                       &l_uint32_startapplication_value);
        Com_SendSignal(ComConf_ComSignal_Sig1_0x502_oMsg_0x502_oCANFD_2bd01e32_Tx,
                       &l_uint32_startapplication_value);
        Com_SendSignal(ComConf_ComSignal_Sig2_0x503_oMsg_0x503_oCANFD_057528a7_Tx,
                       &l_uint32_startapplication_value);

        l_uint8_startapplication_prevVal = l_uint8_startapplication_currVal;
    }
    else
    {
        // [1] No action required
    }
}

void ComTimeout_Msg600(void)
{
    G_uint8_startapplication_timeout_600 = TIMEOUT_FLAG_SET;
}

void ComTimeout_Msg601(void)
{
    G_uint8_startapplication_timeout_601 = TIMEOUT_FLAG_SET;
}

void ComTimeout_Msg602(void)
{
    G_uint8_startapplication_timeout_602 = TIMEOUT_FLAG_SET;
}

/* CALLBACKS */

void ComTimeout_Msg300(void)
{
    G_uint8_startapplication_timeout_300 = TIMEOUT_FLAG_SET;
}

void ComTimeout_Msg301(void)
{
    G_uint8_startapplication_timeout_301 = TIMEOUT_FLAG_SET;
    Com_SendSignal(ComConf_ComSignal_Sig1_0x333_oTimeOut_0x301_oCAN02_47f0f18c_Tx, &G_uint64_startapplication_time);
    Com_TriggerIPDUSend(ComConf_ComIPdu_TimeOut_0x301_oCAN02_283c8789_Tx);
}

void ComTimeout_Msg302(void)
{
    G_uint8_startapplication_timeout_302 = TIMEOUT_FLAG_SET;
}
void ComTimeout_Msg303(void)
{
    CANoeAPI_Printf("Msg303 Timeout occurred");
    Com_SendSignal(ComConf_ComSignal_Sig1_0x333_oTimeOut_0x301_oCAN02_47f0f18c_Tx, &G_uint64_startapplication_time);
}

void App_BusOffHandler(uint8 ControllerId)
{
    G_uint8_startapplication_busoffFlag = 1U;

    CanSM_ControllerBusOff(ControllerId);
}

void App_ModeIndication(
    uint8 ControllerId,
    CanIf_ControllerModeType ControllerMode
)
{
    if (ControllerMode == CANIF_CS_STARTED)
    {
        G_uint8_startapplication_busoffFlag = 0U;
    }
    else
    {
        // [1] No action required
    }

    CanSM_ControllerModeIndication(
        ControllerId,
        ControllerMode
    );
}

#define StartApplication_STOP_SEC_CODE
#include "StartApplication_MemMap.h"

/****************************************************************************/
/*  MISRA deviations                                                        */
/****************************************************************************/
/* Justification for module-specific MISRA deviations:

  MD_StartApplication_2018: MISRA rule: 14.1
      Reason:     Default label is provided as a defensive measure against possible future code changes and to comply with rule 15.3.
      Risk:       There is no risk.
      Prevention: Not applicable.

  MD_StartApplication_STCAL_6050:
    Reason:     Number of distinct function calls depends on the configuration.
    Risk:       There is no risk.
    Prevention: Not applicable.
*/

/**********************************************************************************************************************
  END OF FILE: StartApplication.c
**********************************************************************************************************************/


