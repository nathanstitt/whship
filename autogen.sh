#!/bin/sh

# Run aclocal ...
aclocal

# Run autoconf...
autoconf

# Run automake ...
automake --add-missing
