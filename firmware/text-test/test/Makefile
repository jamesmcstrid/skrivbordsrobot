# Prov på datorn för textritningen. Kör i den här mappen:
#
#   make          bygger och kör alla prov och skriver bilderna i bilder/
#   make snabb    färre varv och inga bilder
#   make rent     tar bort det byggda programmet
#
# Byggs med kontroller för minnesfel (AddressSanitizer och UBSan). Finns zlib
# blir bilderna komprimerade, annars blir de stora men giltiga.

CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -g -Wall -Wextra -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all
KALLOR = prov.cpp ../src/text.cpp ../src/typsnitt.cpp ../src/skarmar.cpp ../src/ansikte.cpp
ZLIB := $(shell echo 'int main(){return 0;}' | $(CXX) -x c++ -include zlib.h - -lz -o /dev/null 2>/dev/null && echo ja)

# AddressSanitizer i g++ 12 kan fastna i en slinga (AddressSanitizer:DEADLYSIGNAL)
# på nyare Linuxkärnor, beroende på var minnet hamnar. Det är verktyget, inte
# koden. setarch -R stänger av adresslumpningen för provet, så att det inte händer.
KOR := $(shell setarch -R true 2>/dev/null && echo 'setarch -R')

ifeq ($(ZLIB),ja)
  CXXFLAGS += -DMED_ZLIB
  LIBS = -lz
endif

.PHONY: alla snabb rent

alla: prov
	mkdir -p bilder
	$(KOR) ./prov

snabb: prov
	$(KOR) ./prov snabb

prov: $(KALLOR) ../src/*.h
	$(CXX) $(CXXFLAGS) -o $@ $(KALLOR) $(LIBS)

rent:
	rm -f prov
