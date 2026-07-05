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
 *              File: StartApplicationCanIf.c
 *       Description: This CDD implementation allows to communicate with the Start Application via CanIf.
 *********************************************************************************************************************/

#define STARTAPPLICATION_CANIF_SOURCE

/**********************************************************************************************************************
  INCLUDES
**********************************************************************************************************************/
#include "Rte_StartApplicationCanIf.h" /* PRQA S 0857 */ /* MD_MSR_1.1_857 */
#include "StartApplicationCanIf_Cbk.h"
#include "CanIf.h"

/**********************************************************************************************************************
  LOCAL MACROS
**********************************************************************************************************************/
#if !defined (STARTAPPLICATIONCANIF_LOCAL)
# define STARTAPPLICATIONCANIF_LOCAL static
#endif
#define STARTAPPLICATIONCANIF_SDU_LEN       (0x08u)
#define STARTAPPLICATIONCANIF_CTRL_BYTE_POS (0x00u)
#define STARTAPPLICATIONCANIF_DATA_BYTE_POS (0x01u)
#define STARTAPPLICATIONCANIF_INVALID_VALUE (0xFFu)
#define STARTAPPLICATIONCANIF_COMMUNICATION_MAX_DATA_SIZE (508u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_SF (0x00u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_FF (0x10u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_CF (0x20u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_FC (0x30u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_UPPER_LENGTH_MASK (0x0700u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_SINGLE_BYTE_FRAME_TYPE_MASK (0xF0u)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_SINGLE_BYTE_LENGTH_MASK (0x0Fu)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_LOWER_LENGTH_MASK (0xFFu)
#define STARTAPPLICATIONCANIF_SIMPLE_CANTP_8BITS_SHIFT (0x8u)

/**********************************************************************************************************************
 *  LOCAL FUNCTION PROTOTYPES
 *********************************************************************************************************************/
#define StartApplicationCanIf_START_SEC_CODE
#include "StartApplicationCanIf_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_19.1 */

STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_TxCtrlData(void);
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_FcTxLargeData(void);
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Reset_SimpleCanTpInfo(void);
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_HandleSimpleCanTp_TxLargeData(void);
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_HandleSimpleCanTp_RxLargeData(P2CONST(uint8, AUTOMATIC, STARTAPPLICATIONCANIF_CODE) payload, VAR(uint16, AUTOMATIC) length);
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_MemCpy(P2VAR(void, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_VAR) destination, P2CONST(void, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_DATA) source, uint32_least num);

