whship_prc_SOURCES = whship.c utils.c so_listing.c network.c picking.c

bin_PROGRAMS = whship.prc

noinst_HEADERS = whship.rc


CC = m68k-palmos-gcc
AS = m68k-palmos-as
CFLAGS = -Wall -O2

all: whship.prc

whship.prc: whship.o  utils.o network.o tFRM0514.bin so_listing.o picking.o
	m68k-palmos-gcc -Wall -O2 whship.o utils.o so_listing.o network.o picking.o $(top_srcdir)/palm/libScanMgr.a -o whship
	m68k-palmos-obj-res whship
	build-prc whship.prc "Whship" LSdb *.whship.grc *.bin

# generate the resources
tFRM0514.bin: whship.rc pilot.h icon.bmp pick.bmp
	pilrc -I $(top_srcdir)/palm $(top_srcdir)/palm/whship.rc

# compile the C code
.c.o:
	m68k-palmos-gcc -Wall -O2 -c $*.c

# nuke the non-source files (and emacs backups)
clean: release
	rm *.prc 

release:
	-rm *.bin *.grc *.o whship


