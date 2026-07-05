/**********************************************************************************************************************
 *  FILE REQUIRES USER MODIFICATIONS
 *  Template Scope: sections marked with Start and End comments
 *  -------------------------------------------------------------------------------------------------------------------
 *  This file includes template code that must be completed and/or adapted during BSW integration.
 *  The template code is incomplete and only intended for providing a signature and an empty implementation.
 *  It is neither intended nor qualified for use in series production without applying suitable quality measures.
 *  The template code must be completed as described in the instructions given within this file and/or in the.
 *  Technical Reference.
 *  The completed implementation must be tested with diligent care and must comply with all quality requirements which.
 *  are necessary according to the state of the art before its use.
 *********************************************************************************************************************/
/**********************************************************************************************************************
 *  FILE DESCRIPTION
 *  -------------------------------------------------------------------------------------------------------------------
 *             File:  P_Maths.c
 *           Config:  D:/usr/usage/Delivery/CBD15x/CBD1500710/D15/external/Demo/Demo.dpa
 *        SW-C Type:  P_Maths
 *  Generation Time:  2022-10-26 08:39:09
 *
 *        Generator:  MICROSAR RTE Generator Version 4.31.0
 *                    RTE Core Version 4.31.0
 *          License:  CBD1500710
 *
 *      Description:  C-Code implementation template for SW-C <P_Maths>
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of version logging area >>                DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

/* PRQA S 0777, 0779 EOF */ /* MD_MSR_5.1_777, MD_MSR_5.1_779 */

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of version logging area >>                  DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

#include "Rte_P_Maths.h"


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of include and declaration area >>        DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

#define P_MATHS_TRIANGLE_DIRECTION_UP       1
#define P_MATHS_TRIANGLE_DIRECTION_DOWN     0
#define P_MATHS_MAXTRIANGLE                 ((float32)20.0)

float32 P_Maths_TriangleValue;
uint8 P_Maths_TriangleDirection;

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of include and declaration area >>          DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/


/**********************************************************************************************************************
 *
 * Used AUTOSAR Data Types
 *
 **********************************************************************************************************************
 *
 * Primitive Types:
 * ================
 * Rte_DT_REC_Basics_1_0_Echo_0: Real in interval [-FLT_MAX...FLT_MAX] with single precision
 * Rte_DT_REC_Maths_1_0_Triangle_0: Real in interval [-FLT_MAX...FLT_MAX] with single precision
 * boolean: Boolean (standard type)
 * float32: Real in interval [-FLT_MAX...FLT_MAX] with single precision (standard type)
 * sint16: Integer in interval [-32768...32767] (standard type)
 * sint32: Integer in interval [-2147483648...2147483647] (standard type)
 * sint8: Integer in interval [-128...127] (standard type)
 * uint16: Integer in interval [0...65535] (standard type)
 * uint8: Integer in interval [0...255] (standard type)
 *
 * Record Types:
 * =============
 * REC_Basics_1_0_Echo: Record with elements
 *   float32_Basics of type Rte_DT_REC_Basics_1_0_Echo_0
 * REC_Maths_1_0_Triangle: Record with elements
 *   float32_Triangle of type Rte_DT_REC_Maths_1_0_Triangle_0
 *
 *********************************************************************************************************************/


#define P_Maths_START_SEC_CODE
#include "P_Maths_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

