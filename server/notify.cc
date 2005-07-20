/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/



#include "notify.h"



Notify::Notify( IceUtil::Mutex &mut, uint8_t c, const std::string &ms, const Clients::iterator &beg, const Clients::iterator &e, Order *ex, Client *cl ) :
                IceUtil::Thread(),
                cmd(c),
                msg( ms ),
                mutex( &mut ),
                begin(beg),
                end( e ),
                order( ex ),
                client( cl )
{}



void
Notify::run(){
    mutex->lock();
    const char *buf=msg.c_str();
    uint16_t len=msg.size();
    for ( Clients::iterator c=begin; c!=end; ++c ) {
        if ( order->id == (*c)->listening_to_order_id() && client != *c ){
//            std::cerr << "sending: " << msg << " : " << msg.size() << std::endl;
            (*c)->send_cmd( cmd, buf, len );
//            std::cerr << "sent: " << buf << " : " << len << std::endl;
        }
    }
    mutex->unlock();
}
