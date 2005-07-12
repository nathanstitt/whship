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
Clients::picked_qty_changed( Client *client, Order *order, uint32_t itemid, uint16_t qty ){
    char cmd=COMMAND_SET_PICKED_QTY;
    stringstream msg;
    uint32_t id=htonl(order->id);
    uint32_t item=htonl(itemid);
    uint16_t q=htons(qty);
    msg.write( (char*)&cmd,sizeof( cmd ) );
    msg.write( (char*)&id, sizeof( order->id ) );
    msg.write( (char*)&item, sizeof( item ) );
    msg.write( (char*)&q,sizeof( q ) );
    msg.write( client->name().c_str(), client->name().size() );

    IceUtil::ThreadPtr t = new Notify( clients_mutex, msg.str(), clients_list.begin(), clients_list.end(), order, client );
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
Client::dispatch( const char *msg, int size ){
    std::cout << "Dispatching on msg: "
              << &(msg[1])
              << endl
              << "Size: " << size << endl
              << "Command byte="
              << (int)msg[0]
              << endl;
    int command=msg[0];
    ++msg;
    if ( COMMAND_GET_SO_DETAILS == command ) {
         uint32_t sono=0;
         memcpy( &sono, msg, sizeof( sono ) );
         order=Orders::get( this, ntohl(sono) );
         if ( order ) {
       cout << "Get Info" << endl;
             order->transmit_info( this );
         }
    } else if ( order && COMMAND_SET_PICKED_QTY == command ){
        uint32_t itemid;
        uint16_t oldqty, newqty;
        memcpy( &itemid, msg, sizeof( itemid ) );
        memcpy( &oldqty, msg+sizeof(itemid), sizeof( oldqty ) );
        memcpy( &newqty, msg+sizeof(itemid)+sizeof(oldqty), sizeof( newqty ) );
        order->set_picked_qty( this, ntohl(itemid), ntohs(oldqty), ntohs(newqty) );
    } else if ( COMMAND_SET_NAME == command ){
        devname.assign( msg, size );
        cout << "Set name to: " << devname << endl;
    } else if ( COMMAND_LIST_PICK_SOS == command ){
        Orders::transmit_listing( this );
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
Client::sendmsg( const char *data, uint32_t len ) {
    return this->sendmsg( data, &len );
}

bool
Client::sendmsg( const char *data, uint32_t *len ) {
    uint32_t total = 0;        // how many bytes we've sent
    uint32_t bytesleft = *len; // how many we have left to send
    int n=0;
    int sz=htonl( *len );
//     cout << "sendmsg of size: " << *len << " bytes" << endl
//          << data << endl;
    socket_mutex.lock();
    send( socket, &sz, sizeof(int), 0 );
    while( total < *len) {
        n = send(socket, data+total, bytesleft, 0);
        if (n == -1) { 
            break;
        }
        total += n;
        bytesleft -= n;
    }
    socket_mutex.unlock();
    *len = total; // return number actually sent here
    return n==-1 ? false : true; // return -1 on failure, 0 on success
}

void
Client::run(){
	std::cout << "Client running" << std::endl;
    char buffer[BUFFSIZE];
    std::string msg;
    int received = 1;
    Clients::add( this );
    while ( received > 0 ) {
        /* Receive message */
        received = recv( socket, &buffer, BUFFSIZE, 0 );
        if ( received > 0 ) {
            std::cout << "Recieved: " << received << " bytes" << endl;
            for ( int i=0; i < received; ++i ){
                cout << (int)buffer[i] << ' ';
            }
            cout << endl;
            uint32_t size=0;
            int32_t pos=0;
            while ( pos < received ){
                memcpy( &size, &(buffer[pos]), sizeof( size ) );
                size=ntohl(size);
                dispatch( &(buffer[pos+sizeof( size )]), size );
                pos+=sizeof(size)+size+1;

            }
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
