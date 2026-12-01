
// Generated from /Users/tom/projects/rcc/grammar/rccasm/RccAsm.g4 by ANTLR 4.13.2


#include "RccAsmLexer.h"


using namespace antlr4;



using namespace antlr4;

namespace {

struct RccAsmLexerStaticData final {
  RccAsmLexerStaticData(std::vector<std::string> ruleNames,
                          std::vector<std::string> channelNames,
                          std::vector<std::string> modeNames,
                          std::vector<std::string> literalNames,
                          std::vector<std::string> symbolicNames)
      : ruleNames(std::move(ruleNames)), channelNames(std::move(channelNames)),
        modeNames(std::move(modeNames)), literalNames(std::move(literalNames)),
        symbolicNames(std::move(symbolicNames)),
        vocabulary(this->literalNames, this->symbolicNames) {}

  RccAsmLexerStaticData(const RccAsmLexerStaticData&) = delete;
  RccAsmLexerStaticData(RccAsmLexerStaticData&&) = delete;
  RccAsmLexerStaticData& operator=(const RccAsmLexerStaticData&) = delete;
  RccAsmLexerStaticData& operator=(RccAsmLexerStaticData&&) = delete;

  std::vector<antlr4::dfa::DFA> decisionToDFA;
  antlr4::atn::PredictionContextCache sharedContextCache;
  const std::vector<std::string> ruleNames;
  const std::vector<std::string> channelNames;
  const std::vector<std::string> modeNames;
  const std::vector<std::string> literalNames;
  const std::vector<std::string> symbolicNames;
  const antlr4::dfa::Vocabulary vocabulary;
  antlr4::atn::SerializedATNView serializedATN;
  std::unique_ptr<antlr4::atn::ATN> atn;
};

::antlr4::internal::OnceFlag rccasmlexerLexerOnceFlag;
#if ANTLR4_USE_THREAD_LOCAL_CACHE
static thread_local
#endif
std::unique_ptr<RccAsmLexerStaticData> rccasmlexerLexerStaticData = nullptr;

void rccasmlexerLexerInitialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  if (rccasmlexerLexerStaticData != nullptr) {
    return;
  }
#else
  assert(rccasmlexerLexerStaticData == nullptr);
#endif
  auto staticData = std::make_unique<RccAsmLexerStaticData>(
    std::vector<std::string>{
      "T__0", "IDENT", "NUMBER", "COLON", "EQUALS", "COMMA", "PLUS", "MINUS", 
      "LBRACKET", "RBRACKET", "LPAREN", "RPAREN", "STAR", "BANG", "PARALLEL", 
      "COMMENT", "NEWLINE", "WS"
    },
    std::vector<std::string>{
      "DEFAULT_TOKEN_CHANNEL", "HIDDEN"
    },
    std::vector<std::string>{
      "DEFAULT_MODE"
    },
    std::vector<std::string>{
      "", "'times'", "", "", "':'", "'='", "','", "'+'", "'-'", "'['", "']'", 
      "'('", "')'", "'*'", "'!'", "'||'"
    },
    std::vector<std::string>{
      "", "", "IDENT", "NUMBER", "COLON", "EQUALS", "COMMA", "PLUS", "MINUS", 
      "LBRACKET", "RBRACKET", "LPAREN", "RPAREN", "STAR", "BANG", "PARALLEL", 
      "COMMENT", "NEWLINE", "WS"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,0,18,130,6,-1,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,
  	6,2,7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,
  	7,14,2,15,7,15,2,16,7,16,2,17,7,17,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,1,5,
  	1,46,8,1,10,1,12,1,49,9,1,1,1,1,1,4,1,53,8,1,11,1,12,1,54,3,1,57,8,1,
  	1,1,1,1,3,1,61,8,1,1,1,1,1,3,1,65,8,1,1,1,3,1,68,8,1,1,2,1,2,1,2,1,2,
  	4,2,74,8,2,11,2,12,2,75,1,2,4,2,79,8,2,11,2,12,2,80,3,2,83,8,2,1,3,1,
  	3,1,4,1,4,1,5,1,5,1,6,1,6,1,7,1,7,1,8,1,8,1,9,1,9,1,10,1,10,1,11,1,11,
  	1,12,1,12,1,13,1,13,1,14,1,14,1,14,1,15,1,15,5,15,112,8,15,10,15,12,15,
  	115,9,15,1,15,1,15,1,16,3,16,120,8,16,1,16,1,16,1,17,4,17,125,8,17,11,
  	17,12,17,126,1,17,1,17,0,0,18,1,1,3,2,5,3,7,4,9,5,11,6,13,7,15,8,17,9,
  	19,10,21,11,23,12,25,13,27,14,29,15,31,16,33,17,35,18,1,0,8,5,0,36,37,
  	46,46,65,90,95,95,97,122,6,0,36,36,46,46,48,57,65,90,95,95,97,122,2,0,
  	65,90,97,122,2,0,43,43,45,45,3,0,48,57,65,70,97,102,1,0,48,57,2,0,10,
  	10,13,13,2,0,9,9,32,32,142,0,1,1,0,0,0,0,3,1,0,0,0,0,5,1,0,0,0,0,7,1,
  	0,0,0,0,9,1,0,0,0,0,11,1,0,0,0,0,13,1,0,0,0,0,15,1,0,0,0,0,17,1,0,0,0,
  	0,19,1,0,0,0,0,21,1,0,0,0,0,23,1,0,0,0,0,25,1,0,0,0,0,27,1,0,0,0,0,29,
  	1,0,0,0,0,31,1,0,0,0,0,33,1,0,0,0,0,35,1,0,0,0,1,37,1,0,0,0,3,43,1,0,
  	0,0,5,82,1,0,0,0,7,84,1,0,0,0,9,86,1,0,0,0,11,88,1,0,0,0,13,90,1,0,0,
  	0,15,92,1,0,0,0,17,94,1,0,0,0,19,96,1,0,0,0,21,98,1,0,0,0,23,100,1,0,
  	0,0,25,102,1,0,0,0,27,104,1,0,0,0,29,106,1,0,0,0,31,109,1,0,0,0,33,119,
  	1,0,0,0,35,124,1,0,0,0,37,38,5,116,0,0,38,39,5,105,0,0,39,40,5,109,0,
  	0,40,41,5,101,0,0,41,42,5,115,0,0,42,2,1,0,0,0,43,47,7,0,0,0,44,46,7,
  	1,0,0,45,44,1,0,0,0,46,49,1,0,0,0,47,45,1,0,0,0,47,48,1,0,0,0,48,56,1,
  	0,0,0,49,47,1,0,0,0,50,52,5,47,0,0,51,53,7,2,0,0,52,51,1,0,0,0,53,54,
  	1,0,0,0,54,52,1,0,0,0,54,55,1,0,0,0,55,57,1,0,0,0,56,50,1,0,0,0,56,57,
  	1,0,0,0,57,64,1,0,0,0,58,60,5,42,0,0,59,61,7,3,0,0,60,59,1,0,0,0,60,61,
  	1,0,0,0,61,65,1,0,0,0,62,63,5,43,0,0,63,65,5,42,0,0,64,58,1,0,0,0,64,
  	62,1,0,0,0,64,65,1,0,0,0,65,67,1,0,0,0,66,68,5,39,0,0,67,66,1,0,0,0,67,
  	68,1,0,0,0,68,4,1,0,0,0,69,70,5,48,0,0,70,71,5,120,0,0,71,73,1,0,0,0,
  	72,74,7,4,0,0,73,72,1,0,0,0,74,75,1,0,0,0,75,73,1,0,0,0,75,76,1,0,0,0,
  	76,83,1,0,0,0,77,79,7,5,0,0,78,77,1,0,0,0,79,80,1,0,0,0,80,78,1,0,0,0,
  	80,81,1,0,0,0,81,83,1,0,0,0,82,69,1,0,0,0,82,78,1,0,0,0,83,6,1,0,0,0,
  	84,85,5,58,0,0,85,8,1,0,0,0,86,87,5,61,0,0,87,10,1,0,0,0,88,89,5,44,0,
  	0,89,12,1,0,0,0,90,91,5,43,0,0,91,14,1,0,0,0,92,93,5,45,0,0,93,16,1,0,
  	0,0,94,95,5,91,0,0,95,18,1,0,0,0,96,97,5,93,0,0,97,20,1,0,0,0,98,99,5,
  	40,0,0,99,22,1,0,0,0,100,101,5,41,0,0,101,24,1,0,0,0,102,103,5,42,0,0,
  	103,26,1,0,0,0,104,105,5,33,0,0,105,28,1,0,0,0,106,107,5,124,0,0,107,
  	108,5,124,0,0,108,30,1,0,0,0,109,113,5,59,0,0,110,112,8,6,0,0,111,110,
  	1,0,0,0,112,115,1,0,0,0,113,111,1,0,0,0,113,114,1,0,0,0,114,116,1,0,0,
  	0,115,113,1,0,0,0,116,117,6,15,0,0,117,32,1,0,0,0,118,120,5,13,0,0,119,
  	118,1,0,0,0,119,120,1,0,0,0,120,121,1,0,0,0,121,122,5,10,0,0,122,34,1,
  	0,0,0,123,125,7,7,0,0,124,123,1,0,0,0,125,126,1,0,0,0,126,124,1,0,0,0,
  	126,127,1,0,0,0,127,128,1,0,0,0,128,129,6,17,0,0,129,36,1,0,0,0,13,0,
  	47,54,56,60,64,67,75,80,82,113,119,126,1,6,0,0
  };
  staticData->serializedATN = antlr4::atn::SerializedATNView(serializedATNSegment, sizeof(serializedATNSegment) / sizeof(serializedATNSegment[0]));

  antlr4::atn::ATNDeserializer deserializer;
  staticData->atn = deserializer.deserialize(staticData->serializedATN);

  const size_t count = staticData->atn->getNumberOfDecisions();
  staticData->decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) { 
    staticData->decisionToDFA.emplace_back(staticData->atn->getDecisionState(i), i);
  }
  rccasmlexerLexerStaticData = std::move(staticData);
}

}

