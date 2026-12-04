# Prov på datorn för firmware/lo. Kör i den här mappen:
#
#   make          modellen mot skissen, ritningen och klockan (kräver g++ och node)
#   make bilder   bilder av ansiktet till test/bilder/ (kräver också Pillow)
#   make rent     tar bort build/
#
# PYTHON pekar på en python med Pillow: make bilder PYTHON=python3

CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I../src
PYTHON ?= python3
BYGG = build
SRC = ../src

.PHONY: prov modell ritning klocka bilder rent

prov: modell ritning klocka

$(BYGG):
	mkdir -p $(BYGG)

$(BYGG)/modell-prov-double: modell-prov.cpp $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) -DBETEENDE_DOUBLE $(SRC)/beteende.cpp modell-prov.cpp -o $@

$(BYGG)/modell-prov-float: modell-prov.cpp $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/beteende.cpp modell-prov.cpp -o $@

$(BYGG)/ritning-prov: ritning-prov.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h $(SRC)/beteende.cpp $(SRC)/koppling.cpp | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp ritning-prov.cpp -o $@

$(BYGG)/klocka-prov: klocka-prov.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h $(SRC)/beteende.cpp $(SRC)/koppling.cpp | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp klocka-prov.cpp -o $@

$(BYGG)/bilder: bilder.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp bilder.cpp -o $@

modell: $(BYGG)/modell-prov-double $(BYGG)/modell-prov-float
	node modell-prov.js $(BYGG)/modell-prov-double $(BYGG)/modell-prov-float $(BYGG)

ritning: $(BYGG)/ritning-prov
	./$(BYGG)/ritning-prov 30000

klocka: $(BYGG)/klocka-prov
	./$(BYGG)/klocka-prov

bilder: $(BYGG)/bilder
	mkdir -p $(BYGG)/ppm
	./$(BYGG)/bilder $(BYGG)/ppm
	$(PYTHON) bilder.py $(BYGG)/ppm bilder

rent:
	rm -rf $(BYGG)
