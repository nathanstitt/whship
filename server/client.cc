/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#include "client.h"
#include "whship.h"
#include "order.h"
#include "notify.h"
#include <list>

#include <arpa/inet.h>

#define BUFFSIZE 2048

using namespace std;


typedef list<Client*> clients_list_t;
static IceUtil::Mutex clients_mutex;
static clients_list_t clients_list;

void
Clients::add( Client *client ){
    IceUtil::Mutex::Lock lock( clients_mutex );
    clients_list.push_back( client );
}

void
Clients::del( Client *client ){
    IceUtil::Mutex::Lock lock( clients_mutex );
    std::remove( clients_list.begin(), clients_list.end(), client );
}

void
Clients::refresh_pick_listings(){
    IceUtil::ThreadPtr t = new Notify( clients_mutex, COMMAND_REFRESH_PICK_LISTING, std::string(), clients_list.begin(), clients_list.end(), 0, 0 );
    t->start();
    t->getThreadControl().detach();
}

void
Clients::picked_qty_changed( Client *client, Order *order, uint32_t itemid, uint16_t qty ){
    stringstream msg;
    uint32_t id=htonl(order->id);
    uint32_t item=htonl(itemid);
    uint16_t q=htons(qty);
    msg.write( (char*)&id, sizeof( order->id ) );
    msg.write( (char*)&item, sizeof( item ) );
    msg.write( (char*)&q,sizeof( q ) );
    msg.write( client->name().c_str(), client->name().size() );

    IceUtil::ThreadPtr t = new Notify( clients_mutex, COMMAND_SET_PICKED_QTY, msg.str(), clients_list.begin(), clients_list.end(), order, client );
    t->start();
    t->getThreadControl().detach();
}



Client::Client( uint16_t sock ) : 
	IceUtil::Thread(), 
	socket( sock ),
    order(0),
    listen_id(0)
{ }


bool
Client::dispatch( uint8_t cmd, const char *msg, int size ){

    if ( COMMAND_GET_SO_DETAILS == cmd ) {
         uint32_t sono=0;
         memcpy( &sono, msg, sizeof( sono ) );
         order=Orders::get( this, ntohl(sono) );
         if ( order ) {
       cout << "Get Info" << endl;
             order->transmit_info( this );
         }
    } else if ( order && COMMAND_SET_PICKED_QTY == cmd ){
       cout << "Set Picked Qty" << endl;
        uint32_t itemid;
        uint16_t oldqty, newqty;
        memcpy( &itemid, msg, sizeof( itemid ) );
        memcpy( &oldqty, msg+sizeof(itemid), sizeof( oldqty ) );
        memcpy( &newqty, msg+sizeof(itemid)+sizeof(oldqty), sizeof( newqty ) );
        order->set_picked_qty( this, ntohl(itemid), ntohs(oldqty), ntohs(newqty) );
    } else if ( COMMAND_SET_NAME == cmd ){
        devname.assign( msg, size );
        cout << "Set name to: " << devname << endl;
    } else if ( COMMAND_LIST_PICK_SOS == cmd ){
  cout << "Transmit Picking Listing: " << devname << endl;
        Orders::transmit_picking_listing( this );
    } else if ( COMMAND_SO_LISTEN ){
        memcpy( &listen_id, msg, sizeof( listen_id ) );
    }
    cout << "---------------" << endl;
    return true;
}

const std::string&
Client::name(){
    return devname;
}


bool
Client::send_cmd( uint8_t cmd, const char *msg, uint32_t len ){
    char buf[5];

    cout << "send cmd " << (int)cmd << " of size: " << len << " bytes" << endl
         << msg << endl;

    uint32_t nolen=htonl(len);
    memcpy( buf, &nolen, sizeof( len ) );
    buf[4]=cmd;

    cout << "sendcmd" << endl;
//     for ( int i=0; i<5; ++i ){
//         cout << (int)buf[i] << ' ';
//     }
//     cout << endl;

    if ( this->sendmsg( buf, 5 ) ){
        if ( len ){
            if ( ! this->sendmsg( msg, len ) ){
                return false;
            }
        }
    } else {
        return false;
    }
    return true;
}


uint32_t
Client::listening_to_order_id(){
    return listen_id;
}

bool
Client::sendmsg( const char *data, uint32_t len ) {
    uint32_t total = 0;        // how many bytes we've sent
    uint32_t bytesleft = len; // how many we have left to send
    int n=0;
//    int sz=htonl( len );

    cout << "SendMSG" << endl;
//     for ( int i=0; i<len; ++i ){
//         cout << (int)data[i] << ' ';
//     }
//    cout <<endl;

    while( total < len) {
        n = send(socket, data+total, bytesleft, 0);
        if (n == -1) { 
            break;
        }
        total += n;
        bytesleft -= n;
    }
    socket_mutex.unlock();
    len = total; // return number actually sent here
    return n==-1 ? false : true; // return -1 on failure, 0 on success
}

bool
Client::read_n_bytes( uint32_t sz, char *buffer ){
    uint32_t received=0;
    while ( received < sz ){
        if ( ( received+=recv( socket, buffer+received, sz-received, 0 ) ) <= 0 ){
            return false;
        }
    }
    return true;
}

void
Client::run(){
	std::cout << "Client running" << std::endl;
    char buffer[BUFFSIZE];


    Clients::add( this );
    while ( true ) {

        cout << "Looping" << endl;

        if ( read_n_bytes( 5, buffer ) ){

            uint32_t msglen;
            uint8_t cmd;
            memcpy( &msglen, buffer, sizeof( msglen ) );
            msglen=ntohl(msglen);
            cmd=buffer[4];

            cout << "read cmd " << (int)cmd << " sz=" << msglen << endl;
            if ( read_n_bytes( msglen,buffer ) ){
                dispatch( cmd, buffer, msglen );
            } else {
                break;
            }
        } else {
            break;
        }
    }
    Clients::del( this );
    cout << "Closing: " << devname << endl << "<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>" << endl;
    close(socket);
}


void
Client::error( const std::string &msg ){
    perror( msg.c_str() );
}
