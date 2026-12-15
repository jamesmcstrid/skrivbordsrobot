# Prov på datorn för firmware/lo. Kör i den här mappen:
#
#   make          modellen mot skissen, ritningen, klockan, sinnen, takten
#                 och kedjan (kräver g++ och node)
#   make ansikte  lutning och förskjutning av blicken utifrån, och
#                 blinkningar kring ett hopp (ingår i make)
#   make servo, make rorelse och make huvud: servona och huvudet, se längst
#                 ned (ingår i make)
#   make skydd, make intyg, make hemligt och make status: skyddet, nätet
#                 och statusringen, se längst ned (ingår i make)
#   make slackt   trippeltrycket som släcker och tänder Lo, se längst ned
#                 (ingår i make)
#   make bud, make dygn, make minne och make liv: bud utifrån, dygnet,
#                 minnet och kopplingen till beteendet, se längst ned
#                 (ingår i make, make bud kräver python3)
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

.PHONY: prov modell ritning ansikte klocka sinnen takt kedja manga bilder rent

prov: modell ritning ansikte klocka sinnen takt kedja

# Allt som behövs från src för kedjan: sensorn, sinnen, beteendet, ansiktet och huvudet.
KEDJA_SRC = $(SRC)/ansikte.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp $(SRC)/sinnen.cpp \
            $(SRC)/sensorlasning.cpp $(SRC)/uppfattning.cpp $(SRC)/huvud.cpp $(SRC)/servo.cpp $(SRC)/rorelse.cpp \
            $(SRC)/slackt.cpp $(SRC)/liv.cpp $(SRC)/bud.cpp $(SRC)/dygn.cpp $(SRC)/minne.cpp
KEDJA_H = $(SRC)/ansikte.h $(SRC)/beteende.h $(SRC)/koppling.h $(SRC)/sinnen.h \
          $(SRC)/sensorlasning.h $(SRC)/uppfattning.h $(SRC)/huvud.h $(SRC)/servo.h $(SRC)/rorelse.h \
          $(SRC)/slackt.h $(SRC)/liv.h $(SRC)/bud.h $(SRC)/dygn.h $(SRC)/minne.h varld.h

$(BYGG):
	mkdir -p $(BYGG)

$(BYGG)/modell-prov-double: modell-prov.cpp $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) -DBETEENDE_DOUBLE $(SRC)/beteende.cpp modell-prov.cpp -o $@

$(BYGG)/modell-prov-float: modell-prov.cpp $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/beteende.cpp modell-prov.cpp -o $@

$(BYGG)/ritning-prov: ritning-prov.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h $(SRC)/beteende.cpp $(SRC)/koppling.cpp | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp ritning-prov.cpp -o $@

$(BYGG)/ansikte-prov: ansikte-prov.cpp $(SRC)/ansikte.cpp $(SRC)/ansikte.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ansikte.cpp ansikte-prov.cpp -o $@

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

ansikte: $(BYGG)/ansikte-prov
	./$(BYGG)/ansikte-prov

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

# Skyddet och nätet, flyttade från firmware/skydd-test 2026-12-05, och
# statusringen med texten ovanpå ansiktet. Läggs till i make ovan.
#   make skydd    räknare, säkert läge och lagringen (make skydd-manga: 30 slumpfrön)
#   make intyg    när en ny version räknas som fungerande
#   make hemligt  verktyg/hemligt.py (kräver python3)
#   make status   ringens färgval, att texterna ryms och att bara ändrade rader ritas
.PHONY: skydd skydd-manga intyg hemligt status
prov: skydd intyg hemligt status

$(BYGG)/skydd-prov: skydd-prov.cpp $(SRC)/skydd.cpp $(SRC)/skydd.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/skydd.cpp skydd-prov.cpp -o $@

$(BYGG)/intyg-prov: intyg-prov.cpp $(SRC)/intyg.cpp $(SRC)/intyg.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/intyg.cpp intyg-prov.cpp -o $@

STATUS_SRC = $(SRC)/status.cpp $(SRC)/text.cpp $(SRC)/typsnitt.cpp $(SRC)/ansikte.cpp
$(BYGG)/status-prov: status-prov.cpp $(STATUS_SRC) $(SRC)/status.h $(SRC)/text.h $(SRC)/typsnitt.h $(SRC)/ansikte.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(STATUS_SRC) status-prov.cpp -o $@

skydd: $(BYGG)/skydd-prov
	./$(BYGG)/skydd-prov

skydd-manga: $(BYGG)/skydd-prov
	@fel=0; for f in $$(seq 1 30); do ./$(BYGG)/skydd-prov $$f 50000 > /dev/null || { echo "fel med frö $$f"; fel=1; }; done; \
	if [ $$fel = 0 ]; then echo "skydd: alla prov godkända med 30 olika slumpfrön."; else exit 1; fi

intyg: $(BYGG)/intyg-prov
	./$(BYGG)/intyg-prov

hemligt:
	python3 hemligt-prov.py "$(CXX)"

status: $(BYGG)/status-prov
	./$(BYGG)/status-prov

# Servona och huvudet: servo och rorelse flyttade från firmware/rorelse-test
# 2026-12-05, och kopplingen till beteendet (huvud). Läggs till i make ovan.
#   make servo    fart, acceleration, gränser, släppa och ta tillbaka
#   make rorelse  servo och rorelse mot blocket RORELSE i docs/beteende-skiss.html
#   make huvud    kopplingen: hållning, mjuk rörelse, servonRor, säkert läge, vält, gränser
# servo-prov.cpp, rorelse-prov.cpp och rorelse-prov.js är samma som i
# firmware/rorelse-test/test. -ffp-contract=off: kompilatorn får inte slå ihop
# gånger och plus till en operation, så att C++ med double räknar som
# JavaScript. Modulerna byggs också med -std=c++11, som där.
.PHONY: servo rorelse huvud
prov: servo rorelse huvud

