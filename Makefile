SHELL = /bin/bash
.SHELLFLAGS = -e -o pipefail -c
.DELETE_ON_ERROR:
CXX = g++
STD = -std=c++20 -O3 -ffast-math -fno-math-errno -pipe
ifeq ($(shell uname -s),Darwin)
  CXX = c++
  ARCH ?=
  OMP ?=
  CXXWARN ?= -Wno-c++11-narrowing
else
  ARCH ?= -march=native
  OMP ?= -fopenmp
  CXXWARN ?= -Wno-narrowing
endif
OPT = $(STD) $(CXXWARN) $(ARCH) $(OMP)
export OPENBLAS_NUM_THREADS = 1
PY ?= python3
HEADERS = $(wildcard src/*.hpp)
CLOUDS = $(addprefix bake/cumulus_,$(addsuffix .vol,0 1 2 3 4 5 6 7 8))

.PHONY: all prepare volume textures music preview proof shots film share check print album
all: whale bakeclouds

whale: src/main.cpp $(HEADERS)
	$(CXX) $(OPT) $< -o $@
bakeclouds: src/bake.cpp src/base.hpp src/vapor.hpp
	$(CXX) $(OPT) $< -o $@
poster: src/poster.cpp $(HEADERS)
	$(CXX) $(OPT) $< -o $@

prepare: all textures volume
textures:
	$(PY) tools/textures.py
volume: $(CLOUDS)
bake/cumulus_%.vol: bakeclouds
	mkdir -p bake
	./bakeclouds $*
	@test "$$(wc -c < $@)" -eq 44957696

music:
	$(PY) score/orbit.py
	$(PY) score/aerophone.py
	$(PY) score/master.py

proof: prepare
	./whale proof.ppm 1280 710 711 4 2 .68 1
	ffmpeg -nostdin -loglevel error -y -i proof.ppm -frames:v 1 proof.png

preview: prepare music
	./whale - 768 0 1200 1 0 .46 1 2 8 | ffmpeg -nostdin -y -loglevel warning -framerate 30 -f image2pipe -c:v ppm -i - -i audio/master.wav -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1' -c:v libx264 -preset veryfast -crf 15 -color_primaries bt709 -colorspace bt709 -color_trc bt709 -c:a aac -b:a 256k -movflags +faststart preview.mp4

shots: prepare
	bash tools/film.sh
film: shots music
	bash tools/assemble.sh
share:
	WHALE_COMPACT=1 bash tools/assemble.sh Whalebound-Share.mp4
check:
	$(PY) tools/inspect_master.py Whalebound.mp4

print: Whalebound-Poster.png
Whalebound-Poster.png: poster $(CLOUDS) $(wildcard art/*.png) tools/print.sh | textures
	bash tools/print.sh $@

album: print music
	bash tools/album.sh