RccAsmLexer::RccAsmLexer(CharStream *input) : Lexer(input) {
  RccAsmLexer::initialize();
  _interpreter = new atn::LexerATNSimulator(this, *rccasmlexerLexerStaticData->atn, rccasmlexerLexerStaticData->decisionToDFA, rccasmlexerLexerStaticData->sharedContextCache);
}

RccAsmLexer::~RccAsmLexer() {
  delete _interpreter;
}

std::string RccAsmLexer::getGrammarFileName() const {
  return "RccAsm.g4";
}

const std::vector<std::string>& RccAsmLexer::getRuleNames() const {
  return rccasmlexerLexerStaticData->ruleNames;
}

const std::vector<std::string>& RccAsmLexer::getChannelNames() const {
  return rccasmlexerLexerStaticData->channelNames;
}

const std::vector<std::string>& RccAsmLexer::getModeNames() const {
  return rccasmlexerLexerStaticData->modeNames;
}

const dfa::Vocabulary& RccAsmLexer::getVocabulary() const {
  return rccasmlexerLexerStaticData->vocabulary;
}

antlr4::atn::SerializedATNView RccAsmLexer::getSerializedATN() const {
  return rccasmlexerLexerStaticData->serializedATN;
}

const atn::ATN& RccAsmLexer::getATN() const {
  return *rccasmlexerLexerStaticData->atn;
}




void RccAsmLexer::initialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  rccasmlexerLexerInitialize();
#else
  ::antlr4::internal::call_once(rccasmlexerLexerOnceFlag, rccasmlexerLexerInitialize);
#endif
}
