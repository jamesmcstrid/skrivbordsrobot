# Prov på datorn för firmware/skydd-test. Kör i den här mappen:
#
#   make          alla prov: skydd, intyg, ringen och verktyg/hemligt.py
#   make skydd    bara skydd, och så vidare
#   make manga    skydd med 30 olika slumpfrön
#   make rent     tar bort build/
#
# Kräver g++ (eller clang++) med C++17, och python3 för hemligt.

CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
BYGG = build
SRC = ../src

.PHONY: prov skydd intyg ring hemligt manga rent

prov: skydd intyg ring hemligt

$(BYGG):
	mkdir -p $(BYGG)

$(BYGG)/skydd-prov: skydd-prov.cpp $(SRC)/skydd.cpp $(SRC)/skydd.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/skydd.cpp skydd-prov.cpp -o $@

$(BYGG)/intyg-prov: intyg-prov.cpp $(SRC)/intyg.cpp $(SRC)/intyg.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/intyg.cpp intyg-prov.cpp -o $@

$(BYGG)/ring-prov: ring-prov.cpp $(SRC)/ring.cpp $(SRC)/ring.h | $(BYGG)
	$(CXX) $(CXXFLAGS) $(SRC)/ring.cpp ring-prov.cpp -o $@

skydd: $(BYGG)/skydd-prov
	./$(BYGG)/skydd-prov

intyg: $(BYGG)/intyg-prov
	./$(BYGG)/intyg-prov

ring: $(BYGG)/ring-prov
	./$(BYGG)/ring-prov

# Bygger ett litet C++-program med huvudet som skriptet skriver.
hemligt:
	python3 hemligt-prov.py "$(CXX)"

# Samma prov med 30 olika slumpfrön.
manga: $(BYGG)/skydd-prov
	@fel=0; for f in $$(seq 1 30); do ./$(BYGG)/skydd-prov $$f 50000 > /dev/null || { echo "fel med frö $$f"; fel=1; }; done; \
	if [ $$fel = 0 ]; then echo "skydd: alla prov godkända med 30 olika slumpfrön."; else exit 1; fi

rent:
	rm -rf $(BYGG)
