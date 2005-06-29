/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#include "order.h"
#include "util.h"

#include "tmplsql/tmplsql.h"
#include "whship.h"

#include <arpa/inet.h>

using namespace std;

typedef tmplsql::recordset< string,string, uint32_t,uint32_t,       string,   string,string,   uint32_t,uint32_t,uint32_t > order_query_t;
typedef tmplsql::recordset< uint32_t,string,string,string,string,string,string,string,string> address_query_t;


typedef  __gnu_cxx::hash_map<uint32_t, Order*> orders_hash_t;
static orders_hash_t orders_hash;
static IceUtil::Mutex orders_mutex;


Order*
Orders::get( Client *client, uint32_t id ){
    IceUtil::Mutex::Lock lock( orders_mutex ); // Lock a mutex
    orders_hash_t::iterator it = orders_hash.find( id );
    Order *ret;
    if ( it == orders_hash.end() ){
        ret=new Order( id );
        orders_hash.insert( orders_hash_t::value_type( id, ret ) );
    } else {
        ret = it->second;
    }
    ret->add_client( client );
    return ret;
}


Order::Order( unsigned int oid ):
    id( oid ){ }


void
Order::add_client( Client *client ){
    clients_t::const_iterator result=find( clients.begin(), clients.end(), client );
    if ( result == clients.end() ){
        clients.push_back( client );
    }
}


void
set_addr( string &msg, address_query_t::iterator &addr ){
	msg =addr.get<1>() + SEPERATOR;
	msg+=addr.get<3>() + SEPERATOR;
	msg+=addr.get<4>() + SEPERATOR;
	if ( addr.get<2>().empty() ){
		msg+=addr.get<5>() + ' ';
		msg+=addr.get<6>() + ", ";
		msg+=addr.get<7>();
		// + SEPERATOR;
	} else {
		msg+=addr.get<2>();
	}
	msg += SEPERATOR;
}

uint16_t
Order::set_picked_qty( Client *client, uint32_t id, uint16_t old_qty, uint16_t qty ){
    uint16_t retqty;
    cout << client->name() << " set qty on " << id << " from " << old_qty << " to " << qty << endl;

	items_t::iterator item = items.find( id );
	if ( item == items.end() ){
        cout << "No find item" << endl;
        retqty=std::numeric_limits<uint32_t>::max();
	} else {
        cout << "found item, qty=" << item->second << endl;
    }
	if ( old_qty == item->second ){
        cout << "old qty matches" << endl;
		retqty = item->second = qty;

        tmplsql::handle sql;
        *sql << "insert into so_sku_pickrec ( sku_xref_id, person, qty ) values ( "
            << id << ','
             << tmplsql::quote( client->name() ) << ','
            << qty-old_qty << ')';
        if ( ! sql->exec() ){
            cout << sql->error_msg() << endl;
        }
	} else {
        cout << "old qty no match" << endl;
		retqty=item->second;
	}
    client->sendmsg( (char*)(&retqty), sizeof(retqty) );
    return retqty;
}



bool
Order::transmit_info( Client* client ){

	tmplsql::handle sql;

	stringstream msg;

	*sql << "select  number, custno, bill_addr_id, ship_addr_id, taken_on, total, comments, printed, picked, shipped from sales_order where id=" << id;

 	cout << sql->current_statement() << endl;

	order_query_t rs(sql);

 	order_query_t::iterator order = rs.begin();
 	if ( order == rs.end() ) {
 		cerr << sql->error_msg() << endl;
 		// FIXME Send Error
 		return false;
 	}

	msg << order.get<0>() << SEPERATOR;  //number
	msg << order.get<1>() << SEPERATOR;  //custno
	msg << order.get<4>() << SEPERATOR;  //taken_on
	msg << order.get<5>() << SEPERATOR;  //total
	msg << order.get<6>() << SEPERATOR;  //comments
	*sql << "select id,name,unparsable,line1,line2,city,state,zip,company from address where id=" << order.get<2>() << " or id=" << order.get<3>();
	address_query_t addrs(sql);
	string bill,ship;
	for ( address_query_t::iterator addr=addrs.begin(); addr != addrs.end(); ++addr ){
		uint32_t id=addr.get<0>();
		if ( id == order.get<2>() && bill.empty() ){
			set_addr( bill, addr );
		} else {
			set_addr( ship, addr );
		}
	}

	msg << bill << ship;

	typedef tmplsql::recordset< uint32_t,string,string,string,string,string,uint32_t,uint32_t> sku_query_t;

	*sql << "select so_sku_xref.id, so_sku.code, so_sku.descrip, so_sku.unit_price, so_sku.ext_price, so_sku.bin, so_sku_xref.req_qty, " 
	     << "(select sum(so_sku_pickrec.qty) from so_sku_pickrec where sku_xref_id=so_sku_xref.id) "
	     << "from so_sku,so_sku_xref where so_sku_xref.sales_sku_id=so_sku.id and so_sku_xref.sales_order_id="
	     << id;

	cout << sql->current_statement();

	sku_query_t skus(sql);

	cout << sql->error_msg() << endl;

	for ( sku_query_t::iterator sku=skus.begin(); sku != skus.end(); ++sku ){

        if ( ! items.count( sku.get<0>() ) ) {
            items.insert( items_t::value_type( sku.get<0>(), sku.get<7>() ) );
        }
        cout << sku.get<0>() << " = " << sku.get<7>() << endl;

		msg << sku.get<0>() << SEPERATOR
		    << sku.get<1>() << SEPERATOR
		    << sku.get<2>() << SEPERATOR 
		    << sku.get<3>() << SEPERATOR 
		    << sku.get<4>() << SEPERATOR
		    << sku.get<5>() << SEPERATOR
		    << sku.get<6>() << SEPERATOR
		    << sku.get<7>() << SEPERATOR;
	}

    return client->sendmsg( msg.str().c_str(), msg.str().size() );
}
