#ifndef APP_CANIF_H
#define APP_CANIF_H

#include "Std_Types.h"
#include "CanIf_Types.h"

void App_BusOffHandler(uint8 ControllerId);
void App_ModeIndication(uint8 ControllerId, CanIf_ControllerModeType mode);

#endif