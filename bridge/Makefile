BROBJ = bridge.o fdb.o monitor.o link.o mdb.o vlan.o

include ../Config

all: bridge

bridge: $(BROBJ) $(LIBNETLINK) 

install install-strip: all
	$(INSTALL_S) -m 0755 bridge $(DESTDIR)$(SBINDIR)

clean:
	rm -f $(BROBJ) bridge

