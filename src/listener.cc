/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/



#include "listener.h"
#include "client.h"
#include "whship.h"

#include <arpa/inet.h>


#define MAXPENDING 5    /* Max connection requests */
#define BUFFSIZE 32

Listener::Listener( uint16_t portv ) : 
	IceUtil::Thread(),
	port( portv )
{ }

void
Listener::stop(){
	std::cout << "STop called" << std::endl;
}

void
Listener::run() {

	std::cout << "Kicked Off new thread" << std::endl;

	int serversock, clientsock;

	struct sockaddr_in echoserver, echoclient;

	/* Create the TCP socket */
	if ((serversock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0) {
	    error("Failed to create socket");
	}
	int yes=1;
	if (setsockopt(serversock,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(int)) == -1) {
	    error("setsockopt");
	} 


	/* Construct the server sockaddr_in structure */
	memset(&echoserver, 0, sizeof(echoserver));       /* Clear struct */
	echoserver.sin_family = AF_INET;                  /* Internet/IP */
	echoserver.sin_addr.s_addr = htonl(INADDR_ANY);   /* Incoming addr */
	echoserver.sin_port = port;       /* server port */
	
	/* Bind the server socket */
	if (bind(serversock, (struct sockaddr *) &echoserver,
		 sizeof(echoserver)) < 0) {
		error("Failed to bind the server socket");
	}
	/* Listen on the server socket */
	if ( listen(serversock, MAXPENDING) < 0) {
		error("Failed to listen on server socket");
	}

 	/* Run until cancelled */
 	while ( true ) {

		std::cout << "Listening" << std::endl;

		unsigned int clientlen = sizeof(echoclient);
		/* Wait for client connection */
		if ( ( clientsock = accept(serversock, (struct sockaddr *) &echoclient,
			    &clientlen)) < 0) {
			error("Failed to accept client connection");
		}
		fprintf(stdout, "Client connected: %s\n",
			inet_ntoa(echoclient.sin_addr));

		IceUtil::ThreadPtr client = new Client( clientsock );
		client->start();
		clients.push_back( client );

  	}

	std::cout << "Stoped Listening" << std::endl;

 	for ( clients_t::iterator client=clients.begin(); clients.end() != client; ++client ){
 		(*client)->getThreadControl().join();
 	}
	close(serversock);
}



void
Listener::error( const std::string &msg ){
    perror( msg.c_str() );
}
