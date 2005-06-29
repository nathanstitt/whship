/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
* $Id: c-header.default,v 1.1 2004/01/17 02:18:35 nas Exp $ 
* Copyright (C) 2002 Nathan Stitt  
* See file COPYING for use and distribution permission.
*/


#ifndef _header_sql_h_
#define _header_sql_h_

#include <postgresql/libpq-fe.h>

class Sql;

class SqlHandle {
public:
    //! ctor
    SqlHandle();

    //! copy ctor
    SqlHandle( const handle &h );

    //! assignment operator
    SqlHandle& operator=(const SqlHandle& h);

    //! allow use as if was a pointer to
    //! the sql class
    PGconn* operator->() const;

    //! release the sql class,
    //! DO NOT call this and then attempt 
    //! further usage, as such use is,
    //! as they say <i>undefined</i>, meaning
    //! bad things will almost certainly happen.
    void release();

    //! test if our connection is still valid
    bool valid();

    //! dtor.  Releases connection back to connection pool, possibly disconnecting it, if
    //! there are more connections open than were set by PGconn *::initilize
    ~SqlHandle();
private:
    PGconn * handle;
    unsigned int *count_;
};

class SQL {

private:
    PGconn* static get();

    PGconn* static release();

};

#endif // _header_sql_h_
