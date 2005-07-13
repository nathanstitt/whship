/************************************************************************
* COPYRIGHT: 	Copyright  ©  1998 Symbol Technologies, Inc. 
*
* FILE: 		Utils.c
*
* SYSTEM: 		Symbol barcode scanner for Palm III.
*
* MODULE: 		Utility functions.
*
* DESCRIPTION: 	Commonly used utility functions.
*
* FUNCTIONS: 	GetObjectPtr		// Get a UI element contained in a Form
*				SetFieldText		// Set the text in a field
*				FreeFieldText		// Free the field's allocated text handle
*				ScanGetBarTypeS...	// Get barCode type string from resource
*
* HISTORY:     3/2/97    SS   Created
*              ...
*************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif
#include <PalmOS.h>
#include <StringMgr.h>
#include <PalmTypes.h>
#include <PalmCompatibility.h>

#include <SysEvtMgr.h>

#include "utils.h"
#include "whship.h"
#include "scan-manager-defs.h"

	extern FormPtr Form;
	extern UInt8 NumCompressedWords;
	extern MemHandle CompressedWordsMemHandle;
	extern MemHandle CompressedWordsMemHandle;
	extern char *CompressedWordsString;
	extern char *CompressedWords[ 255 ];
	extern char *DeviceName;
#ifdef __cplusplus
}
#endif

extern char msg[40];

/***********************************************************************
 *
 * FUNCTION:    GetObjectPtr
 *
 * DESCRIPTION: This routine returns a pointer to an object in the current
 *              form.
 *
 * PARAMETERS:  objectID (in) - The resource ID of the control to get.
 *
 * RETURNED:    Pointer to the control.
 *
 ***********************************************************************/
MemPtr GetObjectPtr (UInt16 objectID)
{
	FormPtr frm;
	frm = FrmGetActiveForm ();
	if( frm )
		return (FrmGetObjectPtr (frm, FrmGetObjectIndex (frm, objectID)));
	else
		return NULL;
}

Char* GetField( FieldPtr field )
{
	Char *p = FldGetTextPtr(field);
	return (p ? p : "");
}

FieldPtr SetField(  UInt16 fieldID, MemPtr str)
{

	UInt16		obj;
	FieldPtr	fld;
	CharPtr		p;
	VoidHand	h;
	
	obj = FrmGetObjectIndex( Form, fieldID);
	fld = (FieldPtr)FrmGetObjectPtr( Form, obj);
	h = (VoidHand)FldGetTextHandle(fld);
	if (h == NULL)
	{
		h = MemHandleNew (FldGetMaxChars(fld)+1);
		ErrFatalDisplayIf(!h, "No Memory");
	}
	
	p = (CharPtr)MemHandleLock(h);
	StrCopy(p, str);
	MemHandleUnlock(h);
	
	FldSetTextHandle(fld, (Handle)h);

	FrmDrawForm( Form );
	return fld;
}



Err makeUpper(Char * outDstText, Char * inSrcText)
{
	// I assume outDstText is at least as big as inSrcText
	UInt16 ioDstLength = StrLen(inSrcText);
	Err err;
	// convert string
	err = TxtTransliterate (inSrcText, StrLen(inSrcText),
				outDstText, &ioDstLength, translitOpUpperCase);
	// terminate the converted string
	if (!err)
		outDstText[ioDstLength] = '\0';
	return err;
}


Err RomVersionCompatible(UInt32 requiredVersion, UInt16 launchFlags)
{
   UInt32 romVersion;

   // See if we're on in minimum required version of the ROM or later.
   FtrGet(sysFtrCreator, sysFtrNumROMVersion, &romVersion);
   if (romVersion < requiredVersion) {
      if ((launchFlags & (sysAppLaunchFlagNewGlobals | sysAppLaunchFlagUIApp)) ==
          (sysAppLaunchFlagNewGlobals | sysAppLaunchFlagUIApp)) {
         FrmAlert (RomIncompatibleAlert);
        
         // Palm OS 1.0 will continuously relaunch this app unless we switch to 
         // another safe one.
         if (romVersion <= kPalmOS10Version) {
            AppLaunchWithCommand(sysFileCDefaultApp, sysAppLaunchCmdNormalLaunch, NULL);
         }
      }
        
      return sysErrRomIncompatible;
   }

   return errNone;
}


#define GeneralAlert                              1201


	



void *GetObjectFromForm(FormPtr form, UInt16 objectID)
{
  return FrmGetObjectPtr(form, 
    FrmGetObjectIndex(form, objectID));
}

