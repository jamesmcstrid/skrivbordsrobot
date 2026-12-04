#!/bin/sh
# Kör alla prov för lätena på datorn. Kräver g++ och node.
# Användning, från vilken mapp som helst: sh firmware/ljud-test/test/kor-prov.sh
# WAV-filerna hamnar i test/ut/wav/ och checkas inte in.
set -e
cd "$(dirname "$0")"
mkdir -p ut/cpp ut/wav
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  -I../src prov.cpp ../src/laten.cpp -o ut/prov
./ut/prov ut
node jamfor.js ../../../docs/laten-skiss.html ut
echo "Allt gick igenom. Lyssna på WAV-filerna i $(pwd)/ut/wav/"