/**********************************************************************************************************************
  LOCAL DATA PROTOTYPES
**********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL VAR(uint8, StartApplicationCanIf_CONST) StartApplicationCanIf_FC[] = { STARTAPPLICATIONCANIF_SIMPLE_CANTP_FC, 0u, 0u, 0u, 0u, 0u, 0u, 0u };

/**********************************************************************************************************************
 *  RUNNABLES
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Init
 * Description: Executed once after the RTE is started
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Init(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint16_least i;
    for (i = 0u; i < STARTAPPLICATIONCANIF_COMMUNICATION_MAX_DATA_SIZE; i++)
    {
        Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Data[i] = 0u;
        Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Data[i] = 0u;
    }
    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Length = 0u;
    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->NewDataFlag = FALSE;
    Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Length = 0u;
    Rte_Pim_PimTxLargeDataControlCommunicationInfo()->NewDataFlag = FALSE;
    Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = 0u;
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 0u;
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag = FALSE;
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime = 5000u;
    *Rte_Pim_PimRxCtrlSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    *Rte_Pim_PimRxDataSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    *Rte_Pim_PimTxCtrlSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    *Rte_Pim_PimTxDataSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    *Rte_Pim_PimLastReceivedRxValue() = STARTAPPLICATIONCANIF_LAST_RX_VALUE_CTRL;
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_OnDataRec_TxCtrl
 * Description: Forward an incoming value for TxCtrl to the CanIf
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_OnDataRec_TxCtrl(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 txCtrlSigValue = STARTAPPLICATIONCANIF_INVALID_VALUE;

    (void)Rte_Read_PpTxCtrl_DeGeneric(&txCtrlSigValue);

    Rte_Enter_ExArCanIfTransmission();
    *Rte_Pim_PimTxCtrlSigValue() = txCtrlSigValue;
    Rte_Exit_ExArCanIfTransmission();

    StartApplicationCanIf_Transmit_TxCtrlData();
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_OnDataRec_TxData
 * Description: Forward an incoming value for TxData to the CanIf
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_OnDataRec_TxData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 txDataSigValue = STARTAPPLICATIONCANIF_INVALID_VALUE;

    (void)Rte_Read_PpTxData_DeGeneric(&txDataSigValue);

    Rte_Enter_ExArCanIfTransmission();
    *Rte_Pim_PimTxDataSigValue() = txDataSigValue;
    Rte_Exit_ExArCanIfTransmission();

    StartApplicationCanIf_Transmit_TxCtrlData();
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_OnDataRec_TxLargeData
 * Description: Forward an incoming value for Tx Large Data Control Communication to the CanIf
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_OnDataRec_TxLargeData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    DtLargeDataControlCommunicationDataElementType data;
    Std_ReturnType retVal;
    uint16 i;

    retVal = Rte_Receive_PpTxLargeData_DeLargeDataControlCommunication(&data);
    Rte_Enter_ExArCanIfTransmission_LargeData();
    Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Length = data.Length;
    for (i = 0; i < data.Length; i++)
    {
        Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Data[i] = data.Value[i];
    }
    Rte_Exit_ExArCanIfReception_LargeData();
    if (retVal == RTE_E_OK)
    {
        StartApplicationCanIf_HandleSimpleCanTp_TxLargeData();
    }
}
/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Transmit_RxCtrlData
 * Description: Forward the latest RxCtrl/RxData value to the StartApplication
 *              Triggered on TimingEvent every 50ms
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_RxCtrlData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    EnumLastReceivedRxValueType lastReceivedRxValue;
    uint8 rxCtrlSigValue;
    uint8 rxDataSigValue;

    Rte_Enter_ExArCanIfReception();
    /* read global data values */
    lastReceivedRxValue = *Rte_Pim_PimLastReceivedRxValue();
    rxCtrlSigValue = *Rte_Pim_PimRxCtrlSigValue();
    rxDataSigValue = *Rte_Pim_PimRxDataSigValue();

    /* set global data values to invalid to prevent further forwarding of the same value */
    *Rte_Pim_PimRxCtrlSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    *Rte_Pim_PimRxDataSigValue() = STARTAPPLICATIONCANIF_INVALID_VALUE;
    Rte_Exit_ExArCanIfReception();

    /* process local data */
    if ( (lastReceivedRxValue == STARTAPPLICATIONCANIF_LAST_RX_VALUE_CTRL) && /* RxCtrl was received last */
         (rxCtrlSigValue != STARTAPPLICATIONCANIF_INVALID_VALUE) ) /* RxCtrl has valid value (was not sent yet) */
    {
        if (rxDataSigValue != STARTAPPLICATIONCANIF_INVALID_VALUE)
        {
            (void)Rte_Write_PpRxData_DeGeneric(rxDataSigValue);
        }
        (void)Rte_Write_PpRxCtrl_DeGeneric(rxCtrlSigValue);
    }
    if ( (lastReceivedRxValue == STARTAPPLICATIONCANIF_LAST_RX_VALUE_DATA) && /* RxData was received last */
         (rxDataSigValue != STARTAPPLICATIONCANIF_INVALID_VALUE) ) /* RxData has valid value (was not sent yet) */
    {
        if (rxCtrlSigValue != STARTAPPLICATIONCANIF_INVALID_VALUE)
        {
            (void)Rte_Write_PpRxCtrl_DeGeneric(rxCtrlSigValue);
        }
        (void)Rte_Write_PpRxData_DeGeneric(rxDataSigValue);
    }
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Transmit_RxLargeData
 * Description: Forward the latest Rx Large Data Control Communication value to the StartApplication
 *              Triggered on TimingEvent every 500ms
 *
 *********************************************************************************************************************/
FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_RxLargeData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    DtLargeDataControlCommunicationDataElementType data;
    boolean newDataFlag;

    Rte_Enter_ExArCanIfReception_LargeData();
    /* read global data values */
    newDataFlag = Rte_Pim_PimRxLargeDataControlCommunicationInfo()->NewDataFlag;
    data.Length = Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Length;
    if (newDataFlag == TRUE) /* copy value only if new value is available */
    {
        StartApplicationCanIf_MemCpy(data.Value, Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Data, data.Length);
        /* set global NewDataFlag to FALSE to prevent further forwarding of the same value */
        Rte_Pim_PimRxLargeDataControlCommunicationInfo()->NewDataFlag = FALSE;
    }
    Rte_Exit_ExArCanIfReception_LargeData();
    if (newDataFlag == TRUE)
    {
        (void)Rte_Send_PpRxLargeData_DeLargeDataControlCommunication(&data);
    }
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Cyclic10ms
 * Description: Called every 0.01 seconds
 *
 *********************************************************************************************************************/
FUNC(void, StartApplication_CODE) StartApplicationCanIf_Cyclic10ms(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Rte_Enter_ExArCanIfSimpleCanTpInfo();
    if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag)
    {
        if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength < Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength)
        {
            // Decrease the transmission timeout time by 10ms while a transmission is ongoing and the data transfer is not completed.
            Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime -= 10u;
        }
        // Abort the active transmission
        if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime == 0u)
        {
            StartApplicationCanIf_Reset_SimpleCanTpInfo();
        }
    }
    Rte_Exit_ExArCanIfSimpleCanTpInfo();
}

/**********************************************************************************************************************
 *  CALLBACKS
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Callback Name: StartApplicationRxIndication
 * Description: Store new RxCtrl/RxData values received from the CanIf
 *
 *********************************************************************************************************************/
FUNC(void, STARTAPPLICATIONCANIF_CODE) StartApplicationRxIndication(
    PduIdType RxPduId,
    P2CONST(PduInfoType, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_DATA) PduInfoPtr) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 payload[8];
    uint16 length, i;

    if (RxPduId == StartApplicationCanIfConf_CddComIfUpperLayerRxPdu_StartApplication_CC_Pdu_CanIfCdd_Rx)
    {
        if (PduInfoPtr->SduLength >= 2u) /* PDU is long enough for accessing data buffer */
        {
            if (PduInfoPtr->SduDataPtr[STARTAPPLICATIONCANIF_DATA_BYTE_POS] != STARTAPPLICATIONCANIF_INVALID_VALUE) /* value for RxData is valid */
            {
                Rte_Enter_ExArCanIfReception();
                *Rte_Pim_PimRxDataSigValue() = PduInfoPtr->SduDataPtr[STARTAPPLICATIONCANIF_DATA_BYTE_POS];
                *Rte_Pim_PimLastReceivedRxValue() = STARTAPPLICATIONCANIF_LAST_RX_VALUE_DATA;
                Rte_Exit_ExArCanIfReception();
            }
            if (PduInfoPtr->SduDataPtr[STARTAPPLICATIONCANIF_CTRL_BYTE_POS] != STARTAPPLICATIONCANIF_INVALID_VALUE) /* value for RxCtrl is valid */
            {
                Rte_Enter_ExArCanIfReception();
                *Rte_Pim_PimRxCtrlSigValue() = PduInfoPtr->SduDataPtr[STARTAPPLICATIONCANIF_CTRL_BYTE_POS];
                *Rte_Pim_PimLastReceivedRxValue() = STARTAPPLICATIONCANIF_LAST_RX_VALUE_CTRL;
                Rte_Exit_ExArCanIfReception();
            }
        }
    }
    if (RxPduId == StartApplicationCanIfConf_CddComIfUpperLayerRxPdu_StartApplication_CCLD_Pdu_CanIfCdd_Rx)
    {
        if (PduInfoPtr->SduLength >= 2u) /* PDU is long enough for accessing data buffer */
        {
            Rte_Enter_ExArCanIfReception_LargeData();
            length = PduInfoPtr->SduLength;
            for (i = 0; i < length; i++) {
                payload[i] = PduInfoPtr->SduDataPtr[i];
            }
            Rte_Exit_ExArCanIfReception_LargeData();
            StartApplicationCanIf_HandleSimpleCanTp_RxLargeData(payload, length);
        }
    }
}

