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
| prajagopal     Prashanth R            Vector Informatik GmbH
|-----------------------------------------------------------------------------
|               R E V I S I O N   H I S T O R Y
|-----------------------------------------------------------------------------
| Date        Ver       Author  Description
| ----------  --------  ------  ----------------------------------------------
| 2020-06-26   1.00.00     prajagopal  - Initial version
|************************************************************************* */

#ifndef VSWUPDM_APPL_TYPES_H
#define VSWUPDM_APPL_TYPES_H

#include "vSwUpdM.h"

/* TODO by integrator: Required number of array entries must be adapted to actual configuration */
#define VSWUPDM_APPL_MAX_REGION_COUNT_PER_MODULE              1u    /*! Maximum number of memory regions per vSwUpdM software module. */
#define VSWUPDM_APPL_EXTERNAL_SEGMENT_COUNT                   16u   /*! Maximum number of segments that max be downloaded per software module (logical block). */
#define VSWUPDM_APPL_MAX_RESERVED_SEGMENT_COUNT_PER_MODULE    3u    /*! Maximum number of reserved segments (e.g. to store validity patterns) per vSwUpdM software module. */
/*! Maximum number of internal segments (including gaps between external and/or reserved segments). */
#define VSWUPDM_APPL_INTERNAL_SEGMENT_COUNT \
  (((VSWUPDM_APPL_MAX_REGION_COUNT_PER_MODULE + VSWUPDM_APPL_EXTERNAL_SEGMENT_COUNT + VSWUPDM_APPL_MAX_RESERVED_SEGMENT_COUNT_PER_MODULE) * 2u) + 1u)

/* Adapted by Prashanth */
typedef struct
{
	vSwUpdM_PartitionIdType PartId;
	vSwUpdM_PartitionHandleIdType PartHandle;
	vSwUpdM_PartitionRevisionType Revision;
	vSwUpdM_PartitionStateType State;
	vSwUpdM_ValidType Valid;
} vSwUpdM_Appl_PartitionInfoType;

typedef struct
{
	vSwUpdM_ModuleIdType ModuleId;
	vSwUpdM_ModuleRevisionType Revision;
	vSwUpdM_ModuleStateType State;
	vSwUpdM_ValidType Valid;
	boolean Active;
} vSwUpdM_Appl_ModuleInfoType;

typedef struct
{
	vSwUpdM_AddressType	EraseAddress;
	vSwUpdM_RegionStateType State;
} vSwUpdM_Appl_RegionInfoType;


#endif