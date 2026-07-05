/**********************************************************************************************************************
 *  FILE REQUIRES USER MODIFICATIONS
 *  Template Scope: whole file
 *  -------------------------------------------------------------------------------------------------------------------
 *  This file includes template code that must be completed and/or adapted during BSW integration. The template code is
 *  incomplete and only intended for providing a signature and an empty implementation. It is neither intended nor
 *  qualified for use in series production without applying suitable quality measures. The template code must be
 *  completed as described in the instructions given within this file and/or in the TechnicalReference. The completed
 *  implementation must be tested with diligent care and must comply with all quality requirements which are necessary
 *  according to the state of the art before its use.
 *********************************************************************************************************************/

 /**********************************************************************************************************************
 *  COPYRIGHT
 *  -------------------------------------------------------------------------------------------------------------------
 *  \verbatim
 *  Copyright (c) 2020 by Vector Informatik GmbH.                                                  All rights reserved.
 *
 *                This software is copyright protected and proprietary to Vector Informatik GmbH.
 *                Vector Informatik GmbH grants to you only those rights as set out in the license conditions.
 *                All other rights remain with Vector Informatik GmbH.
 *  \endverbatim
 *  -------------------------------------------------------------------------------------------------------------------
 *  FILE DESCRIPTION
 *  -----------------------------------------------------------------------------------------------------------------*/
/*!        \file  _vSwUpdM_Appl.c
 *        \brief  vSwUpdM template source file
 *
 *      \details  Template to demonstrate the usage of the vSwUpdM callout functions.
 *                Must only be used for demonstration purposes.
 *
 * The vSwUpdM needs to keep track of the state of the ECUs flash memory, the progress of a download and the validity
 * of the downloaded information. This information is structured as followed:
 *
 *  Dynamic vSwUpdM State:
 *      {
 *        Update State,
 *        Resume Information,
 *        For each partition:
 *             {
 *                Partition State,
 *                Partition Validity,
 *                Partition Revision Number
 *                For each vSwUpdM Software Module (logical block) within the partition:
 *                    {
 *                         Module State,
 *                         Module Validity,
 *                         Module Revision Number,
 *                         Module Programming Attempts
 *                         Count of segments in the Module,
 *                         For each external vSwUpdM Segment in the Module:
 *                             {
 *                                 Segment Attributes,
 *                             }
 *                         For each internal vSwUpdM Segment (including free memory areas) in the Module:
 *                             {
 *                                 Write Address
 *                             }
 *                    }
 *                For each vSwUpdM Memory Region within the partition:
 *                    {
 *                         Region State,
 *                         Region Programming Attempts
 *                         Erase Address,
 *                    }
 *             }
 *      }
 *
 * In the following, a template implementation for a simple A/B/A swap OTA capable ECU is shown. The general idea is that
 * whatever information is provided by the vSwUpdM by means of a vSwUpdM_Appl_SetXXX function may later be retrieved by
 * the respective vSwUpdM_Appl_GetXXX function. It is not necessary to use the array structure used in this template.
 * Some information (such as module validity information) is to be share with the bootloader. Therefore, it typically
 * makes sense to store this information directly within the program flash. Some information is only needed by the
 * vSwUpdM. Some information is 'optional' in the sense that persisting that information across power cycles improves
 * the overall performance, but using static default values does not prevent a successful OTA download. Please refer to
 * the comments within the respective vSwUpdM_Appl_GetXXX/SetXXX functions and the vSwUpdM technical reference for more
 * information on the meaning of the respective element.
 *
 *********************************************************************************************************************/

/**********************************************************************************************************************
 *  REVISION HISTORY
 *  -------------------------------------------------------------------------------------------------------------------
 *  Refer to the module's header file.
 *
 *  FILE VERSION
 *  -------------------------------------------------------------------------------------------------------------------
 *  Refer to the VERSION CHECK below.
 *********************************************************************************************************************/

#define VSWUPDM_APPL_SOURCE

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include "vSwUpdM_Appl.h"
#include "vSwUpdM_Lcfg.h"
#include "NvM.h"

typedef struct
{
  vSwUpdM_PartitionIdType       PartId;
  vSwUpdM_PartitionHandleIdType PartHandle;
  vSwUpdM_PartitionRevisionType Revision;
  vSwUpdM_PartitionStateType    State;
  vSwUpdM_ValidType             Valid;
} vSwUpdM_Appl_PartitionInfoType;

typedef struct
{
  vSwUpdM_ModuleIdType          ModuleId;
  vSwUpdM_ModuleRevisionType    Revision;
  vSwUpdM_ModuleStateType       State;
  vSwUpdM_ValidType             Valid;
  boolean                       Active;
} vSwUpdM_Appl_ModuleInfoType;

typedef struct
{
  vSwUpdM_AddressType           EraseAddress;
  vSwUpdM_RegionStateType       State;
} vSwUpdM_Appl_RegionInfoType;

extern vSwUpdM_Appl_PartitionInfoType vSwUpdM_Appl_PartitionInfo[vSwUpdM_GetSizeOfPartition()];
extern vSwUpdM_Appl_ModuleInfoType    vSwUpdM_Appl_ModuleInfo[vSwUpdM_GetSizeOfModule() * 2];
extern vSwUpdM_Appl_RegionInfoType    vSwUpdM_Appl_RegionInfo[vSwUpdM_GetSizeOfRegion() * 2];


/**********************************************************************************************************************
 *  LOCAL CONSTANT MACROS
 *********************************************************************************************************************/

/* CAUTION! Must be adapted by integrator: Required number of array entries must be adapted to actual configuration */

#define VSWUPDM_APPL_PARTITION_COUNT                        (vSwUpdM_GetSizeOfPartition())
#define VSWUPDM_APPL_MODULE_COUNT                           (vSwUpdM_GetSizeOfModule())
#define VSWUPDM_APPL_REGION_COUNT                           (vSwUpdM_GetSizeOfRegion())
#define VSWUPDM_APPL_SEGMENT_COUNT                          (vSwUpdM_GetSizeOfVarSegments())
#define VSWUPDM_UPDATE_STATE_COUNT                          (0x04u)
#define VSWUPDM_APPL_MAX_REGION_COUNT_PER_MODULE              1u    /*! Maximum number of memory regions per vSwUpdM software module. */
#define VSWUPDM_APPL_EXTERNAL_SEGMENT_COUNT                   16u   /*! Maximum number of segments that max be downloaded per software module (logical block). */
#define VSWUPDM_APPL_MAX_RESERVED_SEGMENT_COUNT_PER_MODULE    3u    /*! Maximum number of reserved segments (e.g. to store validity patterns) per vSwUpdM software module. */
/*! Maximum number of segment write addresses (including external segments and potential free segments after reserved segments and at beginning of each region). */
#define VSWUPDM_APPL_SEGMENT_WRITE_ADDRESS_COUNT \
  (VSWUPDM_APPL_EXTERNAL_SEGMENT_COUNT + VSWUPDM_APPL_MAX_RESERVED_SEGMENT_COUNT_PER_MODULE + VSWUPDM_APPL_MAX_REGION_COUNT_PER_MODULE)

#define VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE             (0x00u)
#define VSWUPDM_APPL_NVM_UPDATESTATE_STATE_GETTER_PENDING   (0x01u)
#define VSWUPDM_APPL_NVM_UPDATESTATE_STATE_SETTER_PENDING   (0x02u)

#define VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE           (0x00u)
#define VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_GETTER_PENDING (0x01u)
#define VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_SETTER_PENDING (0x02u)

#define VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE              (0x00u)
#define VSWUPDM_APPL_NVM_MODULEINFO_STATE_GETTER_PENDING    (0x01u)
#define VSWUPDM_APPL_NVM_MODULEINFO_STATE_SETTER_PENDING    (0x02u)

#define VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE              (0x00u)
#define VSWUPDM_APPL_NVM_REGIONINFO_STATE_GETTER_PENDING    (0x01u)
#define VSWUPDM_APPL_NVM_REGIONINFO_STATE_SETTER_PENDING    (0x02u)

#define VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE            (0x00u)
#define VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_GETTER_PENDING  (0x01u)
#define VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_SETTER_PENDING  (0x02u)

#define VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE            (0x00u)
#define VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_GETTER_PENDING  (0x01u)
#define VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_SETTER_PENDING  (0x02u)

#define VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE            (0x00u)
#define VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_GETTER_PENDING  (0x01u)
#define VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_SETTER_PENDING  (0x02u)

#define VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE            (0x00u)
#define VSWUPDM_APPL_NVM_RESUMEINFO_STATE_GETTER_PENDING  (0x01u)
#define VSWUPDM_APPL_NVM_RESUMEINFO_STATE_SETTER_PENDING  (0x02u)

/**********************************************************************************************************************
 *  LOCAL DATA TYPES AND STRUCTURES
 *********************************************************************************************************************/

#if defined( VSWUPDM_APPL_ENABLE_RESET_MODULE_STATES_EXAMPLE )
typedef enum
{
  VSWUPDM_APPL_WORKING_STEP_RESET_RESUME_INFO,
  VSWUPDM_APPL_WORKING_STEP_RESET_REGION_STATE,
  VSWUPDM_APPL_WORKING_STEP_RESET_SEGMENT_COUNT,
  VSWUPDM_APPL_WORKING_STEP_RESET_MODULE_STATE,
  VSWUPDM_APPL_WORKING_STEP_FINISH
} vSwUpdM_Appl_WorkingStepType;

typedef enum
{
  VSWUPDM_APPL_REPAIR_REASON_GET_REGION_STATE,
  VSWUPDM_APPL_REPAIR_REASON_GET_SEGMENT_INFO
} vSwUpdM_Appl_RepairReasonType;

