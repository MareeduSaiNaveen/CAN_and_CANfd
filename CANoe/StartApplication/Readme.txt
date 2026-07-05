*****************************************************************************
* Usage of CANoe DLLs in the Start Application DIAG use case                *
*                                                                           *
* The Start Application DIAG use case requires the osek_tp.dll for          *
* handling CanTp and/or FlexRayTPISO.DLL for handling FrTpIso.              *
*                                                                           *
*                                        2016-07-27, Vector Informatik GmbH *
*****************************************************************************

StartApplication.cfg
  If the configuration cannot find the required DLLs during loading, please
  provide the path to the needed DLL from your CANoe Exec folder, for
  example: C:\Program Files (x86)\Vector CANwin 8.5\Exec32\osek_tp.dll

  Those DLLs are typically referenced by the node "PanelAbstraction" which
  handles the bus-specific logic in the CAPL file "CanoePanelAbstraction.can".
  I.e., if your DIAG use case somehow does not work, check if the
  referenced DLL is the one from your CANoe Exec folder.

*****************************************************************************
* Usage of SecOC in the Start Application COM use case                      *
*                                                                           *
* The Start Application COM use case with SecOC requires importing the      *
* StartApplicationSecOCProfile.xml into your Vector Security Manager        *
* and the SecMgrCANoeClient.dll for the SecOC handling.                     *
*                                                                           *
*                                        2017-10-04, Vector Informatik GmbH *
*****************************************************************************

CANoe Version: SecOC is only available for CANoe 10 SP3 and later!

Vector Security Manager
  Open the Vector Security Manager from the CANoe ribbon "Tools" and import
  the file "Configuration\StartApplicationSecOCProfile.xml" located in the
  same path as your "StartApplication.cfg".

StartApplication.cfg
  Check the security configuration of your CANoe configuration: Therefore go
  to the ribbon "Simulation" and open the security configuration.
  Ensure that the previously imported security profile "StartApplicationSecOC"
  is assigned to all channels using SecOC.

  If the configuration cannot find the required DLL during loading, please
  provide the path to the needed DLL from your CANoe Exec folder, e.g.:
  "C:\Program Files (x86)\Vector CANwin 10.0\Exec32\SecMgrCANoeClient.dll"

  This DLL must be referenced by the node which handles the SecOC specific
  part in the CAPL file "StartApplicationSecOCMgr.can".
  I.e., if SecOC somehow does not work, check if the referenced DLL is
  available.


*****************************************************************************
* Usage of vFlash in the Start Application FBL use case                     *
*                                                                           *
* The Start Application FBL use case requires the vFlashNodeLayer.dll for   *
* handling the vFlash API access.                                           *
*                                                                           *
*                                        2018-05-30, Vector Informatik GmbH *
*****************************************************************************

StartApplication.cfg
  If the configuration cannot find the required DLL during loading, please
  provide the path to the needed DLL from your CANoe Exec folder, for
  example: C:\Program Files (x86)\Vector CANwin 8.5\Exec32\vFlashNodeLayer.dll

  This DLL is typically referenced by the node "PanelAbstraction" which
  handles the vFlash remote control in the CAPL file 
  "CanoePanelAbstraction.can". I.e., if your FBL use case somehow does not 
  work, check if the referenced DLL is available.

  Note: A vFlash installation is required for the FBL use case in addition to
        the CANoe installation.

*****************************************************************************
* Usage of SECURITY in the Start Application SECURITY use case              *
*                                                                           *
* The Start Application SECURITY use case requires importing the Vector     *
* Security Manager SecMgrCANoeClient.dll.                                   *
*                                                                           *
*                                        2022-06-15, Vector Informatik GmbH *
*****************************************************************************

CANoe Version: The Start Application CAPL code supports the usage of the 
               CANoe11 SP3 or later APIs.

StartApplication.cfg
  If the configuration cannot find the required DLL during loading, please
  provide the path to the needed DLL from your CANoe Exec folder, e.g.:
  "C:\Program Files\Vector CANwin 11.0\Exec32\SecMgrCANoeClient.dll"

  This DLL must be referenced by the node which handles the CAPL code file 
  "CanoePanelAbstraction.can".
  I.e., if Security use case somehow does not work, check if the referenced DLL 
  is available.
