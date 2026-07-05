 /* ***************************************************************************
| Project Name: FBL ota Demo
|    Asr: File Name: vMemAccM_Stubs.c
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
| ----------  --------  ----------  ------------------------------------------
| 2020-06-04   1.00.00  prajagopal  - Initial version
|************************************************************************* */

#include <stdio.h>
/* Application */
#include "vMemAccM.h"
#include "vMemAccM_vMemApi.h"

FUNC(Std_ReturnType, VMEMACCM_VMEM_CODE) vMemAccM_vMemReadFunc(vMemAccM_vMemInstanceIdType Instance,vMemAccM_vMemAddressType SourceAddress,
                                                               vMemAccM_vMemDataPtrType TargetAddressPtr,vMemAccM_vMemLengthType Length)
{
  uint8 idx = 0;
  VMEMACCM_DUMMY_STATEMENT(Instance);

  return E_OK;
}

FUNC(Std_ReturnType, VMEMACCM_VMEM_CODE) vMemAccM_vMemWriteFunc(vMemAccM_vMemInstanceIdType Instance,vMemAccM_vMemAddressType TargetAddress,
                                                                vMemAccM_vMemConstDataPtrType SourceAddressPtr, vMemAccM_vMemLengthType Length)
{
  VMEMACCM_DUMMY_STATEMENT(Instance);
  VMEMACCM_DUMMY_STATEMENT(SourceAddress);
  VMEMACCM_DUMMY_STATEMENT(TargetAddressPtr);
  VMEMACCM_DUMMY_STATEMENT(Length);

  return E_OK;
}

FUNC(Std_ReturnType, VMEMACCM_VMEM_CODE) vMemAccM_vMemEraseFunc(vMemAccM_vMemInstanceIdType Instance,vMemAccM_vMemAddressType TargetAddress,vMemAccM_vMemLengthType Length)
{
  VMEMACCM_DUMMY_STATEMENT(Instance);
  VMEMACCM_DUMMY_STATEMENT(TargetAddress);
  VMEMACCM_DUMMY_STATEMENT(Length);

  return E_OK;
}


FUNC(Std_ReturnType, VMEMACCM_VMEM_CODE) vMemAccM_vMemIsBlank(vMemAccM_vMemInstanceIdType InstanceId,vMemAccM_vMemAddressType TargetAddress,vMemAccM_vMemLengthType Length)
{
  VMEMACCM_DUMMY_STATEMENT(Instance);
  VMEMACCM_DUMMY_STATEMENT(TargetAddress);
  VMEMACCM_DUMMY_STATEMENT(Length);

  return E_OK;
}

FUNC(vMemAccM_vMemJobResultType, VMEMACCM_VMEM_CODE) vMemAccM_vMemGetJobResultFunc(vMemAccM_vMemInstanceIdType Instance)
{
  VMEMACCM_DUMMY_STATEMENT(Instance);
  return VMEM_JOB_OK;
}