typedef struct
{
  vSwUpdM_Appl_WorkingStepType  currentStep;
  vSwUpdM_Appl_WorkingStepType  nextStep;
  vSwUpdM_OpStatusType          wsOpStatus;
  Std_ReturnType                returnValue;
  vSwUpdM_RegionIdxType         regionIdx;
  uint32                        regionCount;
} vSwUpdM_Appl_ResetModuleWorkspaceType;
#endif

typedef enum
{
  VSWUPDM_APPL_GETTER_STATE_GET_VALUE,
#if defined( VSWUPDM_APPL_ENABLE_RESET_MODULE_STATES_EXAMPLE )
  VSWUPDM_APPL_GETTER_STATE_EXECUTE_REPAIR,
#endif
  VSWUPDM_APPL_GETTER_STATE_INIT_SEGMENT_INFO
}vSwUpdM_Appl_GetterStateType;

typedef enum
{
  VSWUPDM_APPL_SEGMENT_INIT_STEP_INIT_SEGMENT_COUNT,
  VSWUPDM_APPL_SEGMENT_INIT_STEP_INIT_SEGMENT_ATTRIBUTES,
  VSWUPDM_APPL_SEGMENT_INIT_STEP_INIT_SEGMENT_WRITE_ADDRESS
} vSwUpdM_Appl_SegmentInitStepType;

typedef struct
{
  vSwUpdM_Appl_SegmentInitStepType  currentStep;
  vSwUpdM_Appl_SegmentInitStepType  nextStep;
  vSwUpdM_OpStatusType              wsOpStatus;
  vSwUpdM_SegmentIdxType            segmentIdx;
} vSwUpdM_Appl_InitSegmentWorkspaceType;

typedef struct
{
  vSwUpdM_PartitionIdType           partitionId;
  vSwUpdM_ModuleIdType              moduleId;
} vSwUpdM_Appl_SegmentCacheValidityType;

/**********************************************************************************************************************
 *  LOCAL DATA PROTOTYPES
 *********************************************************************************************************************/
/* PRQA S 3218 TAG_vSwUpdM_3218_FileScope */ /* MD_vSwUpdM_Rule8.9_3218_FileScope */

#define VSWUPDM_START_SEC_APPL_CONST_UNSPECIFIED
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

VSWUPDM_LOCAL CONST(vSwUpdM_UpdateStateType, VSWUPDM_APPL_CONST)        vSwUpdM_Appl_DefaultUpdateState                                       = VSWUPDM_UPDATE_STATE_IDLE;
VSWUPDM_LOCAL CONST(vSwUpdM_PartitionStateType, VSWUPDM_APPL_CONST)     vSwUpdM_Appl_DefaultPartitionStates[VSWUPDM_APPL_PARTITION_COUNT]     = { VSWUPDM_PART_STATE_ACTIVE, VSWUPDM_PART_STATE_INACTIVE };
VSWUPDM_LOCAL CONST(vSwUpdM_ValidType, VSWUPDM_APPL_CONST)              vSwUpdM_Appl_DefaultPartitionValidities[VSWUPDM_APPL_PARTITION_COUNT] = { VSWUPDM_VALIDITY_VALID, VSWUPDM_VALIDITY_INVALID };
VSWUPDM_LOCAL CONST(vSwUpdM_PartitionRevisionType, VSWUPDM_APPL_CONST)  vSwUpdM_Appl_DefaultPartitionRevisions[VSWUPDM_APPL_PARTITION_COUNT]  = { 1u, 0u };

