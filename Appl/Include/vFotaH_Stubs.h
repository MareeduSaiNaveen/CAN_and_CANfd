/* ***************************************************************************
| Project Name: MSR4 Demo
|    Asr: File Name: VectorDemo_Main.h
|
|  Description: Implementation of the MICROSAR4 Demo
|-----------------------------------------------------------------------------
|               C O P Y R I G H T
|-----------------------------------------------------------------------------
| Copyright (c) 1996-2013 by Vector Informatik GmbH.       All rights reserved.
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
| prajagopal   Prashanth Rajagopal       Vector Informatik GmbH
|-----------------------------------------------------------------------------
|               R E V I S I O N   H I S T O R Y
|-----------------------------------------------------------------------------
| Date        Ver       Author      Description
| ----------  --------  ---------   ------------------------------------------
| 2020-06-26  1.00.00   prajagopal  - Initial version
|************************************************************************* */

#ifndef VFOTAH_STUBS_H
#define VFOTAH_STUBS_H

#include "vSwUpdM.h"
#include "vSwUpdM_Lcfg.h"
#include "vSwUpdM_Appl_Types.h"

void Appl_NvMInvalidate(void);
/***************************************************************************/
/* Macros                                                                  */
/***************************************************************************/
/* None */


/***************************************************************************/
/* Typedefs                                                                */
/***************************************************************************/

extern CONST(vSwUpdM_ProgrammingAttemptsType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultModuleProgAttempts[vSwUpdM_GetSizeOfPartition()][vSwUpdM_GetSizeOfModule()];
extern CONST(vSwUpdM_ProgrammingAttemptsType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultRegionProgAttempts[vSwUpdM_GetSizeOfPartition()][vSwUpdM_GetSizeOfModule()][vSwUpdM_GetSizeOfRegion()];

extern vSwUpdM_UpdateStateType              vSwUpdM_Appl_UpdateState;
extern vSwUpdM_Appl_PartitionInfoType       vSwUpdM_Appl_PartitionInfo[vSwUpdM_GetSizeOfPartition()];
extern vSwUpdM_Appl_ModuleInfoType          vSwUpdM_Appl_ModuleInfo[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule()];
extern vSwUpdM_Appl_RegionInfoType          vSwUpdM_Appl_RegionInfo[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfRegion()];

extern uint32                               vSwUpdM_Appl_SegmentCount[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule()];
extern vSwUpdM_SegmentDynamicAttributesType vSwUpdM_Appl_SegmentAttributes[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfVarSegments()];
extern vSwUpdM_AddressType                  vSwUpdM_Appl_SegmentWriteAddress[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule() * vSwUpdM_GetSizeOfVarSegments()];
extern vSwUpdM_ProgrammingAttemptsType      vSwUpdM_Appl_ModuleProgAttempts[vSwUpdM_GetSizeOfPartition()][vSwUpdM_GetSizeOfModule()];
extern vSwUpdM_ProgrammingAttemptsType      vSwUpdM_Appl_RegionProgAttempts[vSwUpdM_GetSizeOfPartition()][vSwUpdM_GetSizeOfModule()][vSwUpdM_GetSizeOfRegion()];
extern vSwUpdM_ExtendedResumeInfoType       vSwUpdM_Appl_ResumeInfo;

/***************************************************************************/
/* RAM Data                                                                */
/***************************************************************************/

/***************************************************************************/
/* Constant Data                                                           */
/***************************************************************************/

/***************************************************************************/
/* Global Function Prototypes                                              */
/***************************************************************************/


#endif
