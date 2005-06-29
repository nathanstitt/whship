/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_notify_h_
#define _header_notify_h_



#include "order.h"
class Client;

#include <IceUtil/Thread.h>
#include <IceUtil/RecMutex.h>

class Notify : public IceUtil::Thread {  
public:
    Notify( const std::string &msg );
    virtual void run();
private:
    std::strint msg;
};



#endif // _header_notify_h_
