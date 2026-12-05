# Prov på datorn för mikrofontestet. Kör i den här mappen:
#
#   make          bygger och kör alla prov (kräver g++ eller clang++ med C++17)
#   make niva     bara ljudnivån
#   make bild     bara skärmbilden
#   make bilder   skriver skärmbilder som PNG i bygg/ och översikten i
#                 bilder/oversikt.png (kräver också python3)
#   make rent     tar bort bygg/
#
# Byggs med kontroller för minnesfel och odefinierat beteende. Går de inte
# att använda på datorn: make SANERING=

CXX ?= g++
SANERING ?= -fsanitize=address,undefined -fno-sanitize-recover=all
CXXFLAGS = -std=c++17 -O2 -g -Wall -Wextra -Wshadow -Wpedantic -Werror $(SANERING) -I../src
PYTHON ?= python3
UT = bygg
SRC = ../src

# AddressSanitizer i g++ 12 kan fastna på nyare Linuxkärnor, beroende på var
# minnet hamnar. setarch -R stänger av adresslumpningen för proven. Samma
# lösning som i firmware/text-test/test/Makefile.
KOR := $(shell setarch -R true 2>/dev/null && echo 'setarch -R')

.PHONY: prov niva bild bilder rent

prov: niva bild

$(UT):
	mkdir -p $(UT)

$(UT)/niva-prov: niva-prov.cpp $(SRC)/ljudniva.cpp $(SRC)/ljudniva.h | $(UT)
	$(CXX) $(CXXFLAGS) -o $@ niva-prov.cpp $(SRC)/ljudniva.cpp

$(UT)/bild-prov: bild-prov.cpp $(SRC)/visare.cpp $(SRC)/visare.h $(SRC)/ljudniva.cpp $(SRC)/ljudniva.h | $(UT)
	$(CXX) $(CXXFLAGS) -o $@ bild-prov.cpp $(SRC)/visare.cpp $(SRC)/ljudniva.cpp

niva: $(UT)/niva-prov
	$(KOR) ./$(UT)/niva-prov

bild: $(UT)/bild-prov
	$(KOR) ./$(UT)/bild-prov

bilder: $(UT)/bild-prov
	$(KOR) ./$(UT)/bild-prov $(UT)
	$(PYTHON) ppm-till-png.py $(UT)
	mkdir -p bilder
	cp $(UT)/oversikt.png bilder/oversikt.png

rent:
	rm -rf $(UT)
