/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_whship_h_
#define _header_whship_h_

#define SEPERATOR '\0'


enum commands {
	COMMAND_GET_SO_DETAILS 	     = 1,
	COMMAND_SET_PICKED_QTY 	     = 2,
	COMMAND_SET_NAME       	     = 3,
	QTY_SET_RESULT         	     = 4,
	COMMAND_LIST_PICK_SOS  	     = 5,
	COMMAND_SO_LISTEN      	     = 6,
	COMMAND_REFRESH_PICK_LISTING = 7,
};



#include <Ice/Ice.h>
#include <Ice/Service.h>
#include <IceUtil/Thread.h>

class WHShip : public Ice::Service {
protected:
    virtual bool start(int, char * []);
private:
	IceUtil::ThreadPtr clistener,listener;
};






#endif // _header_whship_h_