/**********************************************************************************************************************
 *
 * Runnable Entity Name: P_Maths_MainFunction
 *
 *---------------------------------------------------------------------------------------------------------------------
 *
 * Executed if at least one of the following trigger conditions occurred:
 *   - triggered on TimingEvent every 50ms
 *
 **********************************************************************************************************************
 *
 * Output Interfaces:
 * ==================
 *   Explicit S/R API:
 *   -----------------
 *   Std_ReturnType Rte_Write_TriangleInterface_Triangle(const REC_Maths_1_0_Triangle *data)
 *
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of documentation area >>                  DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_MainFunction_doc
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of documentation area >>                    DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

FUNC(void, P_Maths_CODE) P_Maths_MainFunction(void) /* PRQA S 0624, 3206 */ /* MD_Rte_0624, MD_Rte_3206 */
{
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of runnable implementation >>             DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_MainFunction
 *********************************************************************************************************************/

  REC_Maths_1_0_Triangle triangleData;

  if (P_Maths_TriangleValue >= P_MATHS_MAXTRIANGLE) {
    P_Maths_TriangleValue = P_MATHS_MAXTRIANGLE;
    P_Maths_TriangleDirection = P_MATHS_TRIANGLE_DIRECTION_DOWN;
  }

  if (P_Maths_TriangleValue <= (-P_MATHS_MAXTRIANGLE)) {
    P_Maths_TriangleValue = -P_MATHS_MAXTRIANGLE;
    P_Maths_TriangleDirection = P_MATHS_TRIANGLE_DIRECTION_UP;
  }

  triangleData.float32_Triangle = P_Maths_TriangleValue;
  (void)Rte_Write_TriangleInterface_Triangle(&triangleData);

  if (P_MATHS_TRIANGLE_DIRECTION_DOWN == P_Maths_TriangleDirection) {
    P_Maths_TriangleValue -= 1;
  }

  if (P_MATHS_TRIANGLE_DIRECTION_UP == P_Maths_TriangleDirection) {
    P_Maths_TriangleValue += 1;
  }

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of runnable implementation >>               DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: P_Maths_SI_MathsInterface_Add
 *
 *---------------------------------------------------------------------------------------------------------------------
 *
 * Executed if at least one of the following trigger conditions occurred:
 *   - triggered by server invocation for OperationPrototype <Add> of PortPrototype <SI_MathsInterface>
 *
 **********************************************************************************************************************
 *
 * Runnable prototype:
 * ===================
 *   void P_Maths_SI_MathsInterface_Add(sint32 operand1, sint32 operand2, float32 *result)
 *
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of documentation area >>                  DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Add_doc
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of documentation area >>                    DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

FUNC(void, P_Maths_CODE) P_Maths_SI_MathsInterface_Add(sint32 operand1, sint32 operand2, P2VAR(float32, AUTOMATIC, RTE_P_MATHS_APPL_VAR) result) /* PRQA S 0624, 3206 */ /* MD_Rte_0624, MD_Rte_3206 */
{
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of runnable implementation >>             DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Add
 *********************************************************************************************************************/

  *result = (float32)operand1 + (float32)operand2;

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of runnable implementation >>               DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: P_Maths_SI_MathsInterface_Divide
 *
 *---------------------------------------------------------------------------------------------------------------------
 *
 * Executed if at least one of the following trigger conditions occurred:
 *   - triggered by server invocation for OperationPrototype <Divide> of PortPrototype <SI_MathsInterface>
 *
 **********************************************************************************************************************
 *
 * Runnable prototype:
 * ===================
 *   Std_ReturnType P_Maths_SI_MathsInterface_Divide(sint32 operand1, sint32 operand2, float32 *result)
 *
 **********************************************************************************************************************
 *
 * Available Application Errors:
 * =============================
 *   RTE_E_SI_MathsInterface_E_DIVISION_BY_ZERO
 *
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of documentation area >>                  DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Divide_doc
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of documentation area >>                    DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

FUNC(Std_ReturnType, P_Maths_CODE) P_Maths_SI_MathsInterface_Divide(sint32 operand1, sint32 operand2, P2VAR(float32, AUTOMATIC, RTE_P_MATHS_APPL_VAR) result) /* PRQA S 0624, 3206 */ /* MD_Rte_0624, MD_Rte_3206 */
{
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of runnable implementation >>             DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Divide (returns application error)
 *********************************************************************************************************************/

  if (0 == operand2) {
    return RTE_E_SI_MathsInterface_E_DIVISION_BY_ZERO;
  }

  *result = (float32)operand1 / (float32)operand2;

  return RTE_E_OK;

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of runnable implementation >>               DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: P_Maths_SI_MathsInterface_Multiply
 *
 *---------------------------------------------------------------------------------------------------------------------
 *
 * Executed if at least one of the following trigger conditions occurred:
 *   - triggered by server invocation for OperationPrototype <Multiply> of PortPrototype <SI_MathsInterface>
 *
 **********************************************************************************************************************
 *
 * Runnable prototype:
 * ===================
 *   void P_Maths_SI_MathsInterface_Multiply(sint32 operand1, sint32 operand2, float32 *result)
 *
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of documentation area >>                  DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Multiply_doc
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of documentation area >>                    DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

FUNC(void, P_Maths_CODE) P_Maths_SI_MathsInterface_Multiply(sint32 operand1, sint32 operand2, P2VAR(float32, AUTOMATIC, RTE_P_MATHS_APPL_VAR) result) /* PRQA S 0624, 3206 */ /* MD_Rte_0624, MD_Rte_3206 */
{
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of runnable implementation >>             DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Multiply
 *********************************************************************************************************************/

  *result = (float32)operand1 * (float32)operand2;

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of runnable implementation >>               DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/
}

/**********************************************************************************************************************
 *
 * Runnable Entity Name: P_Maths_SI_MathsInterface_Substract
 *
 *---------------------------------------------------------------------------------------------------------------------
 *
 * Executed if at least one of the following trigger conditions occurred:
 *   - triggered by server invocation for OperationPrototype <Substract> of PortPrototype <SI_MathsInterface>
 *
 **********************************************************************************************************************
 *
 * Runnable prototype:
 * ===================
 *   void P_Maths_SI_MathsInterface_Substract(sint32 operand1, sint32 operand2, float32 *result)
 *
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of documentation area >>                  DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Substract_doc
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of documentation area >>                    DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

FUNC(void, P_Maths_CODE) P_Maths_SI_MathsInterface_Substract(sint32 operand1, sint32 operand2, P2VAR(float32, AUTOMATIC, RTE_P_MATHS_APPL_VAR) result) /* PRQA S 0624, 3206 */ /* MD_Rte_0624, MD_Rte_3206 */
{
/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of runnable implementation >>             DO NOT CHANGE THIS COMMENT!
 * Symbol: P_Maths_SI_MathsInterface_Substract
 *********************************************************************************************************************/

  *result = (float32)operand1 - (float32)operand2;

/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of runnable implementation >>               DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/
}


#define P_Maths_STOP_SEC_CODE
#include "P_Maths_MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of function definition area >>            DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of function definition area >>              DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << Start of removed code area >>                   DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/


/**********************************************************************************************************************
 * DO NOT CHANGE THIS COMMENT!           << End of removed code area >>                     DO NOT CHANGE THIS COMMENT!
 *********************************************************************************************************************/

/**********************************************************************************************************************
 MISRA 2012 violations and justifications
 *********************************************************************************************************************/

/* module specific MISRA deviations:
   MD_Rte_0624:  MISRA rule: Rule8.3
     Reason:     This MISRA violation is a consequence from the RTE requirements [SWS_Rte_01007] [SWS_Rte_01150].
                 The typedefs are never used in the same context.
     Risk:       No functional risk. Only a cast to uint8* is performed.
     Prevention: Not required.

   MD_Rte_3206:  MISRA rule: Rule2.7
     Reason:     The parameter are not used by the code in all possible code variants.
     Risk:       No functional risk.
     Prevention: Not required.

*/
