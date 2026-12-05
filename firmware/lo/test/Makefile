# Prov på datorn för firmware/lo. Kör i den här mappen:
#
#   make          modellen mot skissen, ritningen, klockan, sinnen, takten
#                 och kedjan (kräver g++ och node)
#   make manga    sinnen med 50 olika brus och kedjan med 10
#   make bilder   bilder av ansiktet till test/bilder/ (kräver också Pillow)
#   make rent     tar bort build/
#
# PYTHON pekar på en python med Pillow: make bilder PYTHON=python3

CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I../src
PYTHON ?= python3
BYGG = build
SRC = ../src

.PHONY: prov modell ritning klocka sinnen takt kedja manga bilder rent

prov: modell ritning klocka sinnen takt kedja

# Allt som behövs från src för kedjan: sensorn, sinnen, beteendet och ansiktet.
KEDJA_SRC = $(SRC)/ansikte.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp $(SRC)/sinnen.cpp \
            $(SRC)/sensorlasning.cpp $(SRC)/uppfattning.cpp
KEDJA_H = $(SRC)/ansikte.h $(SRC)/beteende.h $(SRC)/koppling.h $(SRC)/sinnen.h \
          $(SRC)/sensorlasning.h $(SRC)/uppfattning.h varld.h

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

$(BYGG)/sinnen-prov: sinnen-prov.cpp $(SRC)/sinnen.cpp $(SRC)/sinnen.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/sinnen.cpp sinnen-prov.cpp -o $@

$(BYGG)/takt-prov: takt-prov.cpp $(KEDJA_SRC) $(KEDJA_H) | $(BYGG)
	$(CXX) $(CXXFLAGS) $(KEDJA_SRC) takt-prov.cpp -o $@

$(BYGG)/kedja-prov: kedja-prov.cpp $(KEDJA_SRC) $(KEDJA_H) | $(BYGG)
	$(CXX) $(CXXFLAGS) $(KEDJA_SRC) kedja-prov.cpp -o $@

$(BYGG)/bilder: bilder.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp bilder.cpp -o $@

modell: $(BYGG)/modell-prov-double $(BYGG)/modell-prov-float
	node modell-prov.js $(BYGG)/modell-prov-double $(BYGG)/modell-prov-float $(BYGG)

ritning: $(BYGG)/ritning-prov
	./$(BYGG)/ritning-prov 30000

klocka: $(BYGG)/klocka-prov
	./$(BYGG)/klocka-prov

sinnen: $(BYGG)/sinnen-prov
	./$(BYGG)/sinnen-prov

takt: $(BYGG)/takt-prov
	./$(BYGG)/takt-prov

kedja: $(BYGG)/kedja-prov
	./$(BYGG)/kedja-prov

manga: $(BYGG)/sinnen-prov $(BYGG)/kedja-prov
	@fel=0; for f in $$(seq 1 50); do ./$(BYGG)/sinnen-prov $$f > /dev/null || { echo "sinnen föll med brus $$f"; fel=1; }; done; \
	for f in $$(seq 1 10); do ./$(BYGG)/kedja-prov $$f > /dev/null || { echo "kedjan föll med grund $$f"; fel=1; }; done; \
	if [ $$fel = 0 ]; then echo "Sinnen godkänt med 50 olika brus och kedjan med 10 grunder."; else exit 1; fi

bilder: $(BYGG)/bilder
	mkdir -p $(BYGG)/ppm
	./$(BYGG)/bilder $(BYGG)/ppm
	$(PYTHON) bilder.py $(BYGG)/ppm bilder

rent:
	rm -rf $(BYGG)