VSWUPDM_LOCAL CONST(vSwUpdM_ModuleStateType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultModuleStates[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_MODULE_COUNT] =
{
  { VSWUPDM_MODULE_STATE_VERIFIED, VSWUPDM_MODULE_STATE_VERIFIED },
  { VSWUPDM_MODULE_STATE_UNDEFINED, VSWUPDM_MODULE_STATE_UNDEFINED }
};

VSWUPDM_LOCAL CONST(vSwUpdM_ValidType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultModuleValidities[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_MODULE_COUNT] =
{
  { VSWUPDM_VALIDITY_VALID, VSWUPDM_VALIDITY_VALID },
  { VSWUPDM_VALIDITY_INVALID, VSWUPDM_VALIDITY_INVALID }
};

VSWUPDM_LOCAL CONST(vSwUpdM_ModuleRevisionType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultModuleRevisions[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_MODULE_COUNT] =
{
  { 1u, 1u },
  { 0u, 0u }
};

VSWUPDM_LOCAL CONST(vSwUpdM_ProgrammingAttemptsType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultModuleProgrammingAttempts[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_MODULE_COUNT] =
{
  { 1u, 1u },
  { 0u, 0u }
};

VSWUPDM_LOCAL CONST(vSwUpdM_RegionStateType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultRegionStates[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_REGION_COUNT] =
{
  { VSWUPDM_REGION_STATE_FINALIZED, VSWUPDM_REGION_STATE_FINALIZED },
  { VSWUPDM_REGION_STATE_UNDEFINED, VSWUPDM_REGION_STATE_UNDEFINED }
};

VSWUPDM_LOCAL CONST(vSwUpdM_ProgrammingAttemptsType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultRegionProgrammingAttempts[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_REGION_COUNT] =
{
  { 1u, 1u },
  { 0u, 0u }
};

VSWUPDM_LOCAL CONST(vSwUpdM_AddressType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultRegionEraseAddresses[VSWUPDM_APPL_REGION_COUNT] = { 0u };

VSWUPDM_LOCAL CONST(vSwUpdM_SegmentDynamicAttributesType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultSegmentAttributes[VSWUPDM_APPL_MODULE_COUNT][VSWUPDM_APPL_EXTERNAL_SEGMENT_COUNT] =
{
  { 0u }
};  /* PRQA S 0686 */ /* MD_vSwUpdM_Appl_Rule9.3_0686_DefaultInitialization */

VSWUPDM_LOCAL CONST(vSwUpdM_AddressType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultSegmentWriteAddresses[VSWUPDM_APPL_MODULE_COUNT][VSWUPDM_APPL_SEGMENT_WRITE_ADDRESS_COUNT] =
{
  { 0u }
};  /* PRQA S 0686 */ /* MD_vSwUpdM_Appl_Rule9.3_0686_DefaultInitialization */

VSWUPDM_LOCAL CONST(uint32, VSWUPDM_APPL_CONST)                  vSwUpdM_Appl_DefaultSegmentCount         = 0u;
VSWUPDM_LOCAL CONST(vSwUpdM_PartitionIdType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultSegmentPartitionId   = VSWUPDM_INVALID_ID;
VSWUPDM_LOCAL CONST(vSwUpdM_ModuleIdType, VSWUPDM_APPL_CONST)    vSwUpdM_Appl_DefaultSegmentModuleId      = VSWUPDM_INVALID_ID;

VSWUPDM_LOCAL CONST(vSwUpdM_PartitionIdType, VSWUPDM_APPL_CONST) vSwUpdM_Appl_DefaultResumePartitionId    = VSWUPDM_INVALID_ID;
VSWUPDM_LOCAL CONST(vSwUpdM_ExtendedResumeInfoType, VSWUPDM_APPL_CONST)  vSwUpdM_Appl_DefaultResumeInfo   = { {0u, 0u, VSWUPDM_PART_STATE_UNDEFINED, VSWUPDM_SID_NONE, VSWUPDM_RESUME_STATE_UNDEFINED, FALSE}, 0u };

#define VSWUPDM_STOP_SEC_APPL_CONST_UNSPECIFIED
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

#define VSWUPDM_START_SEC_APPL_VAR_NOINIT_UNSPECIFIED
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

VSWUPDM_LOCAL VAR(vSwUpdM_Appl_GetterStateType, VSWUPDM_APPL_VAR)           vSwUpdM_Appl_GetterState;
VAR(vSwUpdM_UpdateStateType, VSWUPDM_APPL_VAR)                              vSwUpdM_Appl_UpdateState;

VAR(boolean, VSWUPDM_APPL_DATA) vSwUpdM_Appl_InitState = FALSE;

boolean vSwUpdM_Appl_NvM_UpdateState_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_PartitionInfo_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_ModuleInfo_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_RegionInfo_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_SegmentCount_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_SegmentAttributes_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_SegmentWriteAddress_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_ResumeInfo_HasSomethingChanged = FALSE;
boolean vSwUpdM_Appl_NvM_IsOwnJobPending = FALSE;

uint8 vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE;
uint8 vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE;
vSwUpdM_UpdateStateType vSwUpdM_Appl_UpdateState = VSWUPDM_UPDATE_STATE_IDLE;

vSwUpdM_ProgrammingAttemptsType       vSwUpdM_Appl_RegionProgrammingAttempts[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_REGION_COUNT];
vSwUpdM_ProgrammingAttemptsType       vSwUpdM_Appl_ModuleProgrammingAttempts[VSWUPDM_APPL_PARTITION_COUNT][VSWUPDM_APPL_MODULE_COUNT];

vSwUpdM_Appl_PartitionInfoType vSwUpdM_Appl_PartitionInfo[vSwUpdM_GetSizeOfPartition()] = {
  {
    0u, /* PartId - 4 Byte */
    1u, /* PartHandle - 4 Byte */
    1u, /* Revision - 4 Byte */
    VSWUPDM_PART_STATE_ACTIVE /* State = 1 - 1 Byte */,
    VSWUPDM_VALIDITY_VALID /* Valid = 1 - 1 Byte */
  }, /* 4+4+4+1+1=14 Byte -> With padding = 16 Byte */
  {
    1u, /* PartId */
    2u, /* PartHandle */
    0u, /* Revision */
    VSWUPDM_PART_STATE_INACTIVE /* State = 2 */,
    VSWUPDM_VALIDITY_INVALID /*  Valid = 1 */
  } /* 4+4+4+1+1=14 Byte -> With padding = 16 Byte */
#if (vSwUpdM_GetSizeOfPartition() == 3)      /* Exists only for extended use case */
  ,
  {
    2u, /* PartId */
    3u, /* PartHandle */
    1u, /* Revision */
    VSWUPDM_PART_STATE_BACKUP_TARGET /* State = 4 */,
    VSWUPDM_VALIDITY_VALID /*  Valid = 1 */
  }
#endif
};
/* Basic Use Case: 2*16 Byte = 32 Byte -> vSwUpdM_Appl_NvPartitionInfo -> NvMNvBlockLength = 32
* Extended Use Case: 3*16 = 48 Byte -> vSwUpdM_Appl_NvPartitionInfo -> NvMNvBlockLength = 48
*/

vSwUpdM_Appl_ModuleInfoType vSwUpdM_Appl_ModuleInfo[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule()] = {
  {
    0u, /* ModuleId - 4 Byte */
    1u, /* Revision - 4 Byte */
    VSWUPDM_MODULE_STATE_VERIFIED, /* State = 4 - 1 Byte */
    VSWUPDM_VALIDITY_VALID, /* Valid = 1 - 1 Byte */
    TRUE /* Active = 1 - 1 Byte */
  }, /* 4+4+1+1+1=11 Byte -> With padding = 12 Byte */
  {
    0u, /* ModuleId */
    1u, /* Revision */
    VSWUPDM_MODULE_STATE_VERIFIED, /* State = 0 */
    VSWUPDM_VALIDITY_VALID, /* Valid = 1 */
    TRUE /* Active = 0 */
  }
  ,
  {
    0u, /* ModuleId */
    0u, /* Revision */
    VSWUPDM_MODULE_STATE_UNDEFINED, /* State = 0 */
    VSWUPDM_VALIDITY_INVALID, /* Valid = 1 */
    FALSE /* Active = 0 */
  }
    ,
    {
      0u, /* ModuleId - 4 Byte */
      0u, /* Revision - 4 Byte */
      VSWUPDM_MODULE_STATE_UNDEFINED, /* State = 4 - 1 Byte */
      VSWUPDM_VALIDITY_INVALID, /* Valid = 1 - 1 Byte */
      FALSE /* Active = 1 - 1 Byte */
    } /* 4+4+1+1+1=11 Byte -> With padding = 12 Byte */
# if (vSwUpdM_GetSizeOfPartition() == 3u)
      , {
        0u, /* ModuleId */
        0u, /* Revision */
        VSWUPDM_MODULE_STATE_UNDEFINED, /* State = 0 */
        VSWUPDM_VALIDITY_INVALID, /* Valid = 1 */
        FALSE /* Active = 0 */
      }
      ,
      {
        0u, /* ModuleId */
        0u, /* Revision */
        VSWUPDM_MODULE_STATE_UNDEFINED, /* State = 0 */
        VSWUPDM_VALIDITY_INVALID, /* Valid = 1 */
        FALSE /* Active = 0 */
      }
#endif
};
/* 1 Module:
* - Basic Use Case: 2*12 Byte = 24 Byte -> vSwUpdM_Appl_NvModuleInfo -> NvMNvBlockLength = 24
* - Extended Use Case: 3*12 = 36 Byte -> vSwUpdM_Appl_NvModuleInfo -> NvMNvBlockLength = 36
*
* 2 Modules:
* - Basic Use Case: 2*2*12 Byte = 48 Byte -> vSwUpdM_Appl_NvModuleInfo -> NvMNvBlockLength = 48
* - Extended Use Case: 3*2*12 = 72 Byte -> vSwUpdM_Appl_NvModuleInfo -> NvMNvBlockLength = 72
*/

vSwUpdM_Appl_RegionInfoType vSwUpdM_Appl_RegionInfo[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfRegion()] = {
  {
    0x10000u, /* Erase Address - 4 Byte */
    VSWUPDM_REGION_STATE_FINALIZED /* Region State - 1 Byte */
  }, /* 4+1=5 Byte -> With padding = 8 Byte */
  {
    0x20000u, /* Erase Address */
    VSWUPDM_REGION_STATE_FINALIZED /* Region State */
  }
#if (vSwUpdM_GetSizeOfPartition() == 3)
  ,
  {
    0x00u, /* Erase Address */  //TOBECHEKCED
    VSWUPDM_REGION_STATE_UNDEFINED /* Region State */
  }
#endif
#if (vSwUpdM_GetSizeOfRegion() > 1u)
  ,
  {
    0x4000u, /* Erase Address - 4 Byte */
    VSWUPDM_REGION_STATE_UNDEFINED /* Region State - 1 Byte */
  }, /* 4+1=5 Byte -> With padding = 8 Byte */
  {
    0x6000u, /* Erase Address */
    VSWUPDM_REGION_STATE_UNDEFINED /* Region State */
  }
# if (vSwUpdM_GetSizeOfPartition() == 3)
  ,
  {
    0x00u, /* Erase Address */   //TOBECHEKCED
    VSWUPDM_REGION_STATE_UNDEFINED /* Region State */
  }
# endif
#endif
};
/* 1 Region:
*  - Basic Use Case: 2*8 Byte = 16 Byte -> vSwUpdM_Appl_NvRegionInfo -> NvMNvBlockLength = 16
*  - Extended Use Case: 3*8 = 24 Byte -> vSwUpdM_Appl_NvRegionInfo -> NvMNvBlockLength = 24
*/

extern uint32 vSwUpdM_Appl_SegmentCount[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule()] = {
  0u
#if (vSwUpdM_GetSizeOfModule() > 1u)
  ,
  0u
#endif
  ,
  0u
#if (vSwUpdM_GetSizeOfModule() > 1u)
  ,
  0u
#endif
#if (vSwUpdM_GetSizeOfPartition() == 3u)
  ,
  0u
# if (vSwUpdM_GetSizeOfModule() > 1u)
  ,
  0u
# endif
#endif
};

vSwUpdM_SegmentDynamicAttributesType vSwUpdM_Appl_SegmentAttributes[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule() * vSwUpdM_GetSizeOfVarSegments()] = {
  { /* Partition 0; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 1 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 16 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#endif
  ,
  { /* Partition 1; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 1 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 16 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#endif
#if (vSwUpdM_GetSizeOfPartition() == 3u)
  ,
  { /* Partition 2; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 1 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 1 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# endif
#endif
#if (vSwUpdM_GetSizeOfModule() > 1u)
  ,
  { /* Partition 0; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 1 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 16 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# endif
  ,
  { /* Partition 1; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 1 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 16 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
# endif
# if (vSwUpdM_GetSizeOfPartition() == 3u)
  ,
  { /* Partition 2; 0 */
    0u, /* StartAddress - 4 Byte */
    0u, /* Length - 4 Byte */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling - 4 Byte */
    VSWUPDM_SEGMENT_STATE_UNDEFINED, /* undefined - 1 Byte */
    0u
  }, /* 4+4+1+1+4= 14 Byte -> With Padding = 16 Byte */
  { /* 1 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 2 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 3 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 4 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#  if (vSwUpdM_GetSizeOfVarSegments() > 5u)
  ,
  { /* 5 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  },
  { /* 6 */
    0u, /* StartAddress */
    0u, /* Length */
    VSWUPDM_LENGTH_HANDLING_FIXED, /* LengthHandling */
    VSWUPDM_SEGMENT_STATE_UNDEFINED,
    0u
  }
#  endif
# endif
#endif
};
/* Without modules!
* 5 Segmente:
* - Basic Use Case: 2*5*16 Byte = 160 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 160
* - Extended Use Case: 3*5*16 = 240 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 240
*
* 7 Segmente:
* - Basic Use Case: 2*7*16 Byte = 224 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 224
* - Extended Use Case: 3*7*16 = 336 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 336

* 7 Segmente:
* - Extended Use Case: 3*7*16 Byte = 336
*
*
* With modules!
* 1 Module:
* - 5 Segmente:
*   - Basic Use Case: 2*1*5*16 Byte = 160 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 120
*   - Extended Use Case: 3*1*5*16 = 240 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 180
*
* - 7 Segmente:
*   - Basic Use Case: 2*1*7*16 Byte = 224 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 168
*   - Extended Use Case: 3*1*7*16 = 336 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 252
*
* 2 Modules:
* - 5 Segmente:
*   - Basic Use Case: 2*2*5*16 Byte = 320 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 240
*   - Extended Use Case: 3*2*5*16 = 480 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 360
*
* - 7 Segmente:
*   - Basic Use Case: 2*2*7*16 Byte = 448 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 336
*   - Extended Use Case: 3*2*7*16 = 672 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 504
*/

vSwUpdM_AddressType vSwUpdM_Appl_SegmentWriteAddress[vSwUpdM_GetSizeOfPartition() * vSwUpdM_GetSizeOfModule() * vSwUpdM_GetSizeOfVarSegments()] = {
  0u, /* Partition 0; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
#if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
#endif
  ,
  0u, /* Partition 1; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
#if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
#endif
#if (vSwUpdM_GetSizeOfPartition() == 3u)
  ,
  0u, /* Partition 2; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
# if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
# endif
#endif
#if (vSwUpdM_GetSizeOfModule() > 1)
  ,
  0u, /* Partition 0; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
# if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
# endif
  ,
  0u, /* Partition 1; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
# if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
# endif
# if (vSwUpdM_GetSizeOfPartition() == 3u)
  ,
  0u, /* Partition 2; WriteAddress - 4 Byte */
  0u,
  0u,
  0u,
  0u
#  if (vSwUpdM_GetSizeOfVarSegments() > 5)
  ,
  0u,
  0u
#  endif
# endif
#endif
};
/* Without modules:
* - 5 Segmente:
*  - Basic Use Case: 2*5*4 Byte = 40 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 40
*  - Extended Use Case: 3*5*4 = 60 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 60
*
* - 7 Segmente:
*  - Basic Use Case: 2*7*4 Byte = 56 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 40
*  - Extended Use Case: 3*7*4 = 84 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 60
*
* With modules:
* 1 Module:
* - 5 Segmente:
*  - Basic Use Case: 2*1*5*4 Byte = 40 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 40
*  - Extended Use Case: 3*1*5*4 = 60 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 60
*
* - 7 Segmente:
*  - Basic Use Case: 2*1*7*4 Byte = 56 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 56
*  - Extended Use Case: 3*1*7*4 = 84 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 84
*
* 2 Modules:
* - 5 Segmente:
*  - Basic Use Case: 2*2*5*4 Byte = 80 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 80
*  - Extended Use Case: 3*2*5*4 = 120 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 120
*
* - 7 Segmente:
*  - Basic Use Case: 2*2*7*4 Byte = 112 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 112
*  - Extended Use Case: 3*2*7*4 = 168 Byte -> vSwUpdM_Appl_NvSegmentAttributes -> NvMNvBlockLength = 168
*/


vSwUpdM_ExtendedResumeInfoType vSwUpdM_Appl_ResumeInfo;


#define VSWUPDM_STOP_SEC_APPL_VAR_NOINIT_UNSPECIFIED
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

/* PRQA L:TAG_vSwUpdM_3218_FileScope */
/**********************************************************************************************************************
*  LOCAL FUNCTION PROTOTYPES
*********************************************************************************************************************/
#define VSWUPDM_START_SEC_APPL_CODE
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

#if defined( VSWUPDM_APPL_ENABLE_RESET_MODULE_STATES_EXAMPLE )
/**********************************************************************************************************************
 *  vSwUpdM_Appl_ResetModule()
 *********************************************************************************************************************/
/*! \brief        Reset all relevant NV values of given module.
 *  \details      -
 *  \param[in]    OpStatus          Current state of operation:
 *                                  - #VSWUPDM_OP_STATUS_INITIAL: Initial call, trigger operation
 *                                  - #VSWUPDM_OP_STATUS_PENDING: Current operation is pending
 *                                  - #VSWUPDM_OP_STATUS_FINAL: Final call, perform clean-up (not used yet)
 *                                  - #VSWUPDM_OP_STATUS_CANCEL: Cancel pending operation (not used yet)
 *  \param[in]    PartitionId       Identifier of the partition.
 *  \param[in]    ModuleId          Identifier of the module.
 *  \return       Return value shall represent the current state of intended operation requested by this function.
 *                Any other value than the mentioned return values will be treated like #E_NOT_OK.
 *                - #E_OK              Operation successfully finished.
 *                - #E_NOT_OK          Operation failed.
 *                - #VSWUPDM_E_PENDING Operation started, but still pending
 *                - #VSWUPDM_E_BUSY    Operation could not be started, retry later with status #VSWUPDM_OP_STATUS_INITIAL
 *  \context      TASK
 *  \reentrant    FALSE
 *  \synchronous  FALSE
 *  \pre          -
 *  \remark       This function shall only be called by following "getter" functions:
 *                #vSwUpdM_Appl_GetRegionState
 *                #vSwUpdM_Appl_GetRegionEraseAddress
 *                #vSwUpdM_Appl_GetSegmentCount
 *                #vSwUpdM_Appl_GetSegmentAttributes
 *                #vSwUpdM_Appl_GetSegmentWriteAddress
 *                The function itself calls only "setter" API. The implementation is not protected against recursive
 *                calls. Please check that the called "setter" functions don't call any of the above "getter" functions
 *                or implement a protection against recursive calls.
 *                Please keep in mind that any repair measure sequence can be interrupted by unintended reset.
 *********************************************************************************************************************/
VSWUPDM_LOCAL FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_ResetModule(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId);
#endif

/**********************************************************************************************************************
 *  vSwUpdM_Appl_InitSegmentInfo()
 *********************************************************************************************************************/
/*! \brief        Initialize segment information for one module in RAM.
 *  \details      -
 *  \param[in]    OpStatus          Current state of operation:
 *                                  - #VSWUPDM_OP_STATUS_INITIAL: Initial call, trigger operation
 *                                  - #VSWUPDM_OP_STATUS_PENDING: Current operation is pending
 *                                  - #VSWUPDM_OP_STATUS_FINAL: Final call, perform clean-up (not used yet)
 *                                  - #VSWUPDM_OP_STATUS_CANCEL: Cancel pending operation (not used yet)
 *  \param[in]    PartitionId       Identifier of the partition.
 *  \param[in]    ModuleId          Identifier of the module.
 *  \return       Return value shall represent the current state of intended operation requested by this function.
 *                Any other value than the mentioned return values will be treated like #E_NOT_OK.
 *                - #E_OK              Operation successfully finished.
 *                - #E_NOT_OK          Operation failed.
 *                - #VSWUPDM_E_PENDING Operation started, but still pending
 *                - #VSWUPDM_E_BUSY    Operation could not be started, retry later with status #VSWUPDM_OP_STATUS_INITIAL
 *  \context      TASK
 *  \reentrant    FALSE
 *  \synchronous  FALSE
 *  \pre          -
 *  \remark       This function shall only be called by vSwUpdM_Appl_GetRegionState.
 *                The function itself calls only "getter" API. The implementation is not protected against recursive
 *                calls.
 *********************************************************************************************************************/
VSWUPDM_LOCAL FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_InitSegmentInfo(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId);

/**********************************************************************************************************************
 *  LOCAL FUNCTIONS
 *********************************************************************************************************************/

#if defined( VSWUPDM_APPL_ENABLE_RESET_MODULE_STATES_EXAMPLE )
/**********************************************************************************************************************
 *  vSwUpdM_Appl_ResetModule()
 *********************************************************************************************************************/
/*!
 * Internal comment removed.
 *
 *
 */

VSWUPDM_LOCAL FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_ResetModule(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId)
{
  Std_ReturnType retVal = VSWUPDM_E_PENDING;
  Std_ReturnType tmpRetVal = VSWUPDM_E_PENDING;

  if (OpStatus == VSWUPDM_OP_STATUS_INITIAL)
  {
    vSwUpdM_Appl_ResetModule_Workspace.currentStep = VSWUPDM_APPL_WORKING_STEP_RESET_REGION_STATE;
    vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus  = VSWUPDM_OP_STATUS_INITIAL;
    vSwUpdM_Appl_ResetModule_Workspace.returnValue = E_OK;
    vSwUpdM_Appl_ResetModule_Workspace.regionIdx   = 0u;

    if (vSwUpdM_GetNumberOfRegionsOfModule(&(vSwUpdM_Appl_ResetModule_Workspace.regionCount), ModuleId) != E_OK)
    {
      /* Region count couldn't be evaluated. Continue with 0. Remember bad result. */
      vSwUpdM_Appl_ResetModule_Workspace.regionCount = 0u;
      vSwUpdM_Appl_ResetModule_Workspace.returnValue = E_NOT_OK;
    }
  }
  else
  {
    switch (vSwUpdM_Appl_ResetModule_Workspace.currentStep)
    {
      /* 1. Reset Region related information by setting all region states of module to undefined. */
      case VSWUPDM_APPL_WORKING_STEP_RESET_REGION_STATE:
      {
        vSwUpdM_Appl_ResetModule_Workspace.nextStep = VSWUPDM_APPL_WORKING_STEP_RESET_MODULE_STATE;

        if (vSwUpdM_Appl_ResetModule_Workspace.regionCount == 0u)
        {
          tmpRetVal = E_OK; /* This will force next step. */
        }
        else
        {
          if (vSwUpdM_Appl_ResetModule_Workspace.regionIdx < vSwUpdM_Appl_ResetModule_Workspace.regionCount)
          {
            vSwUpdM_RegionIdType regionId;

            if (vSwUpdM_GetRegionIdOfModuleByIndex(&regionId, ModuleId, vSwUpdM_Appl_ResetModule_Workspace.regionIdx) == E_OK)
            {
              tmpRetVal = vSwUpdM_Appl_SetRegionState(vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus, PartitionId, ModuleId, regionId, VSWUPDM_REGION_STATE_UNDEFINED, TRUE);
            }
            else
            {
              tmpRetVal = E_NOT_OK;
            }
          }
        }
        break;
      }
      /* 2. Reset module state to #VSWUPDM_MODULE_STATE_UNDEFINED. */
      case VSWUPDM_APPL_WORKING_STEP_RESET_MODULE_STATE:
      {
        vSwUpdM_Appl_ResetModule_Workspace.nextStep = VSWUPDM_APPL_WORKING_STEP_RESET_SEGMENT_COUNT;
        tmpRetVal = vSwUpdM_Appl_SetModuleState(vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus, PartitionId, ModuleId, VSWUPDM_MODULE_STATE_UNDEFINED, TRUE);
        break;
      }
      /* 3. Reset segment information by setting segment count to 0. */
      case VSWUPDM_APPL_WORKING_STEP_RESET_SEGMENT_COUNT:
      {
        vSwUpdM_Appl_ResetModule_Workspace.nextStep = VSWUPDM_APPL_WORKING_STEP_RESET_RESUME_INFO;
        tmpRetVal = vSwUpdM_Appl_SetSegmentCount(vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus, PartitionId, ModuleId, 0u, TRUE);
        break;
      }
      /* 4. ResumeInfo must be reset to cancel all possible resume actions. */
      case VSWUPDM_APPL_WORKING_STEP_RESET_RESUME_INFO:
      {
        vSwUpdM_Appl_ResetModule_Workspace.nextStep = VSWUPDM_APPL_WORKING_STEP_FINISH;
        tmpRetVal = vSwUpdM_Appl_SetResumeInfo(vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus, &vSwUpdM_Appl_DefaultResumeInfo, TRUE);
        break;
      }
      /* 5. Send final response. */
      case VSWUPDM_APPL_WORKING_STEP_FINISH:
      {
        /* Report overall result. */
        retVal = vSwUpdM_Appl_ResetModule_Workspace.returnValue;
        break;
      }
      default:
      {
        /*
         * Shall never happen. Possible useful actions:
         *  - Call DET to detect the state during development
         *  - Reinitialize work space and restart actions
         */
        retVal = E_NOT_OK; /* Avoid calling of this function endlessly. */
        break;
      }
    }

    /* Evaluate tmpRetVal: */
    switch (tmpRetVal)
    {
      case VSWUPDM_E_BUSY:
      {
        /* Stay in current state and wait for ready. */
        break;
      }
      case VSWUPDM_E_PENDING:
      {
        /* Wait for final result. */
        vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus = VSWUPDM_OP_STATUS_PENDING;
        break;
      }
      /* Final result in tmpRetVal. */
      default:
      {
        /*
         * tmpRetVal == E_OK         Everything is fine
         * tmpRetVal == E_NOT_OK     Setting new NV value failed, assuming that "getter" can detect the issue for
         *                           sure and will report default values by itself on next call. So continue anyway.
         */
        /* Reset local state machine for each step. */
        vSwUpdM_Appl_ResetModule_Workspace.wsOpStatus = VSWUPDM_OP_STATUS_INITIAL;

        /* Switch to next state. */
        if (vSwUpdM_Appl_ResetModule_Workspace.regionIdx >= vSwUpdM_Appl_ResetModule_Workspace.regionCount)
        {
          /* Enter next state */
          vSwUpdM_Appl_ResetModule_Workspace.currentStep = vSwUpdM_Appl_ResetModule_Workspace.nextStep;
        }
        else
        {
          /* Loop through regions before entering next state. */
          vSwUpdM_Appl_ResetModule_Workspace.regionIdx++;
        }

        if (tmpRetVal != E_OK)
        {
          /* Remember illegal retVal values and E_NOT_OK as final result. */
          vSwUpdM_Appl_ResetModule_Workspace.returnValue = E_NOT_OK;
        }
        break;
      }
    }
  }

  return retVal;
  /* PRQA S 6030, 6080 1 */ /* MD_MSR_STCYC, MD_MSR_STMIF */
}
#endif

Std_ReturnType vSwUpdM_Appl_ReadUpdateStateFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  //if (vSwUpdM_Appl_NvM_UpdateState_HasSomethingChanged == TRUE)
  //{
  /* #-- Try to recover the persisted PartitionInfo.
  *     If PartitionInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_UpdateState_State == VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &vSwUpdM_Appl_UpdateState);
        //retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &vSwUpdM_Appl_UpdateState);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &vSwUpdM_Appl_UpdateState);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_UpdateState_State == VSWUPDM_APPL_NVM_UPDATESTATE_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_UpdateState_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }
  //}
  /* #-- Otherwise, nothing changed so all values are up to date. */
  //else
  //{
  //  retVal = E_OK;
  //}

  return retVal;
} /* vSwUpdM_Appl_ReadUpdateStateFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteUpdateStateToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted PartitionInfo.
  *     If PartitionInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_UpdateState_State == VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvUpdateState, &vSwUpdM_Appl_UpdateState);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_UpdateState_State == VSWUPDM_APPL_NVM_UPDATESTATE_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_UpdateState_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteUpdateStateToNvm */


/*
*  Partition Restore/Persist APIs
*/

Std_ReturnType vSwUpdM_Appl_ReadPartitionInfoFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_PartitionInfo_State == VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &vSwUpdM_Appl_PartitionInfo);
        //retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &vSwUpdM_Appl_PartitionInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &vSwUpdM_Appl_PartitionInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_PartitionInfo_State == VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_PartitionInfo_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadPartitionInfoFromNvm */


Std_ReturnType vSwUpdM_Appl_WritePartitionInfoToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted PartitionInfo.
  *     If PartitionInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_PartitionInfo_State == VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvPartitionInfo, &vSwUpdM_Appl_PartitionInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_PartitionInfo_State == VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_PartitionInfo_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WritePartitionInfoToNvm */


/*
*  Module Restore/Persist APIs
*/
Std_ReturnType vSwUpdM_Appl_ReadModuleInfoFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_ModuleInfo_State == VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &vSwUpdM_Appl_ModuleInfo);
        //retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &vSwUpdM_Appl_ModuleInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &vSwUpdM_Appl_ModuleInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_ModuleInfo_State == VSWUPDM_APPL_NVM_MODULEINFO_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_ModuleInfo_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadModuleInfoFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteModuleInfoToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted ModuleInfo.
  *     If ModuleInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_ModuleInfo_State == VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvModuleInfo, &vSwUpdM_Appl_ModuleInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_ModuleInfo_State == VSWUPDM_APPL_NVM_MODULEINFO_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_ModuleInfo_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteModuleInfoToNvm */


/*
*  Module Restore/Persist APIs
*/
Std_ReturnType vSwUpdM_Appl_ReadModuleReprogrammingCounterFromNvm(void)
{
  return E_OK;
} /* vSwUpdM_Appl_ReadModuleReprogrammingCounterFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteModuleReprogrammingCounterToNvm(void)
{
  return E_OK;
} /* vSwUpdM_Appl_WriteModuleReprogrammingCounterToNvm */



/*
*  Region Restore/Persist APIs
*/
Std_ReturnType vSwUpdM_Appl_ReadRegionReprogrammingCounterFromNvm(void)
{
  return E_OK;
} /* vSwUpdM_Appl_ReadRegionReprogrammingCounterFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteRegionReprogrammingCounterToNvm(void)
{

  return E_OK;
} /* vSwUpdM_Appl_WriteRegionReprogrammingCounterToNvm */

Std_ReturnType vSwUpdM_Appl_ReadRegionInfoFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_RegionInfo_State == VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &vSwUpdM_Appl_RegionInfo);
        /*retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &vSwUpdM_Appl_RegionInfo);*/

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &vSwUpdM_Appl_RegionInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_RegionInfo_State == VSWUPDM_APPL_NVM_REGIONINFO_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_RegionInfo_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadRegionInfoFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteRegionInfoToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted RegionInfo.
  *     If RegionInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_RegionInfo_State == VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvRegionInfo, &vSwUpdM_Appl_RegionInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_RegionInfo_State == VSWUPDM_APPL_NVM_REGIONINFO_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_RegionInfo_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteRegionInfoToNvm */

Std_ReturnType vSwUpdM_Appl_ReadSegmentCountFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentCount_State == VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &vSwUpdM_Appl_SegmentCount);
        /*retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &vSwUpdM_Appl_SegmentCount);*/

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &vSwUpdM_Appl_SegmentCount);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentCount_State == VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentCount_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadSegmentCountFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteSegmentCountToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted SegmentCount.
  *     If SegmentCount not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentCount_State == VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentCount, &vSwUpdM_Appl_SegmentCount);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentCount_State == VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentCount_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteSegmentCountToNvm */

Std_ReturnType vSwUpdM_Appl_ReadSegmentAttributesFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentAttributes_State == VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &vSwUpdM_Appl_SegmentAttributes);
        /*retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &vSwUpdM_Appl_SegmentAttributes);*/

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &vSwUpdM_Appl_SegmentAttributes);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentAttributes_State == VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentAttributes_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadSegmentAttributesFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteSegmentAttributesToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted SegmentAttributes.
  *     If SegmentAttributes not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentAttributes_State == VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentAttributes, &vSwUpdM_Appl_SegmentAttributes);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentAttributes_State == VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentAttributes_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteSegmentAttributesToNvm */

