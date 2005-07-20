/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#include "order.h"
#include "util.h"
#include <boost/lexical_cast.hpp>
#include "tmplsql/tmplsql.h"
#include "whship.h"

#include <arpa/inet.h>

using namespace std;

//typedef tmplsql::recordset< string,string, uint32_t,uint32_t,       string,   string,string,   uint32_t,uint32_t,uint32_t > order_query_t;
//typedef tmplsql::recordset< uint32_t,string,string,string,string,string,string,string,string> address_query_t;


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


bool
Orders::transmit_picking_listing( Client *client ){
    std::stringstream msg;

    tmplsql::handle sql;
    *sql << "select id, substr(number,0,7), custno, taken_on, ( select processor from so_proc_step where id = sales_order.printed ), total, partial, comments from sales_order where picked is null and taken_on is not null";
    cout << sql->current_statement() << endl;
    tmplsql::rdms::result_set rs = sql->select();

    for ( tmplsql::rdms::result_set::rows_iterator ri=rs.begin(); ri != rs.end(); ++ri ){
        tmplsql::rdms::result_set::fields_iterator fi = ri.begin();
        uint32_t oid = atoi( *fi );
        msg.write( (char*)&oid, sizeof( oid ) );
        ++fi;
        cout << ri[ 1 ] << " : " << ri[ 2 ] << " : " << ri[ 3 ] << " : " << ri[4] << " : " << ri[5] << " : " << ri[6] << " : " << ri[7] << endl;
        for ( ; fi != ri.end(); ++fi ){
            msg << *fi << SEPERATOR;
        }
    }
    client->send_cmd( COMMAND_LIST_PICK_SOS, msg.str().c_str(), msg.str().size() );
    return true;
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
set_addr( string &msg, tmplsql::rdms::result_set::rows_iterator &addr ){
	msg  = addr[ 1 ];
    msg += SEPERATOR;
	msg += addr[ 3 ];
    msg += SEPERATOR;
	msg += addr[ 4 ];
    msg += SEPERATOR;
	if ( ! strlen( addr[ 2 ] ) ) {
		msg += addr[ 5 ];
        msg += ' ';
		msg += addr[ 6 ];
        msg += ", ";
		msg+=addr[ 7 ];
	} else {
		msg+=addr[ 2 ];
	}
	msg += SEPERATOR;
    cout <<  "Address ID: " << addr[0] << " :  " << addr[ 2 ] << " : " << strlen( addr[ 2 ] ) << endl
         << msg << endl;
}

uint16_t
Order::set_picked_qty( Client *client, uint32_t itemid, uint16_t old_qty, uint16_t qty ){
    uint16_t retqty=std::numeric_limits<uint16_t>::max();

    IceUtil::Mutex::Lock lock( items_mutex );

    cout << client->name() << " set qty on " << itemid << " from " << old_qty << " to " << qty << endl;


	items_t::iterator item = items.find( itemid );
	if ( item == items.end() ){
        cout << "No find item" << endl;
	} else if ( old_qty == item->second->picked ){
        cout << "old qty matches" << endl;
        tmplsql::handle sql;
        *sql << "insert into so_sku_pickrec ( sku_xref_id, person, qty ) values ( "
            << itemid << ','
             << tmplsql::quote( client->name() ) << ','
            << qty-old_qty << ')';
        if ( sql->exec() ){
            retqty = qty;
            item->second->picked=qty;
            Clients::picked_qty_changed( client, this, itemid, qty );
        } else {
            cerr << sql->error_msg() << endl; // FIXME Something a tad bit more comprehesive here mayhap?
        }
	} else {
        cout << "old qty no match, should be: " << item->second->picked << endl;
		retqty=item->second->picked;
	}

    uint16_t msg=htons(retqty);

    client->send_cmd( QTY_SET_RESULT, (char*)&msg, 2 );

    return retqty;
}

bool
Order::read_info(){
        tmplsql::handle sql;
        stringstream msg;
        *sql << "select  number, custno, bill_addr_id, ship_addr_id, taken_on, ( select processor from so_proc_step where id = sales_order.printed ), "
             << "total, comments, printed, picked, shipped from sales_order where id=" << id;

        cout << sql->current_statement() << endl;
        tmplsql::rdms::result_set order_rs = sql->select();
        tmplsql::rdms::result_set::rows_iterator order=order_rs.begin();
        if ( order == order_rs.end() ){
            cerr << sql->error_msg() << endl;
            return false; // FIXME is this the correct thing to do here?
        }


        uint32_t noid=htonl(this->id);
        msg.write( (char*)&(noid), sizeof( noid ) );
        msg << order[ 0 ] << SEPERATOR;  //number
        msg << order[ 1 ] << SEPERATOR;  //custno
        msg << order[ 4 ] << SEPERATOR;  //taken_on
        msg << order[ 5 ] << SEPERATOR;  //taken_by
        msg << order[ 6 ] << SEPERATOR;  //total
        msg << order[ 7 ] << SEPERATOR;  //comments

        *sql << "select id,name,unparsable,line1,line2,city,state,zip,company from address where id=" << order[ 2 ] << " or id=" << order[ 3 ];

        tmplsql::rdms::result_set addr_rs = sql->select();

        string bill,ship;
        for ( tmplsql::rdms::result_set::rows_iterator addr=addr_rs.begin(); addr != addr_rs.end(); ++addr ){
            if ( ! strncmp( addr[ 0 ], order[ 2 ], 35 ) && bill.empty() ){
                set_addr( bill, addr );
            } else {
                set_addr( ship, addr );
            }
        }

        msg << bill << ship;

        header=msg.str();

        typedef tmplsql::recordset< uint32_t,string,string,string,string,string,uint32_t,uint32_t,uint32_t> sku_query_t;

        *sql << "select so_sku_xref.id, so_sku.code, so_sku.descrip, so_sku.unit_price, so_sku.ext_price, so_sku.bin, so_sku_xref.req_qty, " 
             << "(select sum(so_sku_pickrec.qty) from so_sku_pickrec where sku_xref_id=so_sku_xref.id),0 "
             << "from so_sku,so_sku_xref where so_sku_xref.sales_sku_id=so_sku.id and so_sku_xref.sales_order_id="
             << id;

        cout << sql->current_statement();
    
        sku_query_t skus(sql);

        cout << sql->error_msg() << endl;

        for ( sku_query_t::iterator sku=skus.begin(); sku != skus.end(); ++sku ){
            Item *i=new Item;
            if ( ! items.count( sku.get<0>() ) ) {

            }
            cout << sku.get<0>() << " = " << sku.get<7>() << endl;

            i->id      = sku.get<0>();
            i->req     = sku.get<6>();
            i->picked  = sku.get<7>();
            i->shipped = sku.get<8>(); // FIXME one thing at a time :)

            i->description = sku.get<1>() + SEPERATOR; // code
            i->description += sku.get<2>() + SEPERATOR; // descrip
            i->description += sku.get<3>() + SEPERATOR; // unit price
            i->description += sku.get<4>() + SEPERATOR; // ext price
            i->description += sku.get<5>() + SEPERATOR; // bin

            items.insert( items_t::value_type( sku.get<0>(), i ) );
        }
        return true;
}

bool
Order::transmit_info( Client* client ){

	if ( header.empty() ){
        read_info();
    }

    stringstream msg;

    msg << header;
    for ( items_t::iterator item=items.begin(); item != items.end(); ++item ){
        uint32_t itemid=htonl( item->second->id );
        uint16_t req=htons(item->second->req);
        uint16_t picked=htons(item->second->picked);
        uint16_t ship=htons(item->second->shipped);

        msg.write( (char*)&itemid, sizeof( item->second->id ) );
        msg.write( (char*)&req, sizeof( item->second->req ) );
        msg.write( (char*)&picked, sizeof( item->second->picked ) );
        msg.write( (char*)&ship, sizeof( item->second->shipped ) );
        msg << item->second->description;
    }
    
    return client->send_cmd( COMMAND_GET_SO_DETAILS, msg.str().c_str(), msg.str().size() );
}

