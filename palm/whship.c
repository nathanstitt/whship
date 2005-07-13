/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/******************************************************************************
 *
 * Copyright (c) 1999-2004 PalmSource, Inc. All rights reserved.
 *
 * File: AppMain.c
 *
 *****************************************************************************/

#include <DLServer.h>
#include "whship.h"
#include "utils.h"
#include "network.h"


#define  SCANDATA_WIDTH	145


DmOpenRef       	db;

char msg[40];
char ItemCode[16];

/***********************************************************************
 *
 *	Entry Points
 *
 ***********************************************************************/


/***********************************************************************
 *
 *	Internal Constants
 *
 ***********************************************************************/
#define appFileCreator			'ALLM'	// register your own at http://www.palmos.com/dev/creatorid/
#define appVersionNum			0x01
#define appPrefID				0x00
#define appPrefVersionNum		0x01

#define MAX_RECORD_SIZE 100

#define ourMinVersion           sysMakeROMVersion(3,0,0,sysROMStageRelease,0)

#define SEPERATOR '|'
typedef DBRecordType* DBRecordTypePtr;

static DBRecordType CurrentRecord;


FieldPtr InputField;
FieldPtr QtyField;
FormPtr Form;
ListPtr ItemsList;


extern NetSocketRef netSocket;
char *CompressedWordsString;
char *CompressedWords[ 255 ];
UInt8 NumCompressedWords;
MemHandle CompressedWordsMemHandle;

/***********************************************************************
 *
 *	Internal Functions
 *
 ***********************************************************************/



Boolean IncrementQty(){
 	char qty[5];
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	StrIToA(qty, StrAToI( GetField( QtyField ) ) + 1 );


	FldSetDirty( QtyField, true );

	return true;
};

Boolean MinusQty(){
 	char qty[5];
	UInt16 nq;
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	nq = StrAToI( GetField( QtyField ) );
	if ( nq ){
		StrIToA(qty, nq - 1 );

		FldSetDirty( QtyField, true );
		return true;
	} else {
		return false;
	}
};



/***********************************************************************
 *
 * FUNCTION:    AppHandleEvent
 *
 * DESCRIPTION: This routine loads form resources and set the event
 *              handler for the form loaded.
 *
 * PARAMETERS:  event  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean AppHandleEvent(EventType* pEvent)
{
	UInt16 		formId;
	FormType* 	pForm;
	Boolean		handled = false;

	if (pEvent->eType == frmLoadEvent) {
		// Load the form resource.
		formId = pEvent->data.frmLoad.formID;
		
		pForm = FrmInitForm(formId);
		FrmSetActiveForm(pForm);

		
		// Set the event handler for the form.  The handler of the currently
		// active form is called by FrmHandleEvent each time is receives an
		// event.
		switch (formId) {
			case SOListForm:
				FrmSetEventHandler( pForm, SOListFormHandleEvent );
				SOListInit();
				break;
			default:
				break; 
		}
		handled = true;
	}
	
	return handled;
}

void
initBarcodeScanner(){
	Err error;
	// Now, open the scan manager library	
	error = ScanOpenDecoder();
	if (!error) {
		// Set decoder parameters we care about...
		ScanCmdScanEnable(); 				// enable scanning
		ScanSetTriggeringModes( HOST ); 	// allow software-triggered scans (from our Scan button)
		ScanSetBarcodeEnabled( barUPCA, true ); 	// Enable any barcodes to be scanned
		ScanSetBarcodeEnabled( barUPCE, true );
		ScanSetBarcodeEnabled( barUPCE1, true );
		ScanSetBarcodeEnabled( barEAN13, true );
		ScanSetBarcodeEnabled( barEAN8, true );
		ScanSetBarcodeEnabled( barBOOKLAND_EAN, true);
		ScanSetBarcodeEnabled( barCOUPON, true);
		ScanSetBarcodeEnabled( barPDF417, true);
	}
}



/***********************************************************************
 *
 * FUNCTION:     AppStart
 *
 * DESCRIPTION:  Get the current application's preferences.
 *
 * PARAMETERS:   nothing
 *
 * RETURNED:     Err value errNone if nothing went wrong
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Err AppStart(void)
{

	// Make sure we're running on Symbol hardware before attempting to 
	// open the decoder or netlib
	if ( ScanIsPalmSymbolUnit() ) {
		initBarcodeScanner();
	}

	connectNetwork();

	//	db=initDB();
	initSOListDB();
	FrmGotoForm(SOListForm);

	return errNone;
}


/***********************************************************************
 *
 * FUNCTION:    AppStop
 *
 * DESCRIPTION: Save the current state of the application.
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppStop(void)
{
	// Close all the open forms.
	FrmCloseAllForms();
	if (ScanIsPalmSymbolUnit())
	{
		// Disable the scanner and Close Scan Manager shared library
		ScanCmdScanDisable(); 			
		ScanCloseDecoder(); 	
	}
 	disConnectNetwork();
// 	DmCloseDatabase(db);
}


/***********************************************************************
 *
 * FUNCTION:    AppEventLoop
 *
 * DESCRIPTION: This routine is the event loop for the application.  
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppEventLoop(void)
{
	Err		error;
	EventType	event;

//    	char keyval[5];
	do {
		EvtGetEvent(&event, evtWaitForever);

		if (  event.eType == keyDownEvent ){
			UInt16 key = event.data.keyDown.chr;

			if ( 518 == key || 519 == key ){
				SndPlaySystemSound( sndClick );
				IncrementQty();
				continue;
			} else if ( 517 == key || 516 == key){
				SndPlaySystemSound( sndClick );
				MinusQty();
				continue;
			} else if ( 11 == key || 12 == key ){
				UInt16 indx=CurrentRecord.index;
				if ( 12==key && indx < DmNumRecords(db)-1 ) {
					indx+=1;
				} else if ( indx) {
					indx-=1;
				}

			}
			// 11 up 12 down

		}
		
		if (SysHandleEvent(&event))
			continue;
			
		if (MenuHandleEvent(0, &event, &error))
			continue;
			
		if (AppHandleEvent(&event))
			continue;

		FrmDispatchEvent(&event);

	} while (event.eType != appStopEvent);
}


/***********************************************************************
 *
 * FUNCTION:    PilotMain
 *
 * DESCRIPTION: This is the main entry point for the application.
 *
 * PARAMETERS:  cmd - word value specifying the launch code. 
 *              cmdPB - pointer to a structure that is associated with the launch code. 
 *              launchFlags -  word value providing extra information about the launch.
 * RETURNED:    Result of launch
 *
 * REVISION HISTORY: 
 *
 *
 ***********************************************************************/
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{

	Err error;

	error = RomVersionCompatible (ourMinVersion, launchFlags);
	if (error) return (error);

	switch (cmd) {
		case sysAppLaunchCmdNormalLaunch:
			if ((error = AppStart()) == 0) {			
				AppEventLoop();
				AppStop();
			}
			break;

		default:
			break;
	}
	
	return error;
}


