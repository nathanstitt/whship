/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_order_h_
#define _header_order_h_

#include <ext/hash_map>
#include <list>
#include <stdint.h>
#include "client.h"

class Order;
class Client;

class Orders {
public:
    static Order* get( Client *client, uint32_t id );
};

class Order {
    friend class Orders;
public:
	bool transmit_info( Client *client );
	uint16_t set_picked_qty( Client* client, uint32_t id, uint16_t old_qty, uint16_t qty );
private:
	Order( uint32_t id );
    uint32_t id;
    void add_client( Client* );
    typedef __gnu_cxx::hash_map<uint32_t,uint16_t> items_t;
    typedef std::list<Client*> clients_t;
    items_t items;
    clients_t clients;
};


#endif // _header_order_h_
