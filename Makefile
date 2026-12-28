CFLAGS ?= -O2
F = third_party/foo2zjs
all: rastertoclp365 clpwifi
foo2qpdl.o: $(F)/foo2qpdl.c $(F)/qpdl.h $(F)/jbig.h
	$(CC) $(CFLAGS) -w -Dmain=foo2qpdl_main -c $< -o $@
rastertoclp365: rastertoclp365.c foo2qpdl.o $(F)/jbig.c $(F)/jbig_ar.c
	$(CC) $(CFLAGS) -Wno-deprecated-declarations -I$(F) $^ -lcups -lcupsimage -o $@
clpwifi: clpwifi.c
	$(CC) $(CFLAGS) $< -framework IOKit -framework CoreFoundation -o $@
clean:
	rm -f rastertoclp365 clpwifi *.o
.PHONY: all clean
