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

typedef struct {
	char	code[ MAX_DB_REC_CODE ];
	char    desc[ MAX_DB_REC_DESC ];
	char    um[ MAX_DB_REC_UM ];
	Boolean valid;
	UInt16 index;
	UInt16  qty;
} DBRecordType;

#define COMMAND_GET_SO_DETAILS  1
#define COMMAND_SET_PICKED_QTY  2
#define COMMAND_SET_NAME        3
#define QTY_SET_RESULT          4
#define COMMAND_LIST_PICK_SOS   5
#define COMMAND_SO_LISTEN       6

#define MAX_NET_CMD_SIZE 128

extern Boolean SOListFormHandleEvent(EventPtr event);
extern void SOListInit();
extern void initSOListDB();

#endif // _WHSHIP_H_