Std_ReturnType vSwUpdM_Appl_ReadSegmentWriteAddressFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentWriteAddress_State == VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &vSwUpdM_Appl_SegmentWriteAddress);
        /*retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &vSwUpdM_Appl_SegmentWriteAddress);*/

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &vSwUpdM_Appl_SegmentWriteAddress);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentWriteAddress_State == VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentWriteAddress_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadSegmentWriteAddressFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteSegmentWriteAddressToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted SegmentWriteAddress.
  *     If SegmentWriteAddress not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_SegmentWriteAddress_State == VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvSegmentWriteAddress, &vSwUpdM_Appl_SegmentWriteAddress);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_SegmentWriteAddress_State == VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_SegmentWriteAddress_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteSegmentWriteAddressToNvm */

Std_ReturnType vSwUpdM_Appl_ReadResumeInfoFromNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_ResumeInfo_State == VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_ReadBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &vSwUpdM_Appl_ResumeInfo);
        /*retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &vSwUpdM_Appl_ResumeInfo);*/

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_NV_INVALIDATED)
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &vSwUpdM_Appl_ResumeInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_GETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_ResumeInfo_State == VSWUPDM_APPL_NVM_RESUMEINFO_STATE_GETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_ResumeInfo_HasSomethingChanged = FALSE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_ReadResumeInfoFromNvm */


