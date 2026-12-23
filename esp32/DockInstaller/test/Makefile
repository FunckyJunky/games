# The dock's sync on a PC, with a folder as the FunKey's card and a made-up error.blue (test/web):
#   make            builds ./docktest (AddressSanitizer + UBSan; needs OpenSSL for SHA-256)
#   make web        a test error.blue: 4 apps and an error.dos 3.9 in 4 parts (needs ../../../public and an edition file)
#   WEBROOT=web ./docktest CARD [apps] [fw] [news]
# Knobs: FAIL_ONCE=<part of an address> (one damaged download), CUT_AT=<bytes> (the network goes away),
#        STOP_AT=<checks> (the FunKey is unplugged), FREE_MB=<n> (the card's room), QUIET=1.
CJSON = $(IDF_PATH)/components/json/cJSON
docktest: ../main/sync.c net_host.c host_main.c
	gcc -O1 -g -Wall -Wno-deprecated-declarations -Wno-format-truncation -Wno-restrict -fsanitize=address,undefined \
	    -I../main -I$(CJSON) ../main/sync.c net_host.c host_main.c $(CJSON)/cJSON.c -lcrypto -o $@
web:
	python3 mkweb.py web
.PHONY: web
