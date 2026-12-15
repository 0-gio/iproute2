.PHONY: all install clean Config

INSTALL=install
INSTALL_STRIP=install -s --strip-program=$(CROSS_COMPILE)strip

all clean:
	$(MAKE) -f Makefile.iproute $@

install install-strip: all
	$(INSTALL) -m 0755 -d $(DESTDIR)/sbin
	$(INSTALL_STRIP) -t $(DESTDIR)/sbin tc/tc ip/ip

real-clean: clean
maintainer-clean: clean

