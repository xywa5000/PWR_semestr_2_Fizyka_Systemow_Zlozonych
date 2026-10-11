# Glowny Makefile delegujacy do katalogu site_percolation

.PHONY: all clean distclean run run_quick help

all:
	$(MAKE) -C site_percolation all

run:
	$(MAKE) -C site_percolation run

run_quick:
	$(MAKE) -C site_percolation run_quick

clean:
	$(MAKE) -C site_percolation clean

distclean:
	$(MAKE) -C site_percolation distclean

help:
	$(MAKE) -C site_percolation help