/**********************************************************************************************************************
 *  LOCAL FUNCTIONS
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplicationCanIf_Transmit_TxCtrlData
 * Description: Forward latest values for TxCtrl and TxData to the CanIf
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_TxCtrlData(
    void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 txCtrlDataOut[STARTAPPLICATIONCANIF_SDU_LEN] = {
        STARTAPPLICATIONCANIF_INVALID_VALUE,
        STARTAPPLICATIONCANIF_INVALID_VALUE,
        0x00u,
        0x00u,
        0x00u,
        0x00u,
        0x00u,
        0x00u
    };
    PduInfoType pduInfoTxCtrlData;

    Rte_Enter_ExArCanIfTransmission();
    txCtrlDataOut[STARTAPPLICATIONCANIF_CTRL_BYTE_POS] = *Rte_Pim_PimTxCtrlSigValue();
    txCtrlDataOut[STARTAPPLICATIONCANIF_DATA_BYTE_POS] = *Rte_Pim_PimTxDataSigValue();
    Rte_Exit_ExArCanIfTransmission();

    pduInfoTxCtrlData.SduLength = STARTAPPLICATIONCANIF_SDU_LEN;
    pduInfoTxCtrlData.SduDataPtr = txCtrlDataOut;

    (void)CanIf_Transmit(CanIfConf_CanIfTxPduCfg_StartApplication_CC_Pdu_CanIfCdd_Tx, &pduInfoTxCtrlData);
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplicationCanIf_HandleSimpleCanTp_RxLargeData
 * Description: Forward latest values for RxLargeData to the StartApplication SWC or directly reply to a flow control 
 *              by sending the next TxLargeData to the CanIf
 *                        |  Byte 0  |  Byte 0  | Byte 1   | Byte ... | Byte 7   |
 * Frametype              | bit 7..4 | bit 3..0 | bit 7..0 | bit 7..0 | bit 7..0 | Description
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Single Frame (SF)      |   0x0    |  length  |   data   |   data   |   data   | Data <= 7 byte, no response expected.
 *                        |          |          |          |          |          | Not used bytes are set to 0x00
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * First Frame (FF)       |   0x1    |  length  |  length  |   data   |   data   | Data > 7 byte, 12bit for length of complete payload.
 *                        |          |          |          |          |          | Length indicates when transmission is completed.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Consecutive Frame (CF) |   0x2    |   0x0    |   data   |   data   |   data   | Send next message after FlowControl was received.
 *                        |          |          |          |          |          | Not used bytes are set to 0x00.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Flow Control (FC)      |   0x3    | 0x0 (CTS)|   0x0    |   0x0    |   0x0    | Receiver sends this for each received frame to signal
 *                        |          |          |          |          |          | to the sender that it can send the next CF.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_HandleSimpleCanTp_RxLargeData(
    P2CONST(uint8, AUTOMATIC, STARTAPPLICATIONCANIF_CODE) payload, 
    VAR(uint16, AUTOMATIC) length) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint16 i, simpleCanTpLength, transmittedBytes, expectedBytes, bytesToCopy;

    if (length == STARTAPPLICATIONCANIF_SDU_LEN)
    {
        Rte_Enter_ExArCanIfReception_LargeData();
        Rte_Enter_ExArCanIfSimpleCanTpInfo();
        switch (payload[0] & STARTAPPLICATIONCANIF_SIMPLE_CANTP_SINGLE_BYTE_FRAME_TYPE_MASK)
        {
            case STARTAPPLICATIONCANIF_SIMPLE_CANTP_SF:
            {
                expectedBytes = payload[0] & STARTAPPLICATIONCANIF_SIMPLE_CANTP_SINGLE_BYTE_LENGTH_MASK;
                Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Length = expectedBytes;
                for (i = 0; i < expectedBytes; i++)
                {
                    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Data[i] = payload[i + 1];
                }
                Rte_Pim_PimRxLargeDataControlCommunicationInfo()->NewDataFlag = TRUE;
                Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = 0u;
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 0u;
                // Ongoing transmission flag will be kept true till response is sent to tester via TxLargeData
                // or the timeout timer expires.
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag = TRUE;
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime = 5000u;
                break;
            }
            case STARTAPPLICATIONCANIF_SIMPLE_CANTP_FF:
            {
                simpleCanTpLength = (uint16)((payload[0] & STARTAPPLICATIONCANIF_SIMPLE_CANTP_SINGLE_BYTE_LENGTH_MASK)
                                              << STARTAPPLICATIONCANIF_SIMPLE_CANTP_8BITS_SHIFT);
                simpleCanTpLength |= (uint16)(payload[1]);
                Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Length = simpleCanTpLength;
                for (i = 0; i < 6; i++)
                {
                    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Data[i] = payload[i + 2];
                }
                Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = simpleCanTpLength;
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 6u;
                // Ongoing transmission flag will be kept true till response in send to tester via TxLargeData
                // or the timeout timer expires.
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag = TRUE;
                Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime = 5000u;
                StartApplicationCanIf_Transmit_FcTxLargeData();
                break;
            }
            case STARTAPPLICATIONCANIF_SIMPLE_CANTP_CF:
            {
                transmittedBytes = Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength;
                expectedBytes = Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength;
                // Calculate number of bytes that contained in the next incomming RxLargeData message
                if (transmittedBytes + 7 < expectedBytes)
                {
                    bytesToCopy = 7u;
                }
                else
                {
                    bytesToCopy = expectedBytes - transmittedBytes;
                }
                for (i = 0; i < bytesToCopy; i++)
                {
                    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->Data[i + transmittedBytes] = payload[i + 1];
                }
                transmittedBytes += bytesToCopy;
                if (transmittedBytes < expectedBytes)
                {
                    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = transmittedBytes;
                    StartApplicationCanIf_Transmit_FcTxLargeData();
                }
                else if (transmittedBytes == expectedBytes)
                {
                    // RxLargeData received completly and can be forwarded to the StartApplication SWC.
                    Rte_Pim_PimRxLargeDataControlCommunicationInfo()->NewDataFlag = TRUE;
                    // Reset the counter for the upcomming TxLargeData transmission
                    // which is expected from the StartApplication SWC.
                    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 0u;
                    Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = 0u;
                }
                break;
            }
            case STARTAPPLICATIONCANIF_SIMPLE_CANTP_FC:
            {
                if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag == 1u)
                {
                    StartApplicationCanIf_HandleSimpleCanTp_TxLargeData();
                }
                break;
            }
        }
        Rte_Exit_ExArCanIfSimpleCanTpInfo();
        Rte_Exit_ExArCanIfReception_LargeData();
    }
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplicationCanIf_HandleSimpleCanTp_TxLargeData
 * Description: Forward latest values for RxLargeData to the StartApplication SWC or directly reply a flow control
 *              by sending the next TxLargeData to the CanIf
 *                        |  Byte 0  |  Byte 0  | Byte 1   | Byte ... | Byte 7   |
 * Frametype              | bit 7..4 | bit 3..0 | bit 7..0 | bit 7..0 | bit 7..0 | Description
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Single Frame (SF)      |   0x0    |  length  |   data   |   data   |   data   | Data <= 7 byte, no response expected.
 *                        |          |          |          |          |          | Not used bytes are set to 0x00
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * First Frame (FF)       |   0x1    |  length  |  length  |   data   |   data   | Data > 7 byte, 12bit for length of complete payload.
 *                        |          |          |          |          |          | Length indicates when transmission is completed.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Consecutive Frame (CF) |   0x2    |   0x0    |   data   |   data   |   data   | Send next message after FlowControl was received.
 *                        |          |          |          |          |          | Not used bytes are set to 0x00.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 * Flow Control (FC)      |   0x3    | 0x0 (CTS)|   0x0    |   0x0    |   0x0    | Receiver sends this for each received frame to signal
 *                        |          |          |          |          |          | to the sender that it can send the next CF.
 * -----------------------+----------+----------+----------+----------+----------+------------------------------------------------------
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_HandleSimpleCanTp_TxLargeData(
    void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    uint8 payload[] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    PduInfoType txLargeData;
    uint16 i, length, nextPayloadLength;

    txLargeData.SduLength = 8u;
    txLargeData.SduDataPtr = payload;

    Rte_Enter_ExArCanIfTransmission_LargeData();
    Rte_Enter_ExArCanIfSimpleCanTpInfo();
    length = Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Length;
    if (length <= 7)
    {
        // Prepare single frame
        txLargeData.SduDataPtr[0] = STARTAPPLICATIONCANIF_SIMPLE_CANTP_SF | (uint8)length;
        for (i = 0; i < length; i++)
        {
            txLargeData.SduDataPtr[i + 1] = Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Data[i];
        }
        // In case only a single frame is transmitted as response to the tester the ongoing transmission is completed.
        StartApplicationCanIf_Reset_SimpleCanTpInfo();
        (void)CanIf_Transmit(CanIfConf_CanIfTxPduCfg_StartApplication_CCLD_Pdu_CanIfCdd_Tx, &txLargeData);
    }
    else
    {
        // Prepare first frame
        if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength == 0u)
        {
            txLargeData.SduDataPtr[0] = STARTAPPLICATIONCANIF_SIMPLE_CANTP_FF | (uint8)((length & STARTAPPLICATIONCANIF_SIMPLE_CANTP_UPPER_LENGTH_MASK) >> STARTAPPLICATIONCANIF_SIMPLE_CANTP_8BITS_SHIFT);
            txLargeData.SduDataPtr[1] = (uint8)(length & STARTAPPLICATIONCANIF_SIMPLE_CANTP_LOWER_LENGTH_MASK);
            for (i = 0; i < 6; i++)
            {
                txLargeData.SduDataPtr[i + 2] = Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Data[i];
            }
            Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = length;
            Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 6u;
            (void)CanIf_Transmit(CanIfConf_CanIfTxPduCfg_StartApplication_CCLD_Pdu_CanIfCdd_Tx, &txLargeData);
        }
        else
        {
            txLargeData.SduDataPtr[0] = STARTAPPLICATIONCANIF_SIMPLE_CANTP_CF;
            if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength + 7 < Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength)
            {
                nextPayloadLength = 7u;
            }
            else
            {
                nextPayloadLength = Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength - Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength;
            }
            for (i = 0; i < nextPayloadLength; i++)
            {
                txLargeData.SduDataPtr[i + 1] = Rte_Pim_PimTxLargeDataControlCommunicationInfo()->Data[Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength + i];
            }
            Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength += nextPayloadLength;
            (void)CanIf_Transmit(CanIfConf_CanIfTxPduCfg_StartApplication_CCLD_Pdu_CanIfCdd_Tx, &txLargeData);
            if (Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength == Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength)
            {
                // In case all expected bytes are transmitted, 
                // the ongoing transmission is completed and the SimpleCanTpInfo can be resetted for the next incomming transmission.
                StartApplicationCanIf_Reset_SimpleCanTpInfo();
            }
        }
    }
    Rte_Exit_ExArCanIfSimpleCanTpInfo();
    Rte_Exit_ExArCanIfTransmission_LargeData();
}

/**********************************************************************************************************************
 *
 * Local Function Entity Name: StartApplicationCanIf_MemCpy
 * Description: Copy values byte-wise from a source array to a given destination with the given length
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_MemCpy(P2VAR(void, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_VAR) destination, P2CONST(void, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_DATA) source, uint32_least num) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    P2CONST(uint8, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_DATA) src = source;
    P2VAR(uint8, AUTOMATIC, STARTAPPLICATIONCANIF_APPL_VAR) dst = destination;
    uint32_least i;
    for (i = 0u; i < num; i++)
    {
        dst[i] = src[i];
    }
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Transmit_FcTxLargeData
 * Description: Transmit a flow control message via Tx Large Data Control Communication to the CanIf
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Transmit_FcTxLargeData(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    PduInfoType flowControl;

    flowControl.SduDataPtr = StartApplicationCanIf_FC;
    flowControl.SduLength = 8u;
    (void)CanIf_Transmit(CanIfConf_CanIfTxPduCfg_StartApplication_CCLD_Pdu_CanIfCdd_Tx, &flowControl);
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: StartApplicationCanIf_Reset_SimpleCanTpInfo
 * Description: Reset the SimpleCanTpInfo data.
 *
 *********************************************************************************************************************/
STARTAPPLICATIONCANIF_LOCAL FUNC(void, StartApplicationCanIf_CODE) StartApplicationCanIf_Reset_SimpleCanTpInfo(void) /* PRQA S 0850 */ /* MD_MSR_19.8 */
{
    Rte_Enter_ExArCanIfSimpleCanTpInfo();
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionOngoingFlag = 0u;
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmissionTimeoutTime = 0u;
    Rte_Pim_PimSimpleCanTpCcldInfo()->TransmittedLength = 0u;
    Rte_Pim_PimSimpleCanTpCcldInfo()->ExpectedLength = 0u;
    Rte_Exit_ExArCanIfSimpleCanTpInfo();
}

#define StartApplicationCanIf_STOP_SEC_CODE
#include "StartApplicationCanIf_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

/**********************************************************************************************************************
  END OF FILE: StartApplicationCanIf.c
**********************************************************************************************************************/

