// dygn: Los dygnsrytm (B41).
//
// Två saker räknas ur klockslaget:
//
// 1. Hur mycket natt det är, 0 till 1. Värdet går till beteendet
//    (beteende::sattNatt): på natten sjunker piggheten fortare, så att Lo
//    somnar om snart efter att den har väckts.
//
// 2. När Lo vaknar till av sig själv. Utan klocka sover Lo tills något händer.
//    Med klocka vaknar Lo till en stund då och då på dagen, mer sällan på
//    kvällen och aldrig på natten. När natten är slut vaknar Lo en första
//    gång inom morgonInom sekunder. Väckningen är händelsen VAKNA i beteendet.
//    På natten rör sig alltså huvudet bara om någon rör vid Lo.
//
// Klockan kommer från nätet (dygn-kort.cpp). Är den inte ställd är det alltid
// dag och Lo vaknar aldrig till av sig själv: då är allt som före B41.
//
// Ingen Arduino-kod: rytmen provas på datorn (test/dygn-prov.cpp).
#pragma once

#include <stdint.h>

namespace dygn {

struct Installningar {
  float nattFran = 23.0f;            // GISSAT. Klockslag i timmar: härifrån är det full natt
  float nattTill = 6.5f;             // GISSAT. Klockslag: härifrån går natten över
  float skymning = 1.0f;             // GISSAT. Timmar före nattFran då natten kommer
  float gryning = 0.5f;              // GISSAT. Timmar efter nattTill då natten går
  float nattGrans = 0.5f;            // över så mycket natt vaknar Lo inte till av sig själv
  float kvallFran = 19.0f;           // GISSAT. Klockslag: härifrån vaknar Lo till mer sällan
  float dagMellan = 30.0f * 60.0f;   // GISSAT. Sekunder i medel innan en sovande Lo vaknar till, på dagen
  float kvallMellan = 60.0f * 60.0f; // GISSAT. Samma på kvällen
  float mellanMin = 5.0f * 60.0f;    // aldrig kortare än så
  float mellanMaxGanger = 3.0f;      // och aldrig längre än så många gånger medlet
  float morgonInom = 10.0f * 60.0f;  // GISSAT. Sekunder efter nattens slut som Lo vaknar första gången, som längst
};

// Hur mycket natt det är vid klockslaget timme (0 till 24), 0 till 1.
float natt(const Installningar &s, float timme);

class Rytm {
 public:
  explicit Rytm(const Installningar &s = Installningar());

  // Börjar om. fro styr slumpen i väckningarna.
  void start(uint32_t fro);

  // En bild. dt är sekunder sedan förra bilden. sekunder är klockan: sekunder
  // sedan midnatt i lokal tid, eller negativt när klockan inte är ställd.
  // sover är beteendets tillstand().sover. Svarar true i den bild Lo ska
  // vakna till av sig själv.
  bool bild(float dt, float sekunder, bool sover);

  float natt() const { return natt_; }           // 0 till 1. 0 när klockan inte är ställd
  bool klockanGar() const { return kand_; }      // klockan var ställd i senaste bilden
  float kvar() const { return kvar_; }           // sekunder tills Lo vaknar till, negativt när ingen väckning väntar
  bool morgon() const { return morgon_; }        // den senaste väckningen var den första efter natten
  const Installningar &installningar() const { return s_; }

 private:
  float slump();   // 0 till 1, aldrig 0

  Installningar s_;
  uint32_t fro_ = 0x2545F491u;
  float natt_ = 0.0f;
  bool kand_ = false;
  bool varNatt_ = false;   // det var natt (över nattGrans) i förra bilden
  bool vantarMorgon_ = false;   // väckningen som väntar är den första efter natten
  bool morgon_ = false;
  float kvar_ = -1.0f;
};

}  // namespace dygn
