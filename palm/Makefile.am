inventory_prc_SOURCES = inventory.c

bin_PROGRAMS = inventory.prc
noinst_HEADERS = inventory.rc


CC = m68k-palmos-gcc
AS = m68k-palmos-as
CFLAGS = -Wall -O2

all: inventory.prc

inventory.prc: inventory.o  utils.o tFRM03e8.bin
	m68k-palmos-gcc -Wall -O2 inventory.o utils.o $(top_srcdir)/palm/libScanMgr.a -o inventory
	m68k-palmos-obj-res inventory
	build-prc inventory.prc "Inventory" LSdb *.inventory.grc *.bin

# generate the resources
tFRM03e8.bin: inventory.rc inventory.h icon.bmp
	pilrc -I $(top_srcdir)/palm $(top_srcdir)/palm/inventory.rc

# compile the C code
.c.o: list.h listrc.h
	m68k-palmos-gcc -Wall -O2 -c $*.c

# nuke the non-source files (and emacs backups)
clean: release
	rm *.prc 

release:
	-rm *.bin *.grc *.o inventory


