/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_listner_h_
#define _header_listner_h_

#include <IceUtil/Thread.h>
#include <list>

class Listener : public IceUtil::Thread {
public:
	Listener( uint16_t port );
	virtual void run();
	void stop();
private:
	typedef std::list<IceUtil::ThreadPtr> clients_t;

	static void Die( const std::string &msg );
	void error( const std::string &msg );

 	uint16_t port;
	clients_t clients; 
};

#endif // _header_listner_h_
