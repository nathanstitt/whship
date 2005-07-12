/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_client_h_
#define _header_client_h_

#include "order.h"
class Order;

#include <IceUtil/Thread.h>
#include <IceUtil/RecMutex.h>
#include <IceUtil/Monitor.h>
#include <list>

class Client;

class Clients {
    friend class Client;
    static void add( Client *client );
    static void del( Client *client );
public:
    typedef std::list<Client*>::iterator iterator;
    //    static void send_broadcast( const char *data, uint32_t  len );
    static void picked_qty_changed( Client *client, Order *order, uint32_t itemid, uint16_t qty );
};


class Client : public IceUtil::Thread {  
    friend class Notify;
public:
	Client( uint16_t socket );
	virtual void run();
    const std::string& name();
    bool sendmsg( const char *data, uint32_t  len );
    bool sendmsg( const char *data, uint32_t *len );
private:
    std::string devname;
    uint16_t socket;
    Order *order;
    uint32_t listen_id;
	void error( const std::string &msg );
	bool dispatch( const char *buffer, int size );
    IceUtil::RecMutex socket_mutex;
};





#endif // _header_client_h_
