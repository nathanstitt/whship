/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/

#include "whship.h"
#include "utils.h"

/***********************************************************************
 *
 * FUNCTION:    MainFormHandleEvent
 *
 * DESCRIPTION: This routine is the event handler for the 
 *              "MainForm" of this application.
 *
 * PARAMETERS:  pEvent  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/


#include "whship.h"

// global
UInt32     current_so_id=0;

static UInt16     so_list_current_index=0;
static FormPtr    our_form;
static ListPtr    our_list;
static DmOpenRef  so_db=0;
static Err        error;
static UInt32     last_tap=0;
static UInt32     wait_num_ticks;

// private funcs
static void    solist_draw_list_row(UInt index, RectanglePtr bounds, CharPtr *data);
static Boolean solist_decode_scan( Int16 extendedDataLength, Boolean extend );
static void    solist_select( UInt16 index );

void
solist_init()
{
 	LocalID dbID;
 	UInt16	dbCard;
    wait_num_ticks = SysTicksPerSecond();
    our_form=FrmGetActiveForm();
    our_list = FrmGetObjectPtr( our_form,
                                 FrmGetObjectIndex( our_form, SOListCtrl ) 
                                 );

    FrmSetFocus( our_form, FrmGetObjectIndex( our_form, SOListCtrl ) );
    LstSetDrawFunction( our_list, (ListDrawDataFuncPtr)solist_draw_list_row );

    if ( ! so_db ){
        if ( ( so_db = DmOpenDatabaseByTypeCreator( DBType, CreatorID, dmModeReadWrite | dmModeShowSecret) ) ) {
            DmOpenDatabaseInfo( so_db, &dbID, NULL, NULL, &dbCard, NULL);
        } else {
            /* create DB */		
            if ( ( error = DmCreateDatabase(0, SODBName, CreatorID, DBType, false) ) )
                ErrAlert( error );
            
            if ( ! ( so_db = DmOpenDatabaseByTypeCreator( DBType, CreatorID, dmModeReadWrite | dmModeShowSecret ) ) )
                ErrAlert( dmErrCantOpen );
        }
    }
	solist_request_refresh();
}


void
solist_request_refresh()
{
    net_request_so_pick_listing();
}



void
solist_fill_db( UInt16 size, const char *msg ){
    Err err;
    UInt32 oldpos,pos,index;
    UInt16 newpos=dmMaxRecordIndex;
    UInt16 num_records=DmNumRecords( so_db );
    UInt16 cur_rec=0;
    MemHandle rec;
    void *recPtr;


    oldpos=pos=0;
    while ( pos < size ){
        oldpos=pos;
        pos+=sizeof( UInt32 );
        for ( index=0; index < NUM_SO_LIST_ELEMENTS; ++index ){
//             StrPrintF (msgBuf, "%li %s",pos, (msg+pos) );
//             ErrDislay(  msgBuf );
            pos+=(StrLen( msg+pos )+1);
        }
   //      StrPrintF (msgBuf, "Rec: %i/%i", cur_rec, num_records );
//         ErrDisplay(  msgBuf );

        if ( cur_rec < num_records ){

            rec=DmGetRecord( so_db, cur_rec );


            DmResizeRecord( so_db, cur_rec, (pos-oldpos)+4 );
        } else {
            rec=DmNewRecord( so_db,
                             &newpos,
                             (pos-oldpos)+4
                             );
        }
        if ( rec ){

            recPtr = MemHandleLock(rec);

            err = DmWrite( recPtr, 0, msg+oldpos, (pos-oldpos)+4 );
            if ( err != errNone ){
                 ErrAlert( err );
             }
             MemHandleUnlock(rec);
             DmReleaseRecord( so_db, cur_rec,false );
        } else {
             ErrAlert( DmGetLastErr() );
        }
        ++cur_rec;
    };

    while ( ++cur_rec < num_records ){
        DmRemoveRecord( so_db, cur_rec );
    }

    LstSetListChoices( our_list, NULL, DmNumRecords( so_db )-1 );    
    LstDrawList ( our_list );

}

static
void
solist_select( UInt16 index )
{
 	MemHandle  recH;
	char      *rec=0;
    char       i;
    FieldPtr   fld;
    ScrollBarType *bar;
    UInt16    scrollPos, textHeight, fieldHeight, maxValue;
    ListType *list=0;

    fld=GetObjectPtr( SOListComments );
    bar=GetObjectPtr( SOListCommentsScroll );
 	if ( ( recH = (MemHandle)DmQueryRecord( so_db, index ) ) ) {
		rec=MemHandleLock ( recH );
		if ( rec ){
            current_so_id=*rec;
			rec+=4;
            for ( i=0; i<SO_LIST_POS_COMMENTS; ++i ){
                rec+=StrLen(rec)+1;
            }
            SetField( SOListComments, rec );
		}
		MemHandleUnlock( recH );
    }
	DmReleaseRecord( so_db, index, false);

    if ( ! rec ){
        current_so_id=0;
        LstSetSelection( list, noListSelection );
        return;
    }

    FldGetScrollValues ( fld, &scrollPos, &textHeight, &fieldHeight );

    if (textHeight > fieldHeight) 
        maxValue = textHeight - fieldHeight; 
    else if (scrollPos) 
        maxValue = scrollPos; 
    else 
        maxValue = 0; 
  
    SclSetScrollBar ( bar, scrollPos, 0, maxValue, fieldHeight-1 );

    so_list_current_index=index;

}