Std_ReturnType vSwUpdM_Appl_WriteResumeInfoToNvm(void)
{
  NvM_RequestResultType nvmResult;
  Std_ReturnType retVal;

  /* #-- Try to recover the persisted ResumeInfo.
  *     If ResumeInfo not persisted, persist default values. */
  retVal = (Std_ReturnType)NvM_GetErrorStatus(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &nvmResult);

  if (retVal == E_OK)
  {
    if (vSwUpdM_Appl_NvM_ResumeInfo_State == VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE)
    {
      if ((nvmResult == NVM_REQ_OK)
        || (nvmResult == NVM_REQ_NV_INVALIDATED)
        || (nvmResult == NVM_REQ_BLOCK_SKIPPED))
      {
        retVal = NvM_WriteBlock(NvMConf_NvMBlockDescriptor_vSwUpdM_Appl_NvResumeInfo, &vSwUpdM_Appl_ResumeInfo);

        if (retVal == E_OK)
        {
          vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_SETTER_PENDING;
          retVal = VSWUPDM_E_PENDING;
        }
      }
      else if (nvmResult == NVM_REQ_PENDING)
      {
        retVal = VSWUPDM_E_PENDING;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else if (vSwUpdM_Appl_NvM_ResumeInfo_State == VSWUPDM_APPL_NVM_RESUMEINFO_STATE_SETTER_PENDING)
    {
      if (nvmResult == NVM_REQ_OK)
      {
        vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE;
        retVal = E_OK;
        vSwUpdM_Appl_NvM_ResumeInfo_HasSomethingChanged = TRUE;
      }
      else
      {
        retVal = VSWUPDM_E_PENDING;
      }
    }
    else
    {
      retVal = VSWUPDM_E_PENDING;
    }
  }
  else
  {
    retVal = E_NOT_OK;
  }

  return retVal;
} /* vSwUpdM_Appl_WriteResumeInfoToNvm */


/**********************************************************************************************************************
 *  GLOBAL FUNCTIONS
 *********************************************************************************************************************/

/***********************************************************************************************************************
 *  vSwUpdM_Appl_Init
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Perform necessary initializations.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_Init(vSwUpdM_OpStatusType OpStatus)
{
  (void)OpStatus;
  vSwUpdM_Appl_NvM_UpdateState_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_PartitionInfo_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_ModuleInfo_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_RegionInfo_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_SegmentCount_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_SegmentAttributes_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_SegmentWriteAddress_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_ResumeInfo_HasSomethingChanged = FALSE;
  vSwUpdM_Appl_NvM_IsOwnJobPending = FALSE;

  vSwUpdM_Appl_NvM_UpdateState_State = VSWUPDM_APPL_NVM_UPDATESTATE_STATE_IDLE;
  vSwUpdM_Appl_NvM_PartitionInfo_State = VSWUPDM_APPL_NVM_PARTITIONINFO_STATE_IDLE;
  vSwUpdM_Appl_NvM_ModuleInfo_State = VSWUPDM_APPL_NVM_MODULEINFO_STATE_IDLE;
  vSwUpdM_Appl_NvM_RegionInfo_State = VSWUPDM_APPL_NVM_REGIONINFO_STATE_IDLE;
  vSwUpdM_Appl_NvM_SegmentCount_State = VSWUPDM_APPL_NVM_SEGMENTCOUNT_STATE_IDLE;
  vSwUpdM_Appl_NvM_SegmentAttributes_State = VSWUPDM_APPL_NVM_SEGMENTATTRIBUTES_STATE_IDLE;
  vSwUpdM_Appl_NvM_SegmentWriteAddress_State = VSWUPDM_APPL_NVM_SEGMENTWRITEADDRESS_STATE_IDLE;
  vSwUpdM_Appl_NvM_ResumeInfo_State = VSWUPDM_APPL_NVM_RESUMEINFO_STATE_IDLE;

  vSwUpdM_Appl_UpdateState = vSwUpdM_Appl_DefaultUpdateState;

  vSwUpdM_Appl_InitState = TRUE;

  vSwUpdM_Appl_ResumeInfo.ResumeInfo.CurrentService = 0;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.IsAddressValid = FALSE;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.MemoryAddress = 0;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.StreamAddress = 0;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.PartitionState = 0;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.ServiceState = 0;
  vSwUpdM_Appl_ResumeInfo.TriggerAddress = 0;


  vSwUpdM_Appl_PartitionInfo[0].PartId = 0u;
  vSwUpdM_Appl_PartitionInfo[0].PartHandle = 1u;
  vSwUpdM_Appl_PartitionInfo[0].Revision = 1u;
  vSwUpdM_Appl_PartitionInfo[0].State = VSWUPDM_PART_STATE_ACTIVE;
  vSwUpdM_Appl_PartitionInfo[0].Valid = VSWUPDM_VALIDITY_VALID;

  vSwUpdM_Appl_PartitionInfo[1].PartId = 1u;
  vSwUpdM_Appl_PartitionInfo[1].PartHandle = 2u;
  vSwUpdM_Appl_PartitionInfo[1].Revision = 0u;
  vSwUpdM_Appl_PartitionInfo[1].State = VSWUPDM_PART_STATE_INACTIVE;
  vSwUpdM_Appl_PartitionInfo[1].Valid = VSWUPDM_VALIDITY_INVALID;

#if (vSwUpdM_GetSizeOfPartition() == 3u)
  vSwUpdM_Appl_PartitionInfo[2].PartId = 2u;
  vSwUpdM_Appl_PartitionInfo[2].PartHandle = 3u;
  vSwUpdM_Appl_PartitionInfo[2].Revision = 1u;
  vSwUpdM_Appl_PartitionInfo[2].State = VSWUPDM_PART_STATE_BACKUP_TARGET;
  vSwUpdM_Appl_PartitionInfo[2].Valid = VSWUPDM_VALIDITY_VALID;
#endif

  return E_OK;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetUpdateState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read persisted update state.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetUpdateState(
  vSwUpdM_OpStatusType OpStatus,
  P2VAR(vSwUpdM_UpdateStateType, AUTOMATIC, VSWUPDM_APPL_VAR) State)
{
  Std_ReturnType retVal = vSwUpdM_Appl_ReadUpdateStateFromNvm();
  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    State[0] = vSwUpdM_Appl_UpdateState;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetUpdateState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist update state.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetUpdateState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_UpdateStateType State,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (State < VSWUPDM_UPDATE_STATE_COUNT)
  {
    vSwUpdM_Appl_UpdateState = State;
    retVal = vSwUpdM_Appl_WriteUpdateStateToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetPartitionState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read persisted partition state from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetPartitionState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  P2VAR(vSwUpdM_PartitionStateType, AUTOMATIC, VSWUPDM_APPL_VAR) State)
{
  Std_ReturnType retVal;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  retVal = vSwUpdM_Appl_ReadPartitionInfoFromNvm();
  if (retVal == E_OK)
  {
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
      State[0] = vSwUpdM_Appl_PartitionInfo[PartitionId].State;
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetPartitionState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist partition state in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetPartitionState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_PartitionStateType State,
  vSwUpdM_PartitionStateType Mask,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(State); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
  {
    vSwUpdM_Appl_PartitionInfo[PartitionId].State = State;
    retVal = E_OK;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetPartitionValid
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read partition validity from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetPartitionValid(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  P2VAR(vSwUpdM_ValidType, AUTOMATIC, VSWUPDM_APPL_VAR) Valid)
{
  Std_ReturnType retVal = vSwUpdM_Appl_ReadPartitionInfoFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
      Valid[0] = vSwUpdM_Appl_PartitionInfo[PartitionId].Valid;
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetPartitionValid
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist partition validity in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetPartitionValid(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ValidType Valid,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
  {
    vSwUpdM_Appl_PartitionInfo[PartitionId].Valid = Valid;
    retVal = vSwUpdM_Appl_WritePartitionInfoToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetPartitionRevision
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read partition revision from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetPartitionRevision(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  P2VAR(vSwUpdM_PartitionRevisionType, AUTOMATIC, VSWUPDM_APPL_VAR) Revision)
{
  Std_ReturnType retVal = E_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    /*Remove after first run*/
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
#if 0
      if (PartitionId == 2u)
      {

        /* If the backup revision of the module is the same, we force a backup */
        if ((vSwUpdM_Appl_ModuleInfo[4].Revision == vSwUpdM_Appl_ModuleInfo[0].Revision)
          && (vSwUpdM_Appl_PartitionInfo[2].Revision != vSwUpdM_Appl_PartitionInfo[0].Revision))
        {
          vSwUpdM_Appl_PartitionInfo[2].Revision = vSwUpdM_Appl_PartitionInfo[0].Revision;
        }
      }
      /*end of remove block*/
#endif
      Revision[0] = vSwUpdM_Appl_PartitionInfo[PartitionId].Revision;
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetPartitionRevision
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist partition revision in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetPartitionRevision(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_PartitionRevisionType Revision,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
  {
    vSwUpdM_Appl_PartitionInfo[PartitionId].Revision = Revision;
    retVal = vSwUpdM_Appl_WritePartitionInfoToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetModuleState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read module state from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetModuleState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  P2VAR(vSwUpdM_ModuleStateType, AUTOMATIC, VSWUPDM_APPL_VAR) State)
{
  Std_ReturnType retVal = E_OK;

  if (ModuleId == 0u)
  {
    retVal = vSwUpdM_Appl_ReadModuleInfoFromNvm();
  }

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
      if (ModuleId < vSwUpdM_GetSizeOfModule())
      {
        State[0] = vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].State;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetModuleState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist module state in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetModuleState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_ModuleStateType State,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < vSwUpdM_GetSizeOfPartition())
  {
    if (ModuleId < vSwUpdM_GetSizeOfModule())
    {
      vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].State = State;
      retVal = vSwUpdM_Appl_WriteModuleInfoToNvm();
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetModuleValid
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read module validity from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetModuleValid(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  P2VAR(vSwUpdM_ValidType, AUTOMATIC, VSWUPDM_APPL_VAR) Valid)
{
  Std_ReturnType retVal = E_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
      if (ModuleId < vSwUpdM_GetSizeOfModule())
      {
        Valid[0] = vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].Valid;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetModuleValid
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist module validity in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetModuleValid(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_ValidType Valid,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < vSwUpdM_GetSizeOfPartition())
  {
    if (ModuleId < vSwUpdM_GetSizeOfModule())
    {
      vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].Valid = Valid;
      retVal = vSwUpdM_Appl_WriteModuleInfoToNvm();
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetModuleRevision
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read module revision from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetModuleRevision(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  P2VAR(vSwUpdM_ModuleRevisionType, AUTOMATIC, VSWUPDM_APPL_VAR) Revision)
{
  Std_ReturnType retVal = E_OK; //vSwUpdM_Appl_ReadModuleInfoFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    if (PartitionId < vSwUpdM_GetSizeOfPartition())
    {
      if (ModuleId < vSwUpdM_GetSizeOfModule())
      {
        Revision[0] = vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].Revision;
      }
      else
      {
        retVal = E_NOT_OK;
      }
    }
    else
    {
      retVal = E_NOT_OK;
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetModuleRevision
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist module revision in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetModuleRevision(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_ModuleRevisionType Revision,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (PartitionId < vSwUpdM_GetSizeOfPartition())
  {
    if (ModuleId < vSwUpdM_GetSizeOfModule())
    {
      vSwUpdM_Appl_ModuleInfo[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)].Revision = Revision;
      retVal = vSwUpdM_Appl_WriteModuleInfoToNvm();
    }
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetModuleProgrammingAttempts
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read module programming attempts counter from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetModuleProgrammingAttempts(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  P2VAR(vSwUpdM_ProgrammingAttemptsType, AUTOMATIC, VSWUPDM_APPL_VAR) ProgrammingAttempts)
{
  Std_ReturnType result = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT))
  {
    *ProgrammingAttempts = vSwUpdM_Appl_ModuleProgrammingAttempts[PartitionId][ModuleId];
    result = E_OK;
  }

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetModuleProgrammingAttempts
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist module programming attempts counter in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetModuleProgrammingAttempts(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_ProgrammingAttemptsType ProgrammingAttempts,
  boolean SyncFlag)
{
  Std_ReturnType result = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ProgrammingAttempts); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT))
  {
    vSwUpdM_Appl_ModuleProgrammingAttempts[PartitionId][ModuleId] = ProgrammingAttempts;
    result = E_OK;
  }

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetRegionState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read region state from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetRegionState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  P2VAR(vSwUpdM_RegionStateType, AUTOMATIC, VSWUPDM_APPL_VAR) State)
{
  Std_ReturnType retVal;

  if (ModuleId == 0u)
  {
    retVal = vSwUpdM_Appl_ReadRegionInfoFromNvm();
  }
  else
  {
    retVal = E_OK;
  }
  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT)
    && (retVal == E_OK))
  {
    State[0] = vSwUpdM_Appl_RegionInfo[((PartitionId * vSwUpdM_GetSizeOfRegion()) + RegionId)].State;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetRegionState
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist region state in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetRegionState(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  vSwUpdM_RegionStateType State,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT))
  {
    vSwUpdM_Appl_RegionInfo[((PartitionId * vSwUpdM_GetSizeOfRegion()) + RegionId)].State = State;
    retVal = vSwUpdM_Appl_WriteRegionInfoToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetRegionProgrammingAttempts
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read region programming attempts counter from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetRegionProgrammingAttempts(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  P2VAR(vSwUpdM_ProgrammingAttemptsType, AUTOMATIC, VSWUPDM_APPL_VAR) ProgrammingAttempts)
{
  Std_ReturnType result = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(RegionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT))
  {
    *ProgrammingAttempts = vSwUpdM_Appl_RegionProgrammingAttempts[PartitionId][RegionId];
    result = E_OK;
  }

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetRegionProgrammingAttempts
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist region programming attempts counter in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetRegionProgrammingAttempts(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  vSwUpdM_ProgrammingAttemptsType ProgrammingAttempts,
  boolean SyncFlag)
{
  Std_ReturnType result = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(RegionId); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(ProgrammingAttempts); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT))
  {
    vSwUpdM_Appl_RegionProgrammingAttempts[PartitionId][RegionId] = ProgrammingAttempts;
    result = E_OK;
  }

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetRegionEraseAddress
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read region erase address from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetRegionEraseAddress(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  P2VAR(vSwUpdM_AddressType, AUTOMATIC, VSWUPDM_APPL_VAR) EraseAddress)
{
  Std_ReturnType retVal;

  if (ModuleId == 0u)
  {
    retVal = vSwUpdM_Appl_ReadRegionInfoFromNvm();
  }
  else
  {
    retVal = E_OK;
  }

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT)
    && (retVal == E_OK))
  {
    EraseAddress[0] = vSwUpdM_Appl_RegionInfo[((PartitionId * vSwUpdM_GetSizeOfRegion()) + RegionId)].EraseAddress;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetRegionEraseAddress
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist region erase addresses in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetRegionEraseAddress(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_RegionIdType RegionId,
  vSwUpdM_AddressType EraseAddress,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (RegionId < VSWUPDM_APPL_REGION_COUNT))
  {
    vSwUpdM_Appl_RegionInfo[((PartitionId * vSwUpdM_GetSizeOfRegion()) + RegionId)].EraseAddress = EraseAddress;
    retVal = vSwUpdM_Appl_WriteRegionInfoToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetSegmentCount
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read segment count from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 *              This function shall be called by GetRegionState callout via vSwUpdM_Appl_InitSegmentInfo to access
 *              NV values. All other calls report cache values. All recommended repair actions are handled
 *              in vSwUpdM_Appl_GetRegionState.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetSegmentCount(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  P2VAR(uint32, AUTOMATIC, VSWUPDM_APPL_VAR) SegmentCount)
{
  Std_ReturnType retVal = /*E_OK;*/vSwUpdM_Appl_ReadSegmentCountFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT)
    && (retVal == E_OK))
  {
    SegmentCount[0] = vSwUpdM_Appl_SegmentCount[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)];
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetSegmentCount
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist segment count in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetSegmentCount(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  uint32 SegmentCount,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT))
  {
    vSwUpdM_Appl_SegmentCount[((PartitionId * vSwUpdM_GetSizeOfModule()) + ModuleId)] = SegmentCount;
    retVal = /*E_OK;*/vSwUpdM_Appl_WriteSegmentCountToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetSegmentAttributes
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read segment attributes from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 *              This function shall be called by GetRegionState callout via vSwUpdM_Appl_InitSegmentInfo to access
 *              NV values. All other calls report cache values. All recommended repair actions are handled
 *              in vSwUpdM_Appl_GetRegionState.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetSegmentAttributes(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_SegmentIdxType SegmentIdx,
  P2VAR(vSwUpdM_SegmentDynamicAttributesType, AUTOMATIC, VSWUPDM_APPL_VAR) SegmentAttributes)
{
  Std_ReturnType retVal = /*E_OK;*/vSwUpdM_Appl_ReadSegmentAttributesFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(SegmentIdx); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(SegmentAttributes); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT)
    && (SegmentIdx < VSWUPDM_APPL_SEGMENT_COUNT)
    && (retVal == E_OK))
  {
    /* Example (1/4): PartitionId = 1; #Modules = 2; #Segments = 3 -> partitionIndex = 6 */
    uint32 partitionIndex = 0u; //legacy

    /* Example (2/4): ModuleId = 1; #Segments = 3 -> moduleIndex = 3 */
    uint32 moduleIndex = (uint32)(ModuleId * vSwUpdM_GetSizeOfVarSegments());

    /* Example (3/4): SegmentIdx = 1 -> segmentIndex = 1 */
    uint32 segmentIndex = (uint32)(SegmentIdx);

    /* Example (4/4): 6 + 3 + 1 -> index = 10 */
    uint32 index = partitionIndex + moduleIndex + segmentIndex;

    SegmentAttributes[0u].InitialLength = vSwUpdM_Appl_SegmentAttributes[index].InitialLength;
    SegmentAttributes[0u].LengthHandling = vSwUpdM_Appl_SegmentAttributes[index].LengthHandling;
    SegmentAttributes[0u].StartAddress = vSwUpdM_Appl_SegmentAttributes[index].StartAddress;
    SegmentAttributes[0u].State = vSwUpdM_Appl_SegmentAttributes[index].State;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetSegmentAttributes
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist segment attributes in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetSegmentAttributes(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_SegmentIdxType SegmentIdx,
  P2CONST(vSwUpdM_SegmentDynamicAttributesType, AUTOMATIC, VSWUPDM_APPL_CONST) SegmentAttributes,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(PartitionId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(ModuleId); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(SegmentIdx); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */
  VSWUPDM_DUMMY_STATEMENT(SegmentAttributes); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT)
    && (SegmentIdx < VSWUPDM_APPL_SEGMENT_COUNT))
  {
    /* Example (1/4): PartitionId = 1; #Modules = 2; #Segments = 3 -> partitionIndex = 6 */
    uint32 partitionIndex = 0u; //legacy

    /* Example (2/4): ModuleId = 1; #Segments = 3 -> moduleIndex = 3 */
    uint32 moduleIndex = (uint32)(ModuleId * vSwUpdM_GetSizeOfVarSegments());

    /* Example (3/4): SegmentIdx = 1 -> segmentIndex = 1 */
    uint32 segmentIndex = (uint32)(SegmentIdx);

    /* Example (4/4): 6 + 3 + 1 -> index = 10 */
    uint32 index = partitionIndex + moduleIndex + segmentIndex;


    vSwUpdM_Appl_SegmentAttributes[index].InitialLength = SegmentAttributes[0u].InitialLength;
    vSwUpdM_Appl_SegmentAttributes[index].LengthHandling = SegmentAttributes[0u].LengthHandling;
    vSwUpdM_Appl_SegmentAttributes[index].StartAddress = SegmentAttributes[0u].StartAddress;
    vSwUpdM_Appl_SegmentAttributes[index].State = SegmentAttributes[0u].State;

    retVal = /*E_OK;*/vSwUpdM_Appl_WriteSegmentAttributesToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetSegmentWriteAddress
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read segment write addresses from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 *              This function shall be called by GetRegionState callout via vSwUpdM_Appl_InitSegmentInfo to access
 *              NV values. All other calls report cache values. All recommended repair actions are handled
 *              in vSwUpdM_Appl_GetRegionState.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetSegmentWriteAddress(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_SegmentIdxType SegmentIdx,
  P2VAR(vSwUpdM_AddressType, AUTOMATIC, VSWUPDM_APPL_VAR) WriteAddress)
{
  Std_ReturnType retVal = vSwUpdM_Appl_ReadSegmentWriteAddressFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT)
    && (SegmentIdx < VSWUPDM_APPL_SEGMENT_COUNT)
    && (retVal == E_OK))
  {
    /* Example (1/4): PartitionId = 1; #Modules = 2; #Segments = 3 -> partitionIndex = 6 */
    uint32 partitionIndex = (uint32)(PartitionId * vSwUpdM_GetSizeOfModule() * vSwUpdM_GetSizeOfVarSegments());

    /* Example (2/4): ModuleId = 1; #Segments = 3 -> moduleIndex = 3 */
    uint32 moduleIndex = (uint32)(ModuleId * vSwUpdM_GetSizeOfVarSegments());

    /* Example (3/4): SegmentIdx = 1 -> segmentIndex = 1 */
    uint32 segmentIndex = (uint32)(SegmentIdx);

    /* Example (4/4): 6 + 3 + 1 -> index = 10 */
    uint32 index = partitionIndex + moduleIndex + segmentIndex;

    WriteAddress[0u] = vSwUpdM_Appl_SegmentWriteAddress[index];
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetSegmentWriteAddress
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist segment write addresses in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetSegmentWriteAddress(
  vSwUpdM_OpStatusType OpStatus,
  vSwUpdM_PartitionIdType PartitionId,
  vSwUpdM_ModuleIdType ModuleId,
  vSwUpdM_SegmentIdxType SegmentIdx,
  vSwUpdM_AddressType  WriteAddress,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if ((PartitionId < VSWUPDM_APPL_PARTITION_COUNT)
    && (ModuleId < VSWUPDM_APPL_MODULE_COUNT)
    && (SegmentIdx < VSWUPDM_APPL_SEGMENT_COUNT))
  {
    /* Example (1/4): PartitionId = 1; #Modules = 2; #Segments = 3 -> partitionIndex = 6 */
    uint32 partitionIndex = (uint32)(PartitionId * vSwUpdM_GetSizeOfModule() * vSwUpdM_GetSizeOfVarSegments());

    /* Example (2/4): ModuleId = 1; #Segments = 3 -> moduleIndex = 3 */
    uint32 moduleIndex = (uint32)(ModuleId * vSwUpdM_GetSizeOfVarSegments());

    /* Example (3/4): SegmentIdx = 1 -> segmentIndex = 1 */
    uint32 segmentIndex = (uint32)(SegmentIdx);

    /* Example (4/4): 6 + 3 + 1 -> index = 10 */
    uint32 index = partitionIndex + moduleIndex + segmentIndex;


    vSwUpdM_Appl_SegmentWriteAddress[index] = WriteAddress;

    retVal = /*E_OK;*/vSwUpdM_Appl_WriteSegmentWriteAddressToNvm();
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_GetResumeInfo
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Read resume information from non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_GetResumeInfo(
  vSwUpdM_OpStatusType OpStatus,
  P2VAR(vSwUpdM_ExtendedResumeInfoType, AUTOMATIC, VSWUPDM_APPL_VAR) ResumeInfo)
{
  Std_ReturnType retVal = vSwUpdM_Appl_ReadResumeInfoFromNvm();

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  if (retVal == E_OK)
  {
    ResumeInfo[0u].ResumeInfo.CurrentService = vSwUpdM_Appl_ResumeInfo.ResumeInfo.CurrentService;
    ResumeInfo[0u].ResumeInfo.IsAddressValid = vSwUpdM_Appl_ResumeInfo.ResumeInfo.IsAddressValid;
    ResumeInfo[0u].ResumeInfo.MemoryAddress = vSwUpdM_Appl_ResumeInfo.ResumeInfo.MemoryAddress;
    ResumeInfo[0u].ResumeInfo.StreamAddress = vSwUpdM_Appl_ResumeInfo.ResumeInfo.StreamAddress;
    ResumeInfo[0u].ResumeInfo.PartitionState = vSwUpdM_Appl_ResumeInfo.ResumeInfo.PartitionState;
    ResumeInfo[0u].ResumeInfo.ServiceState = vSwUpdM_Appl_ResumeInfo.ResumeInfo.ServiceState;
    ResumeInfo[0u].TriggerAddress = vSwUpdM_Appl_ResumeInfo.TriggerAddress;
  }

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetResumeInfo
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Persist resume information in non-volatile memory.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetResumeInfo(
  vSwUpdM_OpStatusType OpStatus,
  P2CONST(vSwUpdM_ExtendedResumeInfoType, AUTOMATIC, VSWUPDM_APPL_CONST) ResumeInfo,
  boolean SyncFlag)
{
  Std_ReturnType retVal = E_NOT_OK;

  VSWUPDM_DUMMY_STATEMENT(OpStatus); /* PRQA S 3112, 3199 */ /* MD_MSR_14.2 */ /*lint -e{438} */

  vSwUpdM_Appl_ResumeInfo.ResumeInfo.CurrentService = ResumeInfo[0u].ResumeInfo.CurrentService;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.IsAddressValid = ResumeInfo[0u].ResumeInfo.IsAddressValid;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.MemoryAddress = ResumeInfo[0u].ResumeInfo.MemoryAddress;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.StreamAddress = ResumeInfo[0u].ResumeInfo.StreamAddress;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.PartitionState = ResumeInfo[0u].ResumeInfo.PartitionState;
  vSwUpdM_Appl_ResumeInfo.ResumeInfo.ServiceState = ResumeInfo[0u].ResumeInfo.ServiceState;
  vSwUpdM_Appl_ResumeInfo.TriggerAddress = ResumeInfo[0u].TriggerAddress;
  retVal = vSwUpdM_Appl_WriteResumeInfoToNvm();

  return retVal;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_ResetDecryptionInitVector
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Reset decryption initialization vector.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_ResetDecryptionInitVector(void)
{
  Std_ReturnType result = E_OK;

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetDecryptionInitVector
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Set decryption initialization vector.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetDecryptionInitVector(
  vSwUpdM_ConstDataPointerType IvData,
  vSwUpdM_LengthType IvSize)
{
  Std_ReturnType result = E_OK;

  VSWUPDM_DUMMY_STATEMENT(IvData); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(IvSize); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_ResetEncryptionInitVector
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Reset encryption initialization vector.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_ResetEncryptionInitVector(void)
{
  Std_ReturnType result = E_OK;

  return result;
}

/***********************************************************************************************************************
 *  vSwUpdM_Appl_SetEncryptionInitVector
 **********************************************************************************************************************/
/*!
 *
 * Internal comment removed.
 *
 *
 * \attention   Must be adapted by integrator: Set encryption initialization vector.
 * \remark      Please consult header file and TechnicalReference_vSwUpdM for detailed information.
 */
FUNC(Std_ReturnType, VSWUPDM_CODE) vSwUpdM_Appl_SetEncryptionInitVector(
  vSwUpdM_ConstDataPointerType IvData,
  vSwUpdM_LengthType IvSize)
{
  Std_ReturnType result = E_OK;

  VSWUPDM_DUMMY_STATEMENT(IvData); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */
  VSWUPDM_DUMMY_STATEMENT(IvSize); /* PRQA S 1338, 2983, 3112 */ /* MD_MSR_DummyStmt */

  return result;
}

#define VSWUPDM_STOP_SEC_APPL_CODE
#include "MemMap.h" /* PRQA S 5087 */ /* MD_MSR_MemMap */

/***********************************************************************************************************************
 *  MISRA JUSTIFICATIONS
 **********************************************************************************************************************/
/* Justification for module-specific MISRA deviations:

  MD_vSwUpdM_Appl_Rule9.3_0686_DefaultInitialization:
    Reason:     Initialization to default value is done on purpose.
    Risk:       Unexpected behavior of component because of values returned by user callouts.
    Prevention: Template code must be adapted to actual configuration.

  MD_vSwUpdM_Appl_Rule13.7_2991_2995_ExampleCode:
    Reason:     Example code contains more error handling than detection. However, when the code is adapted by the
                customer, more errors might occur, and the example code shows that this requires to be handled.
    Risk:       Compiler warnings may occur.
    Prevention: Template code needs to be adapted. Errors must be either detected and handled, or unnecessary handling
                must be removed.

  MD_vSwUpdM_Appl_Rule2.1_2880_ExampleCode:
    Reason:     Example code contains more error handling than detection. However, when the code is adapted by the
                customer, more errors might occur, and the example code shows how it could be handled.
    Risk:       Compiler warnings may occur.
    Prevention: Template code needs to be adapted. Errors must be either detected and handled, or unnecessary handling
                must be removed.

*/

/**********************************************************************************************************************
 *  END OF FILE: vSwUpdM_Appl.c
 *********************************************************************************************************************/