RORELSE_FLAGS = -O2 -Wall -Wextra -ffp-contract=off -I../src
RORELSE_SRC = $(SRC)/servo.cpp $(SRC)/rorelse.cpp
RORELSE_H = $(SRC)/servo.h $(SRC)/rorelse.h

$(BYGG)/servo-prov-double: servo-prov.cpp $(SRC)/servo.cpp $(SRC)/servo.h | $(BYGG)
	$(CXX) -std=c++17 $(RORELSE_FLAGS) -DRORELSE_DOUBLE $(SRC)/servo.cpp servo-prov.cpp -o $@

$(BYGG)/servo-prov-float: servo-prov.cpp $(SRC)/servo.cpp $(SRC)/servo.h | $(BYGG)
	$(CXX) -std=c++11 $(RORELSE_FLAGS) $(SRC)/servo.cpp servo-prov.cpp -o $@

$(BYGG)/rorelse-prov-double: rorelse-prov.cpp $(RORELSE_SRC) $(RORELSE_H) | $(BYGG)
	$(CXX) -std=c++17 $(RORELSE_FLAGS) -DRORELSE_DOUBLE $(RORELSE_SRC) rorelse-prov.cpp -o $@

$(BYGG)/rorelse-prov-float: rorelse-prov.cpp $(RORELSE_SRC) $(RORELSE_H) | $(BYGG)
	$(CXX) -std=c++11 $(RORELSE_FLAGS) $(RORELSE_SRC) rorelse-prov.cpp -o $@

$(BYGG)/huvud-prov: huvud-prov.cpp $(KEDJA_SRC) $(KEDJA_H) | $(BYGG)
	$(CXX) $(CXXFLAGS) $(KEDJA_SRC) huvud-prov.cpp -o $@

servo: $(BYGG)/servo-prov-double $(BYGG)/servo-prov-float
	./$(BYGG)/servo-prov-double
	./$(BYGG)/servo-prov-float

rorelse: $(BYGG)/rorelse-prov-double $(BYGG)/rorelse-prov-float
	node rorelse-prov.js $(BYGG)/rorelse-prov-double $(BYGG)/rorelse-prov-float $(BYGG)

huvud: $(BYGG)/huvud-prov
	./$(BYGG)/huvud-prov

# Släckt läge (B39): trippeltrycket som släcker och tänder Lo. Läggs till i
# make ovan. Kedjan (make kedja) provar samma sak genom hela slingan.
#   make slackt   kända förlopp, tryck i slumpad takt och 400 000 slumpade
#                 prov mot en egen modell av reglerna
.PHONY: slackt
prov: slackt

$(BYGG)/slackt-prov: slackt-prov.cpp $(SRC)/slackt.cpp $(SRC)/slackt.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/slackt.cpp slackt-prov.cpp -o $@

slackt: $(BYGG)/slackt-prov
	./$(BYGG)/slackt-prov

# Livet (B40, B41): bud utifrån över Wi-Fi, dygnet, minnet och modulen liv
# som kopplar dem till beteendet. Läggs till i make ovan. Kedjan (make kedja)
# provar samma sak genom hela slingan.
#   make bud      tolkningen av datagram, dubbletter och spärren, och
#                 verktyg/bud.py mot samma tolkning (kräver python3)
#   make dygn     natten över dygnet, och när Lo vaknar till av sig själv
#   make minne    posten, reglerna mot modellen, tryggheten över tid och sparandet
#   make liv      buden, dygnet, scenerna och minnet genom liv, i hela dygn
.PHONY: bud dygn minne liv
prov: bud dygn minne liv

$(BYGG)/bud-prov: bud-prov.cpp $(SRC)/bud.cpp $(SRC)/bud.h $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/bud.cpp $(SRC)/beteende.cpp bud-prov.cpp -o $@

$(BYGG)/dygn-prov: dygn-prov.cpp $(SRC)/dygn.cpp $(SRC)/dygn.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/dygn.cpp dygn-prov.cpp -o $@

$(BYGG)/minne-prov: minne-prov.cpp $(SRC)/minne.cpp $(SRC)/minne.h $(SRC)/beteende.cpp $(SRC)/beteende.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/minne.cpp $(SRC)/beteende.cpp minne-prov.cpp -o $@

LIV_SRC = $(SRC)/liv.cpp $(SRC)/bud.cpp $(SRC)/dygn.cpp $(SRC)/minne.cpp $(SRC)/beteende.cpp $(SRC)/koppling.cpp \
          $(SRC)/ansikte.cpp $(SRC)/slackt.cpp
LIV_H = $(SRC)/liv.h $(SRC)/bud.h $(SRC)/dygn.h $(SRC)/minne.h $(SRC)/beteende.h $(SRC)/koppling.h $(SRC)/ansikte.h \
        $(SRC)/slackt.h
$(BYGG)/liv-prov: liv-prov.cpp $(LIV_SRC) $(LIV_H) | $(BYGG)
	$(CXX) $(CXXFLAGS) $(LIV_SRC) liv-prov.cpp -o $@

bud: $(BYGG)/bud-prov
	./$(BYGG)/bud-prov
	$(PYTHON) bud-prov.py $(BYGG)/bud-prov

dygn: $(BYGG)/dygn-prov
	./$(BYGG)/dygn-prov

minne: $(BYGG)/minne-prov
	./$(BYGG)/minne-prov

liv: $(BYGG)/liv-prov
	./$(BYGG)/liv-prov
