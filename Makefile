CFLAGS ?= -O2
# foo2zjs is downloaded at build time, pinned to one commit and verified.
FOO2ZJS_COMMIT = 3bab462024694eb292d9f6a9ea8db97c9db9a342
FOO2ZJS_URL = https://raw.githubusercontent.com/OpenPrinting/foo2zjs/$(FOO2ZJS_COMMIT)
FOO2ZJS_FILES = foo2qpdl.c qpdl.h jbig.c jbig.h jbig_ar.c jbig_ar.h
D = deps/foo2zjs-$(FOO2ZJS_COMMIT)

all: rastertoclp365 clpwifi

$(D)/.verified: foo2zjs.sha256
	rm -rf $(D) && mkdir -p $(D)
	for f in $(FOO2ZJS_FILES); do \
	  curl -fsSL --proto '=https' --retry 3 --max-time 60 -o $(D)/$$f $(FOO2ZJS_URL)/$$f || exit 1; \
	done
	cd $(D) && shasum -a 256 -c "$(CURDIR)/foo2zjs.sha256"
	touch $@

foo2qpdl.o: $(D)/.verified
	$(CC) $(CFLAGS) -w -Dmain=foo2qpdl_main -c $(D)/foo2qpdl.c -o $@

rastertoclp365: rastertoclp365.c foo2qpdl.o
	$(CC) $(CFLAGS) -Wno-deprecated-declarations -I$(D) rastertoclp365.c foo2qpdl.o $(D)/jbig.c $(D)/jbig_ar.c -lcups -lcupsimage -o $@

clpwifi: clpwifi.c
	$(CC) $(CFLAGS) clpwifi.c -framework IOKit -framework CoreFoundation -o $@

clean:
	rm -f rastertoclp365 clpwifi *.o

distclean: clean
	rm -rf deps

.PHONY: all clean distclean
