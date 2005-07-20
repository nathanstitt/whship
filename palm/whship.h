//
//	Palm App Name:   		"BasicApp"
//
//	Palm App Version:		"1.0"


#ifndef _WHSHIP_H_
#define _WHSHIP_H_

#include <PalmOS.h>
#include <StringMgr.h>
#include <PalmTypes.h>
#include <PalmCompatibility.h>
#include "pilot.h"
#include "scan-manager-defs.h"				// Scan Manager constant definitions
#include "scan-manager-struct.h"			// Scan Manager structure definitions 
#include "scan-manager.h"	 			// Scan Manager API function definitions
#include "utils.h"
#include "network.h"
#include "so_listing.h"
#include "picking.h"

#define COMMAND_GET_SO_DETAILS  	1
#define COMMAND_SET_PICKED_QTY  	2
#define COMMAND_SET_NAME        	3
#define QTY_SET_RESULT          	4
#define COMMAND_LIST_PICK_SOS   	5
#define COMMAND_SO_LISTEN       	6
#define COMMAND_REFRESH_PICK_LISTING 	7

#define MAX_NET_CMD_SIZE 		2048

#define NUM_SO_LIST_ELEMENTS 		7
#define EVENT_WAIT_TICKS    		5


#define SO_LIST_POS_COMMENTS   6

#endif // _WHSHIP_H_
