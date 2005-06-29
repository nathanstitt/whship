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

class Clients : public IceUtil::Monitor<IceUtil::Mutex>  {
    friend class Client;
    Clients();
    void add( Client * );
    void remove( Client * );
    void iterator_add();
    void iterator_rm();
    uint32_t iterator_count;
    typedef std::list<Client*> clients_t;
    clients_t clients;
public:
    static Clients* get();
    class iterator {
        iterator( Client* );
    public:
        //! move to next field
        iterator operator++();
        bool operator==( const iterator& ci ) const;
		Client* operator->() const;
        ~iterator();
    };
    iterator begin();
    iterator end();
};

class Client : public IceUtil::Thread {  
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
	void error( const std::string &msg );
	bool dispatch( const char *buffer, int size );
    IceUtil::RecMutex socket_mutex;
};





#endif // _header_client_h_
