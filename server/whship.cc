/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
* $Id: c-insert.c,v 1.4 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#include "whship.h"
#include "listener.h"
#include "command_listener.h"
#include "tmplsql/tmplsql.h"

#include <netinet/in.h>

 
bool
WHShip::start(int argc, char * argv[]) {

	std::cout << "Hello world" << std::endl;
	
	tmplsql::rdms::connection_string cs;
	cs.dbname="allmed";
	tmplsql::rdms::initialize( cs, 1 );

	if (argc != 2) {
	    fprintf(stderr, "USAGE: whship <port>\n");
	    return false;
	}

	listener = new Listener( htons( atoi( argv[1] ) ) );
	listener->start();

	clistener = new CommandListener( htons( atoi( argv[1] )+1 ) );
	clistener->start();

	return true;
}






