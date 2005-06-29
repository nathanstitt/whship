/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/




#include "util.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <iostream>
using namespace std;

int
Util::sendmsg( int s, const char *buf, int *len) {
    int total = 0;        // how many bytes we've sent
    int bytesleft = *len; // how many we have left to send
    int n=0;

    int sz=htonl( *len );

    cout << "sendmsg of size: " << *len << " bytes" << endl
	 << buf << endl;

    send( s, &sz, sizeof(int), 0 );

    while(total < *len) {
	n = send(s, buf+total, bytesleft, 0);
	if (n == -1) { break; }
	total += n;
	bytesleft -= n;
    }

    *len = total; // return number actually sent here
    
    return n==-1?-1:0; // return -1 on failure, 0 on success
} 
