/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#include "client.h"
#include "whship.h"
#include "order.h"

#include <arpa/inet.h>

#define BUFFSIZE 150

using namespace std;


Clients::Clients() :
    IceUtil::Monitor<IceUtil::Mutex>(),
    iterator_count(0)
{

}

void
Clients::add( Client * client ){
    IceUtil::Monitor<IceUtil::Mutex>::Lock lock(*this);
    clients.push_back( client );
}















Client::Client( uint16_t sock ) : 
	IceUtil::Thread(), 
	socket( sock ),
    order(0)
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
    if ( COMMAND_NEWSO == command ) {
         uint32_t sono=0;
         memcpy( &sono, msg, sizeof( sono ) );
         order=Orders::get( this, ntohl(sono) );
         order->transmit_info( this );
    } else if ( COMMAND_SET_PICKED_QTY == command ){
        uint32_t itemid;
        uint16_t oldqty, newqty;
        memcpy( &itemid, msg, sizeof( itemid ) );
        memcpy( &oldqty, msg+sizeof(itemid), sizeof( oldqty ) );
        memcpy( &newqty, msg+sizeof(itemid)+sizeof(oldqty), sizeof( newqty ) );
        order->set_picked_qty( this, ntohl(itemid), ntohs(oldqty), ntohs(newqty) );
    } else if ( COMMAND_SET_NAME == command ){
        devname=msg;
    }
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

    cout << "sendmsg of size: " << *len << " bytes" << endl
	 << data << endl;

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

                memcpy( &size, buffer, sizeof( size ) );
                size=ntohl(size);
                dispatch( buffer+sizeof(size)+pos, size );

                pos+=sizeof(size)+size;
            }
        }
    }

    // FIXME deregister self here?

    cout << "Closing: " << endl;
    close(socket);
}

void
Client::error( const std::string &msg ){
    perror( msg.c_str() );
}
