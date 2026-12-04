# Prov av sinnen på datorn. Kör: make
# Bygger också spela-upp, som läser en inspelad logg (används av verktyg/las-logg.py).

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
UT ?= bygg

all: prov
	./$(UT)/prov

# Samma prov med 50 olika brus.
manga: $(UT)/prov
	@fel=0; for f in $$(seq 1 50); do ./$(UT)/prov $$f > /dev/null || { echo "fel med brus $$f"; fel=1; }; done; \
	if [ $$fel = 0 ]; then echo "Alla prov godkända med 50 olika brus."; else exit 1; fi

prov: $(UT)/prov
spela-upp: $(UT)/spela-upp

$(UT)/prov: prov.cpp ../src/sinnen.cpp ../src/sinnen.h
	mkdir -p $(UT)
	$(CXX) $(CXXFLAGS) -o $@ prov.cpp ../src/sinnen.cpp

$(UT)/spela-upp: spela-upp.cpp ../src/sinnen.cpp ../src/sinnen.h
	mkdir -p $(UT)
	$(CXX) $(CXXFLAGS) -o $@ spela-upp.cpp ../src/sinnen.cpp

clean:
	rm -rf $(UT)

.PHONY: all manga prov spela-upp clean
