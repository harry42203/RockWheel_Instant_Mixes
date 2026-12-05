# Host tests of Instant Mix: the converter (tools/instant_mix.py) and the
# firmware's reading of its file (apps/instant_mix_file.c), versions 1 and 2
# (make_v2.py makes one as Music Sync does).
#     make -C tests/instant_mix check
ROOT := $(abspath ../..)
BUILD := build
CC ?= cc
# HAVE_MULTIVOLUME as on the iPod Video, whose library names its songs
# "/<HDD0>/..."
CFLAGS := -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined \
          -DHAVE_MULTIVOLUME -Istub -I$(ROOT)/apps -include stub/covers_table.h

check: $(BUILD)/test_mixfile
	python3 -I make_fixture.py $(BUILD)/fixture --songs 60 > /dev/null
	python3 -I $(ROOT)/tools/instant_mix.py --db $(BUILD)/fixture/harmonie.db \
	    --ipod $(BUILD)/fixture/ipod --neighbours 10 > /dev/null
	python3 -I check_file.py $(BUILD)/fixture/ipod/.rockbox/instant_mix.dat
	python3 -I make_v2.py $(BUILD)/fixture/ipod/.rockbox/instant_mix.dat \
	    $(BUILD)/fixture/instant_mix_v2.dat
	cd $(BUILD) && ./test_mixfile fixture/ipod/.rockbox/instant_mix.dat \
	    fixture/instant_mix_v2.dat

$(BUILD)/test_mixfile: test_mixfile.c $(ROOT)/apps/instant_mix_file.c \
                       $(ROOT)/apps/instant_mix_file.h stub/stubs.c \
                       $(wildcard stub/*.h)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_mixfile.c $(ROOT)/apps/instant_mix_file.c \
	    stub/stubs.c -lz

clean:
	rm -rf $(BUILD)

.PHONY: check clean
