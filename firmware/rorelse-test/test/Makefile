# Prov på datorn för firmware/rorelse-test. Kör i den här mappen:
#
#   make          alla prov (kräver g++ och node)
#   make servo    modulen servo: fart, acceleration, gränser, släppa och ta tillbaka
#   make rorelse  modulerna mot blocket RORELSE i docs/beteende-skiss.html
#   make bank     bänkprogrammets kommandon, utan kort
#   make lim      main.cpp och limfilen mot påhittade Arduino-filer (inte en riktig kompilering)
#   make rent     tar bort bygg/
#
# -ffp-contract=off: kompilatorn får inte slå ihop gånger och plus till en
# operation. Då räknar C++ med double på samma sätt som JavaScript.
# Modulerna byggs också med -std=c++11, som Arduino-kärna 2.x använder.

CXX ?= g++
CXXFLAGS = -O2 -Wall -Wextra -ffp-contract=off -I../src
BYGG = bygg
SRC = ../src
MODULER = $(SRC)/servo.cpp $(SRC)/rorelse.cpp
HUVUDEN = $(SRC)/servo.h $(SRC)/rorelse.h

.PHONY: prov servo rorelse bank lim rent

prov: servo rorelse bank lim

$(BYGG):
	mkdir -p $(BYGG)

$(BYGG)/servo-prov-double: servo-prov.cpp $(SRC)/servo.cpp $(SRC)/servo.h | $(BYGG)
	$(CXX) -std=c++17 $(CXXFLAGS) -DRORELSE_DOUBLE $(SRC)/servo.cpp servo-prov.cpp -o $@

$(BYGG)/servo-prov-float: servo-prov.cpp $(SRC)/servo.cpp $(SRC)/servo.h | $(BYGG)
	$(CXX) -std=c++11 $(CXXFLAGS) $(SRC)/servo.cpp servo-prov.cpp -o $@

$(BYGG)/rorelse-prov-double: rorelse-prov.cpp $(MODULER) $(HUVUDEN) | $(BYGG)
	$(CXX) -std=c++17 $(CXXFLAGS) -DRORELSE_DOUBLE $(MODULER) rorelse-prov.cpp -o $@

$(BYGG)/rorelse-prov-float: rorelse-prov.cpp $(MODULER) $(HUVUDEN) | $(BYGG)
	$(CXX) -std=c++11 $(CXXFLAGS) $(MODULER) rorelse-prov.cpp -o $@

$(BYGG)/bank-prov: bank-prov.cpp $(SRC)/bank.cpp $(SRC)/bank.h $(MODULER) $(HUVUDEN) | $(BYGG)
	$(CXX) -std=c++11 $(CXXFLAGS) $(MODULER) $(SRC)/bank.cpp bank-prov.cpp -o $@

$(BYGG)/lim-prov: lim-prov.cpp $(SRC)/main.cpp $(SRC)/lim-esp32servo.cpp $(SRC)/lim-esp32servo.h $(SRC)/bank.cpp $(SRC)/bank.h \
		$(MODULER) $(HUVUDEN) pahitt/Arduino.h pahitt/ESP32Servo.h | $(BYGG)
	$(CXX) -std=gnu++11 $(CXXFLAGS) -Ipahitt $(MODULER) $(SRC)/bank.cpp $(SRC)/lim-esp32servo.cpp $(SRC)/main.cpp lim-prov.cpp -o $@

servo: $(BYGG)/servo-prov-double $(BYGG)/servo-prov-float
	./$(BYGG)/servo-prov-double
	./$(BYGG)/servo-prov-float

rorelse: $(BYGG)/rorelse-prov-double $(BYGG)/rorelse-prov-float
	node rorelse-prov.js $(BYGG)/rorelse-prov-double $(BYGG)/rorelse-prov-float $(BYGG)

bank: $(BYGG)/bank-prov
	./$(BYGG)/bank-prov

lim: $(BYGG)/lim-prov
	./$(BYGG)/lim-prov

rent:
	rm -rf $(BYGG)