static
void
solist_scroll_comments( Int16 lines ){
    FieldPtr fld = GetObjectPtr( SOListComments ); 
    if ( lines > 0 )
        FldScrollField(fld, -lines, winDown );
    else
        FldScrollField(fld, lines, winUp );
}


void
solist_scroll( WinDirectionType dir ){
    Int16 index;
    ListType *list=GetObjectPtr( SOListCtrl );
    index=LstGetSelection(list);
    if ( noListSelection  == index ){
        return;
    }
    if ( winUp==dir && index ) {
        index-=2;
    } else if ( index < LstGetNumberOfItems( list ) ){
        ++index;
    }
    LstSetSelection( list, index );
    solist_select( index );
}

Boolean
solist_form_handle_event( EventPtr event )
{
	Boolean handled = true;
	FormPtr Form;
    UInt32  tm;
//    char msgBuf[50];
    switch ( event->eType )
        {
        case ctlSelectEvent:
            break;
        case lstSelectEvent:
            tm=TimGetTicks();
            if ( ( ( tm-last_tap ) < wait_num_ticks )
                 && ( event->data.lstSelect.selection == so_list_current_index ) ){
                FrmGotoForm( PickForm );
            } else {
                last_tap=tm;
                solist_select( event->data.lstSelect.selection );
            }
            break;
        case scanDecodeEvent:
            if ( solist_decode_scan( (Int16)(((ScanEventPtr)event)->scanData.scanGen.data2 ), 
                                     ((ScanEventPtr)event)->scanData.scanGen.data1 & EXTENDED_DATA_FLAG) ){
            }
        case frmOpenEvent:
            Form = FrmGetActiveForm();
            FrmDrawForm( Form );
            solist_init();
        case sclRepeatEvent:
            solist_scroll_comments( event->data.sclRepeat.newValue - event->data.sclRepeat.value );
            break; 

        case keyDownEvent:
//             StrPrintF (msgBuf, "foo: %i", event->data.keyDown.chr );
//             ErrDisplay( msgBuf );			
            switch  ( event->data.keyDown.chr ){
            case vchrPageUp:
                solist_scroll( winUp );
            case vchrPageDown:
                solist_scroll( winDown );
            default:
                handled=false;
            }
            break;
        default:
            handled=false;
        }

	return handled;
}


Boolean
solist_decode_scan( Int16 extendedDataLength, Boolean extend )
{

	MESSAGE 		decodeDataMsg;
	Int16			status;
	MemHandle		hExtendedData;
	UInt8			*pExtendedData;
	Int16			extendedDataType;
	//	UInt16			numlines;
	Boolean ret=false;
      

	if ( extend )	{
		hExtendedData = MemHandleNew( extendedDataLength );
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		status = ScanGetExtendedDecodedData(extendedDataLength, &extendedDataType, pExtendedData);
	}
	else	{
		status = ScanGetDecodedData( &decodeDataMsg );
		extendedDataType = decodeDataMsg.type;
		extendedDataLength = decodeDataMsg.length;
		hExtendedData = MemHandleNew(extendedDataLength+1);
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		pExtendedData[extendedDataLength] = '\0';
		MemMove( &pExtendedData[0], &decodeDataMsg.data[0], extendedDataLength+1 );		
	}
	
	if( status == STATUS_OK ) // if we successfully got the decode data from the API...
	{
		//FieldPtr 		pField;
		// Check to see if this scan was a "No Data Read" (indicated by type of zero).
		if( extendedDataType) {

// 		  	/* Set up data display field to display the memory */
// 			pField = (FieldPtr)GetObjectPtr(ItemInputField);


			// hide field so we don't
			// see the data scroll in
			ret=true;
		}
	}

	MemHandleUnlock( hExtendedData );
	MemHandleFree( hExtendedData );

	return ret;
}


static void
solist_draw_list_row( UInt index, RectanglePtr bounds, CharPtr *data )
{
 	MemHandle		recH;
	char *rec;
    char i;
    UInt16 len;
 	if ( ( recH = (MemHandle)DmQueryRecord( so_db, index ) ) ) {
		rec=MemHandleLock ( recH );
		if ( rec ){
			rec+=4;
			WinDrawChars( rec, StrLen(rec), bounds->topLeft.x, bounds->topLeft.y);
            rec+=StrLen(rec)+1;
			WinDrawChars(  rec, StrLen(rec), bounds->topLeft.x+40, bounds->topLeft.y);
            rec+=StrLen(rec)+6;
            WinDrawChars(  rec, StrLen(rec), bounds->topLeft.x+85, bounds->topLeft.y);
            for ( i=0; i<2; ++i ){
                rec+=StrLen(rec)+1;
            }
            len=StrLen(rec);
			WinDrawChars( rec, StrLen(rec), bounds->topLeft.x+145-(len*4), bounds->topLeft.y);
            rec+=StrLen(rec)+1;
            if ( 't' == *rec ){
                WinDrawChars( "P", StrLen(rec), bounds->topLeft.x+150, bounds->topLeft.y);
            }
		}
		MemHandleUnlock( recH );
    }
	DmReleaseRecord( so_db, index, false);
}
