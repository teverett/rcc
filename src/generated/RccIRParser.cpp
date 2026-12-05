
// Generated from /Users/tom/projects/rcc/grammar/rccir/RccIRParser.g4 by ANTLR 4.13.2


#include "RccIRParserVisitor.h"

#include "RccIRParser.h"


using namespace antlrcpp;

using namespace antlr4;

namespace {

struct RccIRParserStaticData final {
  RccIRParserStaticData(std::vector<std::string> ruleNames,
                        std::vector<std::string> literalNames,
                        std::vector<std::string> symbolicNames)
      : ruleNames(std::move(ruleNames)), literalNames(std::move(literalNames)),
        symbolicNames(std::move(symbolicNames)),
        vocabulary(this->literalNames, this->symbolicNames) {}

  RccIRParserStaticData(const RccIRParserStaticData&) = delete;
  RccIRParserStaticData(RccIRParserStaticData&&) = delete;
  RccIRParserStaticData& operator=(const RccIRParserStaticData&) = delete;
  RccIRParserStaticData& operator=(RccIRParserStaticData&&) = delete;

  std::vector<antlr4::dfa::DFA> decisionToDFA;
  antlr4::atn::PredictionContextCache sharedContextCache;
  const std::vector<std::string> ruleNames;
  const std::vector<std::string> literalNames;
  const std::vector<std::string> symbolicNames;
  const antlr4::dfa::Vocabulary vocabulary;
  antlr4::atn::SerializedATNView serializedATN;
  std::unique_ptr<antlr4::atn::ATN> atn;
};

::antlr4::internal::OnceFlag rccirparserParserOnceFlag;
#if ANTLR4_USE_THREAD_LOCAL_CACHE
static thread_local
#endif
std::unique_ptr<RccIRParserStaticData> rccirparserParserStaticData = nullptr;

void rccirparserParserInitialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  if (rccirparserParserStaticData != nullptr) {
    return;
  }
#else
  assert(rccirparserParserStaticData == nullptr);
#endif
  auto staticData = std::make_unique<RccIRParserStaticData>(
    std::vector<std::string>{
      "program", "typeSpec", "globalDecl", "initList", "initElem", "funcDecl", 
      "typeSpecOrVoid", "paramList", "param", "block", "stmt", "ref", "compoundOp", 
      "expr", "argList", "binOp"
    },
    std::vector<std::string>{
      "", "'; --- globals ---'", "'; --- functions ---'", "'int'", "'char'", 
      "'short'", "'long'", "'float'", "'double'", "'unsigned'", "'void'", 
      "'struct'", "'union'", "'local'", "'if'", "'else'", "'while'", "'return'", 
      "'break'", "'continue'", "'goto'", "'post'", "'oldval'", "'('", "')'", 
      "'['", "']'", "'{'", "", "';'", "','", "'='", "'#'", "'*'", "'&'", 
      "'-'", "'!'", "'~'", "'/'", "'%'", "'+'", "'<<'", "'>>'", "'<='", 
      "'>='", "'<'", "'>'", "'=='", "'!='", "'^'", "'|'", "'&&'", "'||'", 
      "'+='", "'-='", "'*='", "'/='", "'%='", "'&='", "'^='", "'|='", "'<<='", 
      "'>>='", "'\\u003F'", "':'"
    },
    std::vector<std::string>{
      "", "GLOBALS_HEADER", "FUNCTIONS_HEADER", "INT_KW", "CHAR_KW", "SHORT_KW", 
      "LONG_KW", "FLOAT_KW", "DOUBLE_KW", "UNSIGNED_KW", "VOID_KW", "STRUCT_KW", 
      "UNION_KW", "LOCAL_KW", "IF_KW", "ELSE_KW", "WHILE_KW", "RETURN_KW", 
      "BREAK_KW", "CONTINUE_KW", "GOTO_KW", "POST_KW", "OLDVAL_KW", "LPAREN", 
      "RPAREN", "LBRACK", "RBRACK", "LBRACE", "RBRACE", "SEMI", "COMMA", 
      "ASSIGN", "HASH", "STAR", "AMP", "MINUS", "BANG", "TILDE", "SLASH", 
      "PERCENT", "PLUS", "SHL", "SHR", "LE", "GE", "LT", "GT", "EQ", "NE", 
      "CARET", "PIPE", "ANDAND", "OROR", "PLUSEQ", "MINUSEQ", "STAREQ", 
      "SLASHEQ", "PERCENTEQ", "AMPEQ", "CARETEQ", "PIPEEQ", "SHLEQ", "SHREQ", 
      "QUESTION", "COLON", "IDENT", "NUMBER", "FLOAT_NUMBER", "WS", "ASM_BEGIN", 
      "ASM_TEXT", "ASM_END"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,1,71,333,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,1,0,1,0,5,0,35,8,0,10,0,12,0,38,9,0,1,0,1,0,5,0,42,8,0,10,
  	0,12,0,45,9,0,1,0,1,0,1,1,3,1,50,8,1,1,1,1,1,3,1,54,8,1,1,1,1,1,3,1,58,
  	8,1,1,1,1,1,3,1,62,8,1,1,1,1,1,1,1,3,1,67,8,1,1,1,1,1,1,1,1,1,1,1,1,1,
  	1,1,3,1,76,8,1,1,1,5,1,79,8,1,10,1,12,1,82,9,1,1,1,1,1,4,1,86,8,1,11,
  	1,12,1,87,3,1,90,8,1,1,2,1,2,1,2,1,2,1,2,1,2,1,2,3,2,99,8,2,1,2,1,2,3,
  	2,103,8,2,3,2,105,8,2,1,2,1,2,1,3,1,3,1,3,1,3,5,3,113,8,3,10,3,12,3,116,
  	9,3,3,3,118,8,3,1,3,1,3,1,4,1,4,1,4,3,4,125,8,4,1,5,1,5,1,5,1,5,3,5,131,
  	8,5,1,5,1,5,1,5,1,6,1,6,3,6,138,8,6,1,7,1,7,1,7,5,7,143,8,7,10,7,12,7,
  	146,9,7,1,8,1,8,1,8,1,9,1,9,5,9,153,8,9,10,9,12,9,156,9,9,1,9,1,9,1,10,
  	1,10,1,10,1,10,1,10,1,10,1,10,1,10,3,10,168,8,10,1,10,1,10,1,10,1,10,
  	1,10,1,10,1,10,3,10,177,8,10,1,10,1,10,3,10,181,8,10,1,10,1,10,1,10,1,
  	10,1,10,1,10,1,10,1,10,1,10,1,10,1,10,1,10,1,10,3,10,196,8,10,1,10,1,
  	10,3,10,200,8,10,3,10,202,8,10,1,10,1,10,1,10,1,10,1,10,1,10,1,10,1,10,
  	1,10,1,10,1,10,1,10,1,10,1,10,3,10,218,8,10,1,11,1,11,1,11,1,11,1,12,
  	1,12,1,13,1,13,1,13,3,13,229,8,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,
  	1,13,3,13,239,8,13,1,13,1,13,1,13,1,13,1,13,3,13,246,8,13,1,13,1,13,1,
  	13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,3,13,261,8,13,1,
  	13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,3,13,273,8,13,1,13,1,
  	13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,
  	13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,3,
  	13,304,8,13,1,13,1,13,1,13,1,13,1,13,1,13,1,13,3,13,313,8,13,1,13,1,13,
  	1,13,1,13,1,13,1,13,3,13,321,8,13,1,14,1,14,1,14,5,14,326,8,14,10,14,
  	12,14,329,9,14,1,15,1,15,1,15,0,0,16,0,2,4,6,8,10,12,14,16,18,20,22,24,
  	26,28,30,0,4,1,0,66,67,1,0,53,62,1,0,34,37,2,0,33,35,38,52,385,0,32,1,
  	0,0,0,2,89,1,0,0,0,4,91,1,0,0,0,6,108,1,0,0,0,8,124,1,0,0,0,10,126,1,
  	0,0,0,12,137,1,0,0,0,14,139,1,0,0,0,16,147,1,0,0,0,18,150,1,0,0,0,20,
  	217,1,0,0,0,22,219,1,0,0,0,24,223,1,0,0,0,26,320,1,0,0,0,28,322,1,0,0,
  	0,30,330,1,0,0,0,32,36,5,1,0,0,33,35,3,4,2,0,34,33,1,0,0,0,35,38,1,0,
  	0,0,36,34,1,0,0,0,36,37,1,0,0,0,37,39,1,0,0,0,38,36,1,0,0,0,39,43,5,2,
  	0,0,40,42,3,10,5,0,41,40,1,0,0,0,42,45,1,0,0,0,43,41,1,0,0,0,43,44,1,
  	0,0,0,44,46,1,0,0,0,45,43,1,0,0,0,46,47,5,0,0,1,47,1,1,0,0,0,48,50,5,
  	9,0,0,49,48,1,0,0,0,49,50,1,0,0,0,50,51,1,0,0,0,51,76,5,4,0,0,52,54,5,
  	9,0,0,53,52,1,0,0,0,53,54,1,0,0,0,54,55,1,0,0,0,55,76,5,5,0,0,56,58,5,
  	9,0,0,57,56,1,0,0,0,57,58,1,0,0,0,58,59,1,0,0,0,59,76,5,3,0,0,60,62,5,
  	9,0,0,61,60,1,0,0,0,61,62,1,0,0,0,62,63,1,0,0,0,63,64,5,6,0,0,64,76,5,
  	6,0,0,65,67,5,9,0,0,66,65,1,0,0,0,66,67,1,0,0,0,67,68,1,0,0,0,68,76,5,
  	6,0,0,69,76,5,7,0,0,70,76,5,8,0,0,71,72,5,11,0,0,72,76,5,65,0,0,73,74,
  	5,12,0,0,74,76,5,65,0,0,75,49,1,0,0,0,75,53,1,0,0,0,75,57,1,0,0,0,75,
  	61,1,0,0,0,75,66,1,0,0,0,75,69,1,0,0,0,75,70,1,0,0,0,75,71,1,0,0,0,75,
  	73,1,0,0,0,76,80,1,0,0,0,77,79,5,33,0,0,78,77,1,0,0,0,79,82,1,0,0,0,80,
  	78,1,0,0,0,80,81,1,0,0,0,81,90,1,0,0,0,82,80,1,0,0,0,83,85,5,10,0,0,84,
  	86,5,33,0,0,85,84,1,0,0,0,86,87,1,0,0,0,87,85,1,0,0,0,87,88,1,0,0,0,88,
  	90,1,0,0,0,89,75,1,0,0,0,89,83,1,0,0,0,90,3,1,0,0,0,91,92,3,2,1,0,92,
  	104,3,22,11,0,93,94,5,25,0,0,94,95,5,66,0,0,95,98,5,26,0,0,96,97,5,31,
  	0,0,97,99,3,6,3,0,98,96,1,0,0,0,98,99,1,0,0,0,99,105,1,0,0,0,100,101,
  	5,31,0,0,101,103,7,0,0,0,102,100,1,0,0,0,102,103,1,0,0,0,103,105,1,0,
  	0,0,104,93,1,0,0,0,104,102,1,0,0,0,105,106,1,0,0,0,106,107,5,29,0,0,107,
  	5,1,0,0,0,108,117,5,27,0,0,109,114,3,8,4,0,110,111,5,30,0,0,111,113,3,
  	8,4,0,112,110,1,0,0,0,113,116,1,0,0,0,114,112,1,0,0,0,114,115,1,0,0,0,
  	115,118,1,0,0,0,116,114,1,0,0,0,117,109,1,0,0,0,117,118,1,0,0,0,118,119,
  	1,0,0,0,119,120,5,28,0,0,120,7,1,0,0,0,121,125,5,66,0,0,122,125,5,67,
  	0,0,123,125,3,22,11,0,124,121,1,0,0,0,124,122,1,0,0,0,124,123,1,0,0,0,
  	125,9,1,0,0,0,126,127,3,12,6,0,127,128,3,22,11,0,128,130,5,23,0,0,129,
  	131,3,14,7,0,130,129,1,0,0,0,130,131,1,0,0,0,131,132,1,0,0,0,132,133,
  	5,24,0,0,133,134,3,18,9,0,134,11,1,0,0,0,135,138,3,2,1,0,136,138,5,10,
  	0,0,137,135,1,0,0,0,137,136,1,0,0,0,138,13,1,0,0,0,139,144,3,16,8,0,140,
  	141,5,30,0,0,141,143,3,16,8,0,142,140,1,0,0,0,143,146,1,0,0,0,144,142,
  	1,0,0,0,144,145,1,0,0,0,145,15,1,0,0,0,146,144,1,0,0,0,147,148,3,2,1,
  	0,148,149,3,22,11,0,149,17,1,0,0,0,150,154,5,27,0,0,151,153,3,20,10,0,
  	152,151,1,0,0,0,153,156,1,0,0,0,154,152,1,0,0,0,154,155,1,0,0,0,155,157,
  	1,0,0,0,156,154,1,0,0,0,157,158,5,28,0,0,158,19,1,0,0,0,159,218,3,18,
  	9,0,160,161,5,14,0,0,161,162,5,23,0,0,162,163,3,26,13,0,163,164,5,24,
  	0,0,164,167,3,20,10,0,165,166,5,15,0,0,166,168,3,20,10,0,167,165,1,0,
  	0,0,167,168,1,0,0,0,168,218,1,0,0,0,169,170,5,16,0,0,170,171,5,23,0,0,
  	171,172,3,26,13,0,172,173,5,24,0,0,173,176,3,20,10,0,174,175,5,21,0,0,
  	175,177,3,20,10,0,176,174,1,0,0,0,176,177,1,0,0,0,177,218,1,0,0,0,178,
  	180,5,17,0,0,179,181,3,26,13,0,180,179,1,0,0,0,180,181,1,0,0,0,181,182,
  	1,0,0,0,182,218,5,29,0,0,183,184,5,18,0,0,184,218,5,29,0,0,185,186,5,
  	19,0,0,186,218,5,29,0,0,187,188,5,13,0,0,188,189,3,2,1,0,189,201,3,22,
  	11,0,190,191,5,25,0,0,191,192,5,66,0,0,192,195,5,26,0,0,193,194,5,31,
  	0,0,194,196,3,6,3,0,195,193,1,0,0,0,195,196,1,0,0,0,196,202,1,0,0,0,197,
  	198,5,31,0,0,198,200,3,26,13,0,199,197,1,0,0,0,199,200,1,0,0,0,200,202,
  	1,0,0,0,201,190,1,0,0,0,201,199,1,0,0,0,202,203,1,0,0,0,203,204,5,29,
  	0,0,204,218,1,0,0,0,205,206,5,69,0,0,206,207,5,70,0,0,207,218,5,71,0,
  	0,208,218,5,29,0,0,209,210,5,65,0,0,210,218,5,64,0,0,211,212,5,20,0,0,
  	212,213,5,65,0,0,213,218,5,29,0,0,214,215,3,26,13,0,215,216,5,29,0,0,
  	216,218,1,0,0,0,217,159,1,0,0,0,217,160,1,0,0,0,217,169,1,0,0,0,217,178,
  	1,0,0,0,217,183,1,0,0,0,217,185,1,0,0,0,217,187,1,0,0,0,217,205,1,0,0,
  	0,217,208,1,0,0,0,217,209,1,0,0,0,217,211,1,0,0,0,217,214,1,0,0,0,218,
  	21,1,0,0,0,219,220,5,65,0,0,220,221,5,32,0,0,221,222,5,66,0,0,222,23,
  	1,0,0,0,223,224,7,1,0,0,224,25,1,0,0,0,225,321,5,66,0,0,226,321,5,67,
  	0,0,227,229,5,22,0,0,228,227,1,0,0,0,228,229,1,0,0,0,229,230,1,0,0,0,
  	230,231,3,22,11,0,231,232,5,25,0,0,232,233,3,26,13,0,233,234,5,26,0,0,
  	234,235,3,24,12,0,235,236,3,26,13,0,236,321,1,0,0,0,237,239,5,22,0,0,
  	238,237,1,0,0,0,238,239,1,0,0,0,239,240,1,0,0,0,240,241,3,22,11,0,241,
  	242,3,24,12,0,242,243,3,26,13,0,243,321,1,0,0,0,244,246,5,22,0,0,245,
  	244,1,0,0,0,245,246,1,0,0,0,246,247,1,0,0,0,247,248,5,33,0,0,248,249,
  	5,23,0,0,249,250,3,26,13,0,250,251,5,24,0,0,251,252,3,24,12,0,252,253,
  	3,26,13,0,253,321,1,0,0,0,254,255,3,22,11,0,255,256,5,25,0,0,256,257,
  	3,26,13,0,257,260,5,26,0,0,258,259,5,31,0,0,259,261,3,26,13,0,260,258,
  	1,0,0,0,260,261,1,0,0,0,261,321,1,0,0,0,262,263,3,22,11,0,263,264,5,31,
  	0,0,264,265,3,26,13,0,265,321,1,0,0,0,266,267,5,33,0,0,267,268,5,23,0,
  	0,268,269,3,26,13,0,269,272,5,24,0,0,270,271,5,31,0,0,271,273,3,26,13,
  	0,272,270,1,0,0,0,272,273,1,0,0,0,273,321,1,0,0,0,274,275,7,2,0,0,275,
  	276,5,23,0,0,276,277,3,26,13,0,277,278,5,24,0,0,278,321,1,0,0,0,279,280,
  	5,23,0,0,280,281,3,26,13,0,281,282,3,30,15,0,282,283,3,26,13,0,283,284,
  	5,24,0,0,284,321,1,0,0,0,285,286,5,23,0,0,286,287,3,26,13,0,287,288,5,
  	63,0,0,288,289,3,26,13,0,289,290,5,64,0,0,290,291,3,26,13,0,291,292,5,
  	24,0,0,292,321,1,0,0,0,293,294,5,23,0,0,294,295,3,2,1,0,295,296,5,24,
  	0,0,296,297,5,23,0,0,297,298,3,26,13,0,298,299,5,24,0,0,299,321,1,0,0,
  	0,300,301,3,22,11,0,301,303,5,23,0,0,302,304,3,28,14,0,303,302,1,0,0,
  	0,303,304,1,0,0,0,304,305,1,0,0,0,305,306,5,24,0,0,306,321,1,0,0,0,307,
  	308,5,23,0,0,308,309,3,26,13,0,309,310,5,24,0,0,310,312,5,23,0,0,311,
  	313,3,28,14,0,312,311,1,0,0,0,312,313,1,0,0,0,313,314,1,0,0,0,314,315,
  	5,24,0,0,315,321,1,0,0,0,316,317,5,65,0,0,317,318,5,23,0,0,318,321,5,
  	24,0,0,319,321,3,22,11,0,320,225,1,0,0,0,320,226,1,0,0,0,320,228,1,0,
  	0,0,320,238,1,0,0,0,320,245,1,0,0,0,320,254,1,0,0,0,320,262,1,0,0,0,320,
  	266,1,0,0,0,320,274,1,0,0,0,320,279,1,0,0,0,320,285,1,0,0,0,320,293,1,
  	0,0,0,320,300,1,0,0,0,320,307,1,0,0,0,320,316,1,0,0,0,320,319,1,0,0,0,
  	321,27,1,0,0,0,322,327,3,26,13,0,323,324,5,30,0,0,324,326,3,26,13,0,325,
  	323,1,0,0,0,326,329,1,0,0,0,327,325,1,0,0,0,327,328,1,0,0,0,328,29,1,
  	0,0,0,329,327,1,0,0,0,330,331,7,3,0,0,331,31,1,0,0,0,37,36,43,49,53,57,
  	61,66,75,80,87,89,98,102,104,114,117,124,130,137,144,154,167,176,180,
  	195,199,201,217,228,238,245,260,272,303,312,320,327
  };
  staticData->serializedATN = antlr4::atn::SerializedATNView(serializedATNSegment, sizeof(serializedATNSegment) / sizeof(serializedATNSegment[0]));

  antlr4::atn::ATNDeserializer deserializer;
  staticData->atn = deserializer.deserialize(staticData->serializedATN);

  const size_t count = staticData->atn->getNumberOfDecisions();
  staticData->decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) { 
    staticData->decisionToDFA.emplace_back(staticData->atn->getDecisionState(i), i);
  }
  rccirparserParserStaticData = std::move(staticData);
}

}

RccIRParser::RccIRParser(TokenStream *input) : RccIRParser(input, antlr4::atn::ParserATNSimulatorOptions()) {}

RccIRParser::RccIRParser(TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options) : Parser(input) {
  RccIRParser::initialize();
  _interpreter = new atn::ParserATNSimulator(this, *rccirparserParserStaticData->atn, rccirparserParserStaticData->decisionToDFA, rccirparserParserStaticData->sharedContextCache, options);
}

RccIRParser::~RccIRParser() {
  delete _interpreter;
}

const atn::ATN& RccIRParser::getATN() const {
  return *rccirparserParserStaticData->atn;
}

std::string RccIRParser::getGrammarFileName() const {
  return "RccIRParser.g4";
}

const std::vector<std::string>& RccIRParser::getRuleNames() const {
  return rccirparserParserStaticData->ruleNames;
}

const dfa::Vocabulary& RccIRParser::getVocabulary() const {
  return rccirparserParserStaticData->vocabulary;
}

antlr4::atn::SerializedATNView RccIRParser::getSerializedATN() const {
  return rccirparserParserStaticData->serializedATN;
}


//----------------- ProgramContext ------------------------------------------------------------------

RccIRParser::ProgramContext::ProgramContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::ProgramContext::GLOBALS_HEADER() {
  return getToken(RccIRParser::GLOBALS_HEADER, 0);
}

tree::TerminalNode* RccIRParser::ProgramContext::FUNCTIONS_HEADER() {
  return getToken(RccIRParser::FUNCTIONS_HEADER, 0);
}

tree::TerminalNode* RccIRParser::ProgramContext::EOF() {
  return getToken(RccIRParser::EOF, 0);
}

std::vector<RccIRParser::GlobalDeclContext *> RccIRParser::ProgramContext::globalDecl() {
  return getRuleContexts<RccIRParser::GlobalDeclContext>();
}

RccIRParser::GlobalDeclContext* RccIRParser::ProgramContext::globalDecl(size_t i) {
  return getRuleContext<RccIRParser::GlobalDeclContext>(i);
}

std::vector<RccIRParser::FuncDeclContext *> RccIRParser::ProgramContext::funcDecl() {
  return getRuleContexts<RccIRParser::FuncDeclContext>();
}

RccIRParser::FuncDeclContext* RccIRParser::ProgramContext::funcDecl(size_t i) {
  return getRuleContext<RccIRParser::FuncDeclContext>(i);
}


size_t RccIRParser::ProgramContext::getRuleIndex() const {
  return RccIRParser::RuleProgram;
}


std::any RccIRParser::ProgramContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitProgram(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::ProgramContext* RccIRParser::program() {
  ProgramContext *_localctx = _tracker.createInstance<ProgramContext>(_ctx, getState());
  enterRule(_localctx, 0, RccIRParser::RuleProgram);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(32);
    match(RccIRParser::GLOBALS_HEADER);
    setState(36);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 8184) != 0)) {
      setState(33);
      globalDecl();
      setState(38);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(39);
    match(RccIRParser::FUNCTIONS_HEADER);
    setState(43);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 8184) != 0)) {
      setState(40);
      funcDecl();
      setState(45);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(46);
    match(RccIRParser::EOF);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeSpecContext ------------------------------------------------------------------

RccIRParser::TypeSpecContext::TypeSpecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::TypeSpecContext::CHAR_KW() {
  return getToken(RccIRParser::CHAR_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::SHORT_KW() {
  return getToken(RccIRParser::SHORT_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::INT_KW() {
  return getToken(RccIRParser::INT_KW, 0);
}

std::vector<tree::TerminalNode *> RccIRParser::TypeSpecContext::LONG_KW() {
  return getTokens(RccIRParser::LONG_KW);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::LONG_KW(size_t i) {
  return getToken(RccIRParser::LONG_KW, i);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::FLOAT_KW() {
  return getToken(RccIRParser::FLOAT_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::DOUBLE_KW() {
  return getToken(RccIRParser::DOUBLE_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::STRUCT_KW() {
  return getToken(RccIRParser::STRUCT_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::IDENT() {
  return getToken(RccIRParser::IDENT, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::UNION_KW() {
  return getToken(RccIRParser::UNION_KW, 0);
}

std::vector<tree::TerminalNode *> RccIRParser::TypeSpecContext::STAR() {
  return getTokens(RccIRParser::STAR);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::STAR(size_t i) {
  return getToken(RccIRParser::STAR, i);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::UNSIGNED_KW() {
  return getToken(RccIRParser::UNSIGNED_KW, 0);
}

tree::TerminalNode* RccIRParser::TypeSpecContext::VOID_KW() {
  return getToken(RccIRParser::VOID_KW, 0);
}


size_t RccIRParser::TypeSpecContext::getRuleIndex() const {
  return RccIRParser::RuleTypeSpec;
}


std::any RccIRParser::TypeSpecContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitTypeSpec(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::TypeSpecContext* RccIRParser::typeSpec() {
  TypeSpecContext *_localctx = _tracker.createInstance<TypeSpecContext>(_ctx, getState());
  enterRule(_localctx, 2, RccIRParser::RuleTypeSpec);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(89);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case RccIRParser::INT_KW:
      case RccIRParser::CHAR_KW:
      case RccIRParser::SHORT_KW:
      case RccIRParser::LONG_KW:
      case RccIRParser::FLOAT_KW:
      case RccIRParser::DOUBLE_KW:
      case RccIRParser::UNSIGNED_KW:
      case RccIRParser::STRUCT_KW:
      case RccIRParser::UNION_KW: {
        enterOuterAlt(_localctx, 1);
        setState(75);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 7, _ctx)) {
        case 1: {
          setState(49);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::UNSIGNED_KW) {
            setState(48);
            match(RccIRParser::UNSIGNED_KW);
          }
          setState(51);
          match(RccIRParser::CHAR_KW);
          break;
        }

        case 2: {
          setState(53);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::UNSIGNED_KW) {
            setState(52);
            match(RccIRParser::UNSIGNED_KW);
          }
          setState(55);
          match(RccIRParser::SHORT_KW);
          break;
        }

        case 3: {
          setState(57);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::UNSIGNED_KW) {
            setState(56);
            match(RccIRParser::UNSIGNED_KW);
          }
          setState(59);
          match(RccIRParser::INT_KW);
          break;
        }

        case 4: {
          setState(61);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::UNSIGNED_KW) {
            setState(60);
            match(RccIRParser::UNSIGNED_KW);
          }
          setState(63);
          match(RccIRParser::LONG_KW);
          setState(64);
          match(RccIRParser::LONG_KW);
          break;
        }

        case 5: {
          setState(66);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::UNSIGNED_KW) {
            setState(65);
            match(RccIRParser::UNSIGNED_KW);
          }
          setState(68);
          match(RccIRParser::LONG_KW);
          break;
        }

        case 6: {
          setState(69);
          match(RccIRParser::FLOAT_KW);
          break;
        }

        case 7: {
          setState(70);
          match(RccIRParser::DOUBLE_KW);
          break;
        }

        case 8: {
          setState(71);
          match(RccIRParser::STRUCT_KW);
          setState(72);
          match(RccIRParser::IDENT);
          break;
        }

        case 9: {
          setState(73);
          match(RccIRParser::UNION_KW);
          setState(74);
          match(RccIRParser::IDENT);
          break;
        }

        default:
          break;
        }
        setState(80);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == RccIRParser::STAR) {
          setState(77);
          match(RccIRParser::STAR);
          setState(82);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        break;
      }

      case RccIRParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(83);
        match(RccIRParser::VOID_KW);
        setState(85); 
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(84);
          match(RccIRParser::STAR);
          setState(87); 
          _errHandler->sync(this);
          _la = _input->LA(1);
        } while (_la == RccIRParser::STAR);
        break;
      }

    default:
      throw NoViableAltException(this);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- GlobalDeclContext ------------------------------------------------------------------

RccIRParser::GlobalDeclContext::GlobalDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

RccIRParser::TypeSpecContext* RccIRParser::GlobalDeclContext::typeSpec() {
  return getRuleContext<RccIRParser::TypeSpecContext>(0);
}

RccIRParser::RefContext* RccIRParser::GlobalDeclContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::LBRACK() {
  return getToken(RccIRParser::LBRACK, 0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::NUMBER() {
  return getToken(RccIRParser::NUMBER, 0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::RBRACK() {
  return getToken(RccIRParser::RBRACK, 0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::ASSIGN() {
  return getToken(RccIRParser::ASSIGN, 0);
}

RccIRParser::InitListContext* RccIRParser::GlobalDeclContext::initList() {
  return getRuleContext<RccIRParser::InitListContext>(0);
}

tree::TerminalNode* RccIRParser::GlobalDeclContext::FLOAT_NUMBER() {
  return getToken(RccIRParser::FLOAT_NUMBER, 0);
}


size_t RccIRParser::GlobalDeclContext::getRuleIndex() const {
  return RccIRParser::RuleGlobalDecl;
}


std::any RccIRParser::GlobalDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitGlobalDecl(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::GlobalDeclContext* RccIRParser::globalDecl() {
  GlobalDeclContext *_localctx = _tracker.createInstance<GlobalDeclContext>(_ctx, getState());
  enterRule(_localctx, 4, RccIRParser::RuleGlobalDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(91);
    typeSpec();
    setState(92);
    ref();
    setState(104);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case RccIRParser::LBRACK: {
        setState(93);
        match(RccIRParser::LBRACK);
        setState(94);
        match(RccIRParser::NUMBER);
        setState(95);
        match(RccIRParser::RBRACK);
        setState(98);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == RccIRParser::ASSIGN) {
          setState(96);
          match(RccIRParser::ASSIGN);
          setState(97);
          initList();
        }
        break;
      }

      case RccIRParser::SEMI:
      case RccIRParser::ASSIGN: {
        setState(102);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == RccIRParser::ASSIGN) {
          setState(100);
          match(RccIRParser::ASSIGN);
          setState(101);
          _la = _input->LA(1);
          if (!(_la == RccIRParser::NUMBER

          || _la == RccIRParser::FLOAT_NUMBER)) {
          _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
        }
        break;
      }

    default:
      throw NoViableAltException(this);
    }
    setState(106);
    match(RccIRParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- InitListContext ------------------------------------------------------------------

RccIRParser::InitListContext::InitListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::InitListContext::LBRACE() {
  return getToken(RccIRParser::LBRACE, 0);
}

tree::TerminalNode* RccIRParser::InitListContext::RBRACE() {
  return getToken(RccIRParser::RBRACE, 0);
}

std::vector<RccIRParser::InitElemContext *> RccIRParser::InitListContext::initElem() {
  return getRuleContexts<RccIRParser::InitElemContext>();
}

RccIRParser::InitElemContext* RccIRParser::InitListContext::initElem(size_t i) {
  return getRuleContext<RccIRParser::InitElemContext>(i);
}

std::vector<tree::TerminalNode *> RccIRParser::InitListContext::COMMA() {
  return getTokens(RccIRParser::COMMA);
}

tree::TerminalNode* RccIRParser::InitListContext::COMMA(size_t i) {
  return getToken(RccIRParser::COMMA, i);
}


size_t RccIRParser::InitListContext::getRuleIndex() const {
  return RccIRParser::RuleInitList;
}


std::any RccIRParser::InitListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitInitList(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::InitListContext* RccIRParser::initList() {
  InitListContext *_localctx = _tracker.createInstance<InitListContext>(_ctx, getState());
  enterRule(_localctx, 6, RccIRParser::RuleInitList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(108);
    match(RccIRParser::LBRACE);
    setState(117);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (((((_la - 65) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 65)) & 7) != 0)) {
      setState(109);
      initElem();
      setState(114);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == RccIRParser::COMMA) {
        setState(110);
        match(RccIRParser::COMMA);
        setState(111);
        initElem();
        setState(116);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
    }
    setState(119);
    match(RccIRParser::RBRACE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- InitElemContext ------------------------------------------------------------------

RccIRParser::InitElemContext::InitElemContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::InitElemContext::NUMBER() {
  return getToken(RccIRParser::NUMBER, 0);
}

tree::TerminalNode* RccIRParser::InitElemContext::FLOAT_NUMBER() {
  return getToken(RccIRParser::FLOAT_NUMBER, 0);
}

RccIRParser::RefContext* RccIRParser::InitElemContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}


size_t RccIRParser::InitElemContext::getRuleIndex() const {
  return RccIRParser::RuleInitElem;
}


std::any RccIRParser::InitElemContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitInitElem(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::InitElemContext* RccIRParser::initElem() {
  InitElemContext *_localctx = _tracker.createInstance<InitElemContext>(_ctx, getState());
  enterRule(_localctx, 8, RccIRParser::RuleInitElem);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(124);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case RccIRParser::NUMBER: {
        enterOuterAlt(_localctx, 1);
        setState(121);
        match(RccIRParser::NUMBER);
        break;
      }

      case RccIRParser::FLOAT_NUMBER: {
        enterOuterAlt(_localctx, 2);
        setState(122);
        match(RccIRParser::FLOAT_NUMBER);
        break;
      }

      case RccIRParser::IDENT: {
        enterOuterAlt(_localctx, 3);
        setState(123);
        ref();
        break;
      }

    default:
      throw NoViableAltException(this);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FuncDeclContext ------------------------------------------------------------------

RccIRParser::FuncDeclContext::FuncDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

RccIRParser::TypeSpecOrVoidContext* RccIRParser::FuncDeclContext::typeSpecOrVoid() {
  return getRuleContext<RccIRParser::TypeSpecOrVoidContext>(0);
}

RccIRParser::RefContext* RccIRParser::FuncDeclContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::FuncDeclContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

tree::TerminalNode* RccIRParser::FuncDeclContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::BlockContext* RccIRParser::FuncDeclContext::block() {
  return getRuleContext<RccIRParser::BlockContext>(0);
}

RccIRParser::ParamListContext* RccIRParser::FuncDeclContext::paramList() {
  return getRuleContext<RccIRParser::ParamListContext>(0);
}


size_t RccIRParser::FuncDeclContext::getRuleIndex() const {
  return RccIRParser::RuleFuncDecl;
}


std::any RccIRParser::FuncDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitFuncDecl(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::FuncDeclContext* RccIRParser::funcDecl() {
  FuncDeclContext *_localctx = _tracker.createInstance<FuncDeclContext>(_ctx, getState());
  enterRule(_localctx, 10, RccIRParser::RuleFuncDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(126);
    typeSpecOrVoid();
    setState(127);
    ref();
    setState(128);
    match(RccIRParser::LPAREN);
    setState(130);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 8184) != 0)) {
      setState(129);
      paramList();
    }
    setState(132);
    match(RccIRParser::RPAREN);
    setState(133);
    block();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeSpecOrVoidContext ------------------------------------------------------------------

RccIRParser::TypeSpecOrVoidContext::TypeSpecOrVoidContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

RccIRParser::TypeSpecContext* RccIRParser::TypeSpecOrVoidContext::typeSpec() {
  return getRuleContext<RccIRParser::TypeSpecContext>(0);
}

tree::TerminalNode* RccIRParser::TypeSpecOrVoidContext::VOID_KW() {
  return getToken(RccIRParser::VOID_KW, 0);
}


size_t RccIRParser::TypeSpecOrVoidContext::getRuleIndex() const {
  return RccIRParser::RuleTypeSpecOrVoid;
}


std::any RccIRParser::TypeSpecOrVoidContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitTypeSpecOrVoid(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::TypeSpecOrVoidContext* RccIRParser::typeSpecOrVoid() {
  TypeSpecOrVoidContext *_localctx = _tracker.createInstance<TypeSpecOrVoidContext>(_ctx, getState());
  enterRule(_localctx, 12, RccIRParser::RuleTypeSpecOrVoid);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(137);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 18, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(135);
      typeSpec();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(136);
      match(RccIRParser::VOID_KW);
      break;
    }

    default:
      break;
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ParamListContext ------------------------------------------------------------------

RccIRParser::ParamListContext::ParamListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<RccIRParser::ParamContext *> RccIRParser::ParamListContext::param() {
  return getRuleContexts<RccIRParser::ParamContext>();
}

RccIRParser::ParamContext* RccIRParser::ParamListContext::param(size_t i) {
  return getRuleContext<RccIRParser::ParamContext>(i);
}

std::vector<tree::TerminalNode *> RccIRParser::ParamListContext::COMMA() {
  return getTokens(RccIRParser::COMMA);
}

tree::TerminalNode* RccIRParser::ParamListContext::COMMA(size_t i) {
  return getToken(RccIRParser::COMMA, i);
}


size_t RccIRParser::ParamListContext::getRuleIndex() const {
  return RccIRParser::RuleParamList;
}


std::any RccIRParser::ParamListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitParamList(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::ParamListContext* RccIRParser::paramList() {
  ParamListContext *_localctx = _tracker.createInstance<ParamListContext>(_ctx, getState());
  enterRule(_localctx, 14, RccIRParser::RuleParamList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(139);
    param();
    setState(144);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == RccIRParser::COMMA) {
      setState(140);
      match(RccIRParser::COMMA);
      setState(141);
      param();
      setState(146);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ParamContext ------------------------------------------------------------------

RccIRParser::ParamContext::ParamContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

RccIRParser::TypeSpecContext* RccIRParser::ParamContext::typeSpec() {
  return getRuleContext<RccIRParser::TypeSpecContext>(0);
}

RccIRParser::RefContext* RccIRParser::ParamContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}


size_t RccIRParser::ParamContext::getRuleIndex() const {
  return RccIRParser::RuleParam;
}


std::any RccIRParser::ParamContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitParam(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::ParamContext* RccIRParser::param() {
  ParamContext *_localctx = _tracker.createInstance<ParamContext>(_ctx, getState());
  enterRule(_localctx, 16, RccIRParser::RuleParam);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(147);
    typeSpec();
    setState(148);
    ref();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BlockContext ------------------------------------------------------------------

RccIRParser::BlockContext::BlockContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::BlockContext::LBRACE() {
  return getToken(RccIRParser::LBRACE, 0);
}

tree::TerminalNode* RccIRParser::BlockContext::RBRACE() {
  return getToken(RccIRParser::RBRACE, 0);
}

std::vector<RccIRParser::StmtContext *> RccIRParser::BlockContext::stmt() {
  return getRuleContexts<RccIRParser::StmtContext>();
}

RccIRParser::StmtContext* RccIRParser::BlockContext::stmt(size_t i) {
  return getRuleContext<RccIRParser::StmtContext>(i);
}


size_t RccIRParser::BlockContext::getRuleIndex() const {
  return RccIRParser::RuleBlock;
}


std::any RccIRParser::BlockContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitBlock(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::BlockContext* RccIRParser::block() {
  BlockContext *_localctx = _tracker.createInstance<BlockContext>(_ctx, getState());
  enterRule(_localctx, 18, RccIRParser::RuleBlock);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(150);
    match(RccIRParser::LBRACE);
    setState(154);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (((((_la - 13) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 13)) & 103582791462110971) != 0)) {
      setState(151);
      stmt();
      setState(156);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(157);
    match(RccIRParser::RBRACE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StmtContext ------------------------------------------------------------------

RccIRParser::StmtContext::StmtContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t RccIRParser::StmtContext::getRuleIndex() const {
  return RccIRParser::RuleStmt;
}

void RccIRParser::StmtContext::copyFrom(StmtContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- LocalDeclStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::LOCAL_KW() {
  return getToken(RccIRParser::LOCAL_KW, 0);
}

RccIRParser::TypeSpecContext* RccIRParser::LocalDeclStmtContext::typeSpec() {
  return getRuleContext<RccIRParser::TypeSpecContext>(0);
}

RccIRParser::RefContext* RccIRParser::LocalDeclStmtContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::LBRACK() {
  return getToken(RccIRParser::LBRACK, 0);
}

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::NUMBER() {
  return getToken(RccIRParser::NUMBER, 0);
}

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::RBRACK() {
  return getToken(RccIRParser::RBRACK, 0);
}

tree::TerminalNode* RccIRParser::LocalDeclStmtContext::ASSIGN() {
  return getToken(RccIRParser::ASSIGN, 0);
}

RccIRParser::InitListContext* RccIRParser::LocalDeclStmtContext::initList() {
  return getRuleContext<RccIRParser::InitListContext>(0);
}

RccIRParser::ExprContext* RccIRParser::LocalDeclStmtContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

RccIRParser::LocalDeclStmtContext::LocalDeclStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::LocalDeclStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitLocalDeclStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AsmStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::AsmStmtContext::ASM_BEGIN() {
  return getToken(RccIRParser::ASM_BEGIN, 0);
}

tree::TerminalNode* RccIRParser::AsmStmtContext::ASM_TEXT() {
  return getToken(RccIRParser::ASM_TEXT, 0);
}

tree::TerminalNode* RccIRParser::AsmStmtContext::ASM_END() {
  return getToken(RccIRParser::ASM_END, 0);
}

RccIRParser::AsmStmtContext::AsmStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::AsmStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitAsmStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExprStmtContext ------------------------------------------------------------------

RccIRParser::ExprContext* RccIRParser::ExprStmtContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

tree::TerminalNode* RccIRParser::ExprStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::ExprStmtContext::ExprStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::ExprStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitExprStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- WhileStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::WhileStmtContext::WHILE_KW() {
  return getToken(RccIRParser::WHILE_KW, 0);
}

tree::TerminalNode* RccIRParser::WhileStmtContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

RccIRParser::ExprContext* RccIRParser::WhileStmtContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

tree::TerminalNode* RccIRParser::WhileStmtContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

std::vector<RccIRParser::StmtContext *> RccIRParser::WhileStmtContext::stmt() {
  return getRuleContexts<RccIRParser::StmtContext>();
}

RccIRParser::StmtContext* RccIRParser::WhileStmtContext::stmt(size_t i) {
  return getRuleContext<RccIRParser::StmtContext>(i);
}

tree::TerminalNode* RccIRParser::WhileStmtContext::POST_KW() {
  return getToken(RccIRParser::POST_KW, 0);
}

RccIRParser::WhileStmtContext::WhileStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::WhileStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitWhileStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IfStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::IfStmtContext::IF_KW() {
  return getToken(RccIRParser::IF_KW, 0);
}

tree::TerminalNode* RccIRParser::IfStmtContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

RccIRParser::ExprContext* RccIRParser::IfStmtContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

tree::TerminalNode* RccIRParser::IfStmtContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

std::vector<RccIRParser::StmtContext *> RccIRParser::IfStmtContext::stmt() {
  return getRuleContexts<RccIRParser::StmtContext>();
}

RccIRParser::StmtContext* RccIRParser::IfStmtContext::stmt(size_t i) {
  return getRuleContext<RccIRParser::StmtContext>(i);
}

tree::TerminalNode* RccIRParser::IfStmtContext::ELSE_KW() {
  return getToken(RccIRParser::ELSE_KW, 0);
}

RccIRParser::IfStmtContext::IfStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::IfStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitIfStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BlockStmtContext ------------------------------------------------------------------

RccIRParser::BlockContext* RccIRParser::BlockStmtContext::block() {
  return getRuleContext<RccIRParser::BlockContext>(0);
}

RccIRParser::BlockStmtContext::BlockStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::BlockStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitBlockStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BreakStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::BreakStmtContext::BREAK_KW() {
  return getToken(RccIRParser::BREAK_KW, 0);
}

tree::TerminalNode* RccIRParser::BreakStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::BreakStmtContext::BreakStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::BreakStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitBreakStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- EmptyStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::EmptyStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::EmptyStmtContext::EmptyStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::EmptyStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitEmptyStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- GotoStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::GotoStmtContext::GOTO_KW() {
  return getToken(RccIRParser::GOTO_KW, 0);
}

tree::TerminalNode* RccIRParser::GotoStmtContext::IDENT() {
  return getToken(RccIRParser::IDENT, 0);
}

tree::TerminalNode* RccIRParser::GotoStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::GotoStmtContext::GotoStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::GotoStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitGotoStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LabelStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::LabelStmtContext::IDENT() {
  return getToken(RccIRParser::IDENT, 0);
}

tree::TerminalNode* RccIRParser::LabelStmtContext::COLON() {
  return getToken(RccIRParser::COLON, 0);
}

RccIRParser::LabelStmtContext::LabelStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::LabelStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitLabelStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ReturnStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::ReturnStmtContext::RETURN_KW() {
  return getToken(RccIRParser::RETURN_KW, 0);
}

tree::TerminalNode* RccIRParser::ReturnStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::ExprContext* RccIRParser::ReturnStmtContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

RccIRParser::ReturnStmtContext::ReturnStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::ReturnStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitReturnStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ContinueStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::ContinueStmtContext::CONTINUE_KW() {
  return getToken(RccIRParser::CONTINUE_KW, 0);
}

tree::TerminalNode* RccIRParser::ContinueStmtContext::SEMI() {
  return getToken(RccIRParser::SEMI, 0);
}

RccIRParser::ContinueStmtContext::ContinueStmtContext(StmtContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::ContinueStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitContinueStmt(this);
  else
    return visitor->visitChildren(this);
}
RccIRParser::StmtContext* RccIRParser::stmt() {
  StmtContext *_localctx = _tracker.createInstance<StmtContext>(_ctx, getState());
  enterRule(_localctx, 20, RccIRParser::RuleStmt);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(217);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 27, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<RccIRParser::BlockStmtContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(159);
      block();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<RccIRParser::IfStmtContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(160);
      match(RccIRParser::IF_KW);
      setState(161);
      match(RccIRParser::LPAREN);
      setState(162);
      expr();
      setState(163);
      match(RccIRParser::RPAREN);
      setState(164);
      stmt();
      setState(167);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21, _ctx)) {
      case 1: {
        setState(165);
        match(RccIRParser::ELSE_KW);
        setState(166);
        stmt();
        break;
      }

      default:
        break;
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<RccIRParser::WhileStmtContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(169);
      match(RccIRParser::WHILE_KW);
      setState(170);
      match(RccIRParser::LPAREN);
      setState(171);
      expr();
      setState(172);
      match(RccIRParser::RPAREN);
      setState(173);
      stmt();
      setState(176);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 22, _ctx)) {
      case 1: {
        setState(174);
        match(RccIRParser::POST_KW);
        setState(175);
        stmt();
        break;
      }

      default:
        break;
      }
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<RccIRParser::ReturnStmtContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(178);
      match(RccIRParser::RETURN_KW);
      setState(180);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (((((_la - 22) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 22)) & 61572651218947) != 0)) {
        setState(179);
        expr();
      }
      setState(182);
      match(RccIRParser::SEMI);
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<RccIRParser::BreakStmtContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(183);
      match(RccIRParser::BREAK_KW);
      setState(184);
      match(RccIRParser::SEMI);
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<RccIRParser::ContinueStmtContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(185);
      match(RccIRParser::CONTINUE_KW);
      setState(186);
      match(RccIRParser::SEMI);
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<RccIRParser::LocalDeclStmtContext>(_localctx);
      enterOuterAlt(_localctx, 7);
      setState(187);
      match(RccIRParser::LOCAL_KW);
      setState(188);
      typeSpec();
      setState(189);
      ref();
      setState(201);
      _errHandler->sync(this);
      switch (_input->LA(1)) {
        case RccIRParser::LBRACK: {
          setState(190);
          match(RccIRParser::LBRACK);
          setState(191);
          match(RccIRParser::NUMBER);
          setState(192);
          match(RccIRParser::RBRACK);
          setState(195);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::ASSIGN) {
            setState(193);
            match(RccIRParser::ASSIGN);
            setState(194);
            initList();
          }
          break;
        }

        case RccIRParser::SEMI:
        case RccIRParser::ASSIGN: {
          setState(199);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == RccIRParser::ASSIGN) {
            setState(197);
            match(RccIRParser::ASSIGN);
            setState(198);
            expr();
          }
          break;
        }

      default:
        throw NoViableAltException(this);
      }
      setState(203);
      match(RccIRParser::SEMI);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<RccIRParser::AsmStmtContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(205);
      match(RccIRParser::ASM_BEGIN);
      setState(206);
      match(RccIRParser::ASM_TEXT);
      setState(207);
      match(RccIRParser::ASM_END);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<RccIRParser::EmptyStmtContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(208);
      match(RccIRParser::SEMI);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<RccIRParser::LabelStmtContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(209);
      match(RccIRParser::IDENT);
      setState(210);
      match(RccIRParser::COLON);
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<RccIRParser::GotoStmtContext>(_localctx);
      enterOuterAlt(_localctx, 11);
      setState(211);
      match(RccIRParser::GOTO_KW);
      setState(212);
      match(RccIRParser::IDENT);
      setState(213);
      match(RccIRParser::SEMI);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<RccIRParser::ExprStmtContext>(_localctx);
      enterOuterAlt(_localctx, 12);
      setState(214);
      expr();
      setState(215);
      match(RccIRParser::SEMI);
      break;
    }

    default:
      break;
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- RefContext ------------------------------------------------------------------

RccIRParser::RefContext::RefContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::RefContext::IDENT() {
  return getToken(RccIRParser::IDENT, 0);
}

tree::TerminalNode* RccIRParser::RefContext::HASH() {
  return getToken(RccIRParser::HASH, 0);
}

tree::TerminalNode* RccIRParser::RefContext::NUMBER() {
  return getToken(RccIRParser::NUMBER, 0);
}


size_t RccIRParser::RefContext::getRuleIndex() const {
  return RccIRParser::RuleRef;
}


std::any RccIRParser::RefContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitRef(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::RefContext* RccIRParser::ref() {
  RefContext *_localctx = _tracker.createInstance<RefContext>(_ctx, getState());
  enterRule(_localctx, 22, RccIRParser::RuleRef);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(219);
    match(RccIRParser::IDENT);
    setState(220);
    match(RccIRParser::HASH);
    setState(221);
    match(RccIRParser::NUMBER);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- CompoundOpContext ------------------------------------------------------------------

RccIRParser::CompoundOpContext::CompoundOpContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::CompoundOpContext::PLUSEQ() {
  return getToken(RccIRParser::PLUSEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::MINUSEQ() {
  return getToken(RccIRParser::MINUSEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::STAREQ() {
  return getToken(RccIRParser::STAREQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::SLASHEQ() {
  return getToken(RccIRParser::SLASHEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::PERCENTEQ() {
  return getToken(RccIRParser::PERCENTEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::AMPEQ() {
  return getToken(RccIRParser::AMPEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::CARETEQ() {
  return getToken(RccIRParser::CARETEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::PIPEEQ() {
  return getToken(RccIRParser::PIPEEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::SHLEQ() {
  return getToken(RccIRParser::SHLEQ, 0);
}

tree::TerminalNode* RccIRParser::CompoundOpContext::SHREQ() {
  return getToken(RccIRParser::SHREQ, 0);
}


size_t RccIRParser::CompoundOpContext::getRuleIndex() const {
  return RccIRParser::RuleCompoundOp;
}


std::any RccIRParser::CompoundOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCompoundOp(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::CompoundOpContext* RccIRParser::compoundOp() {
  CompoundOpContext *_localctx = _tracker.createInstance<CompoundOpContext>(_ctx, getState());
  enterRule(_localctx, 24, RccIRParser::RuleCompoundOp);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(223);
    _la = _input->LA(1);
    if (!((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 9214364837600034816) != 0))) {
    _errHandler->recoverInline(this);
    }
    else {
      _errHandler->reportMatch(this);
      consume();
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExprContext ------------------------------------------------------------------

RccIRParser::ExprContext::ExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t RccIRParser::ExprContext::getRuleIndex() const {
  return RccIRParser::RuleExpr;
}

void RccIRParser::ExprContext::copyFrom(ExprContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- CompoundDerefExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::CompoundDerefExprContext::STAR() {
  return getToken(RccIRParser::STAR, 0);
}

tree::TerminalNode* RccIRParser::CompoundDerefExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::CompoundDerefExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::CompoundDerefExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

tree::TerminalNode* RccIRParser::CompoundDerefExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::CompoundOpContext* RccIRParser::CompoundDerefExprContext::compoundOp() {
  return getRuleContext<RccIRParser::CompoundOpContext>(0);
}

tree::TerminalNode* RccIRParser::CompoundDerefExprContext::OLDVAL_KW() {
  return getToken(RccIRParser::OLDVAL_KW, 0);
}

RccIRParser::CompoundDerefExprContext::CompoundDerefExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::CompoundDerefExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCompoundDerefExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- StarExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::StarExprContext::STAR() {
  return getToken(RccIRParser::STAR, 0);
}

tree::TerminalNode* RccIRParser::StarExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::StarExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::StarExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

tree::TerminalNode* RccIRParser::StarExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

tree::TerminalNode* RccIRParser::StarExprContext::ASSIGN() {
  return getToken(RccIRParser::ASSIGN, 0);
}

RccIRParser::StarExprContext::StarExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::StarExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitStarExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CompoundAssignExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::CompoundAssignExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

RccIRParser::CompoundOpContext* RccIRParser::CompoundAssignExprContext::compoundOp() {
  return getRuleContext<RccIRParser::CompoundOpContext>(0);
}

RccIRParser::ExprContext* RccIRParser::CompoundAssignExprContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

tree::TerminalNode* RccIRParser::CompoundAssignExprContext::OLDVAL_KW() {
  return getToken(RccIRParser::OLDVAL_KW, 0);
}

RccIRParser::CompoundAssignExprContext::CompoundAssignExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::CompoundAssignExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCompoundAssignExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IntLitExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::IntLitExprContext::NUMBER() {
  return getToken(RccIRParser::NUMBER, 0);
}

RccIRParser::IntLitExprContext::IntLitExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::IntLitExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitIntLitExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BinaryExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::BinaryExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::BinaryExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::BinaryExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

RccIRParser::BinOpContext* RccIRParser::BinaryExprContext::binOp() {
  return getRuleContext<RccIRParser::BinOpContext>(0);
}

tree::TerminalNode* RccIRParser::BinaryExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::BinaryExprContext::BinaryExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::BinaryExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitBinaryExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CallPtrExprContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> RccIRParser::CallPtrExprContext::LPAREN() {
  return getTokens(RccIRParser::LPAREN);
}

tree::TerminalNode* RccIRParser::CallPtrExprContext::LPAREN(size_t i) {
  return getToken(RccIRParser::LPAREN, i);
}

RccIRParser::ExprContext* RccIRParser::CallPtrExprContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

std::vector<tree::TerminalNode *> RccIRParser::CallPtrExprContext::RPAREN() {
  return getTokens(RccIRParser::RPAREN);
}

tree::TerminalNode* RccIRParser::CallPtrExprContext::RPAREN(size_t i) {
  return getToken(RccIRParser::RPAREN, i);
}

RccIRParser::ArgListContext* RccIRParser::CallPtrExprContext::argList() {
  return getRuleContext<RccIRParser::ArgListContext>(0);
}

RccIRParser::CallPtrExprContext::CallPtrExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::CallPtrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCallPtrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- FloatLitExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::FloatLitExprContext::FLOAT_NUMBER() {
  return getToken(RccIRParser::FLOAT_NUMBER, 0);
}

RccIRParser::FloatLitExprContext::FloatLitExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::FloatLitExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitFloatLitExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IndexExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::IndexExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::IndexExprContext::LBRACK() {
  return getToken(RccIRParser::LBRACK, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::IndexExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::IndexExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

tree::TerminalNode* RccIRParser::IndexExprContext::RBRACK() {
  return getToken(RccIRParser::RBRACK, 0);
}

tree::TerminalNode* RccIRParser::IndexExprContext::ASSIGN() {
  return getToken(RccIRParser::ASSIGN, 0);
}

RccIRParser::IndexExprContext::IndexExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::IndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- VarExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::VarExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

RccIRParser::VarExprContext::VarExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::VarExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitVarExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IntrinsicExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::IntrinsicExprContext::IDENT() {
  return getToken(RccIRParser::IDENT, 0);
}

tree::TerminalNode* RccIRParser::IntrinsicExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

tree::TerminalNode* RccIRParser::IntrinsicExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::IntrinsicExprContext::IntrinsicExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::IntrinsicExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitIntrinsicExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- UnaryExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::UnaryExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

RccIRParser::ExprContext* RccIRParser::UnaryExprContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

tree::TerminalNode* RccIRParser::UnaryExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

tree::TerminalNode* RccIRParser::UnaryExprContext::MINUS() {
  return getToken(RccIRParser::MINUS, 0);
}

tree::TerminalNode* RccIRParser::UnaryExprContext::BANG() {
  return getToken(RccIRParser::BANG, 0);
}

tree::TerminalNode* RccIRParser::UnaryExprContext::TILDE() {
  return getToken(RccIRParser::TILDE, 0);
}

tree::TerminalNode* RccIRParser::UnaryExprContext::AMP() {
  return getToken(RccIRParser::AMP, 0);
}

RccIRParser::UnaryExprContext::UnaryExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::UnaryExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitUnaryExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- TernaryExprContext ------------------------------------------------------------------

tree::TerminalNode* RccIRParser::TernaryExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::TernaryExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::TernaryExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

tree::TerminalNode* RccIRParser::TernaryExprContext::QUESTION() {
  return getToken(RccIRParser::QUESTION, 0);
}

tree::TerminalNode* RccIRParser::TernaryExprContext::COLON() {
  return getToken(RccIRParser::COLON, 0);
}

tree::TerminalNode* RccIRParser::TernaryExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::TernaryExprContext::TernaryExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::TernaryExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitTernaryExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ConvertExprContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> RccIRParser::ConvertExprContext::LPAREN() {
  return getTokens(RccIRParser::LPAREN);
}

tree::TerminalNode* RccIRParser::ConvertExprContext::LPAREN(size_t i) {
  return getToken(RccIRParser::LPAREN, i);
}

RccIRParser::TypeSpecContext* RccIRParser::ConvertExprContext::typeSpec() {
  return getRuleContext<RccIRParser::TypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> RccIRParser::ConvertExprContext::RPAREN() {
  return getTokens(RccIRParser::RPAREN);
}

tree::TerminalNode* RccIRParser::ConvertExprContext::RPAREN(size_t i) {
  return getToken(RccIRParser::RPAREN, i);
}

RccIRParser::ExprContext* RccIRParser::ConvertExprContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

RccIRParser::ConvertExprContext::ConvertExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::ConvertExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitConvertExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CallExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::CallExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::CallExprContext::LPAREN() {
  return getToken(RccIRParser::LPAREN, 0);
}

tree::TerminalNode* RccIRParser::CallExprContext::RPAREN() {
  return getToken(RccIRParser::RPAREN, 0);
}

RccIRParser::ArgListContext* RccIRParser::CallExprContext::argList() {
  return getRuleContext<RccIRParser::ArgListContext>(0);
}

RccIRParser::CallExprContext::CallExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::CallExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCallExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::AssignExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::AssignExprContext::ASSIGN() {
  return getToken(RccIRParser::ASSIGN, 0);
}

RccIRParser::ExprContext* RccIRParser::AssignExprContext::expr() {
  return getRuleContext<RccIRParser::ExprContext>(0);
}

RccIRParser::AssignExprContext::AssignExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::AssignExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitAssignExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CompoundIndexExprContext ------------------------------------------------------------------

RccIRParser::RefContext* RccIRParser::CompoundIndexExprContext::ref() {
  return getRuleContext<RccIRParser::RefContext>(0);
}

tree::TerminalNode* RccIRParser::CompoundIndexExprContext::LBRACK() {
  return getToken(RccIRParser::LBRACK, 0);
}

std::vector<RccIRParser::ExprContext *> RccIRParser::CompoundIndexExprContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::CompoundIndexExprContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

tree::TerminalNode* RccIRParser::CompoundIndexExprContext::RBRACK() {
  return getToken(RccIRParser::RBRACK, 0);
}

RccIRParser::CompoundOpContext* RccIRParser::CompoundIndexExprContext::compoundOp() {
  return getRuleContext<RccIRParser::CompoundOpContext>(0);
}

tree::TerminalNode* RccIRParser::CompoundIndexExprContext::OLDVAL_KW() {
  return getToken(RccIRParser::OLDVAL_KW, 0);
}

RccIRParser::CompoundIndexExprContext::CompoundIndexExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any RccIRParser::CompoundIndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitCompoundIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
RccIRParser::ExprContext* RccIRParser::expr() {
  ExprContext *_localctx = _tracker.createInstance<ExprContext>(_ctx, getState());
  enterRule(_localctx, 26, RccIRParser::RuleExpr);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(320);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 35, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<RccIRParser::IntLitExprContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(225);
      match(RccIRParser::NUMBER);
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<RccIRParser::FloatLitExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(226);
      match(RccIRParser::FLOAT_NUMBER);
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<RccIRParser::CompoundIndexExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(228);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccIRParser::OLDVAL_KW) {
        setState(227);
        match(RccIRParser::OLDVAL_KW);
      }
      setState(230);
      ref();
      setState(231);
      match(RccIRParser::LBRACK);
      setState(232);
      expr();
      setState(233);
      match(RccIRParser::RBRACK);
      setState(234);
      compoundOp();
      setState(235);
      expr();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<RccIRParser::CompoundAssignExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(238);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccIRParser::OLDVAL_KW) {
        setState(237);
        match(RccIRParser::OLDVAL_KW);
      }
      setState(240);
      ref();
      setState(241);
      compoundOp();
      setState(242);
      expr();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<RccIRParser::CompoundDerefExprContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(245);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccIRParser::OLDVAL_KW) {
        setState(244);
        match(RccIRParser::OLDVAL_KW);
      }
      setState(247);
      match(RccIRParser::STAR);
      setState(248);
      match(RccIRParser::LPAREN);
      setState(249);
      expr();
      setState(250);
      match(RccIRParser::RPAREN);
      setState(251);
      compoundOp();
      setState(252);
      expr();
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<RccIRParser::IndexExprContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(254);
      ref();
      setState(255);
      match(RccIRParser::LBRACK);
      setState(256);
      expr();
      setState(257);
      match(RccIRParser::RBRACK);
      setState(260);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccIRParser::ASSIGN) {
        setState(258);
        match(RccIRParser::ASSIGN);
        setState(259);
        expr();
      }
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<RccIRParser::AssignExprContext>(_localctx);
      enterOuterAlt(_localctx, 7);
      setState(262);
      ref();
      setState(263);
      match(RccIRParser::ASSIGN);
      setState(264);
      expr();
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<RccIRParser::StarExprContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(266);
      match(RccIRParser::STAR);
      setState(267);
      match(RccIRParser::LPAREN);
      setState(268);
      expr();
      setState(269);
      match(RccIRParser::RPAREN);
      setState(272);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccIRParser::ASSIGN) {
        setState(270);
        match(RccIRParser::ASSIGN);
        setState(271);
        expr();
      }
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<RccIRParser::UnaryExprContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(274);
      _la = _input->LA(1);
      if (!((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 257698037760) != 0))) {
      _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(275);
      match(RccIRParser::LPAREN);
      setState(276);
      expr();
      setState(277);
      match(RccIRParser::RPAREN);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<RccIRParser::BinaryExprContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(279);
      match(RccIRParser::LPAREN);
      setState(280);
      expr();
      setState(281);
      binOp();
      setState(282);
      expr();
      setState(283);
      match(RccIRParser::RPAREN);
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<RccIRParser::TernaryExprContext>(_localctx);
      enterOuterAlt(_localctx, 11);
      setState(285);
      match(RccIRParser::LPAREN);
      setState(286);
      expr();
      setState(287);
      match(RccIRParser::QUESTION);
      setState(288);
      expr();
      setState(289);
      match(RccIRParser::COLON);
      setState(290);
      expr();
      setState(291);
      match(RccIRParser::RPAREN);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<RccIRParser::ConvertExprContext>(_localctx);
      enterOuterAlt(_localctx, 12);
      setState(293);
      match(RccIRParser::LPAREN);
      setState(294);
      typeSpec();
      setState(295);
      match(RccIRParser::RPAREN);
      setState(296);
      match(RccIRParser::LPAREN);
      setState(297);
      expr();
      setState(298);
      match(RccIRParser::RPAREN);
      break;
    }

    case 13: {
      _localctx = _tracker.createInstance<RccIRParser::CallExprContext>(_localctx);
      enterOuterAlt(_localctx, 13);
      setState(300);
      ref();
      setState(301);
      match(RccIRParser::LPAREN);
      setState(303);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (((((_la - 22) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 22)) & 61572651218947) != 0)) {
        setState(302);
        argList();
      }
      setState(305);
      match(RccIRParser::RPAREN);
      break;
    }

    case 14: {
      _localctx = _tracker.createInstance<RccIRParser::CallPtrExprContext>(_localctx);
      enterOuterAlt(_localctx, 14);
      setState(307);
      match(RccIRParser::LPAREN);
      setState(308);
      expr();
      setState(309);
      match(RccIRParser::RPAREN);
      setState(310);
      match(RccIRParser::LPAREN);
      setState(312);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (((((_la - 22) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 22)) & 61572651218947) != 0)) {
        setState(311);
        argList();
      }
      setState(314);
      match(RccIRParser::RPAREN);
      break;
    }

    case 15: {
      _localctx = _tracker.createInstance<RccIRParser::IntrinsicExprContext>(_localctx);
      enterOuterAlt(_localctx, 15);
      setState(316);
      match(RccIRParser::IDENT);
      setState(317);
      match(RccIRParser::LPAREN);
      setState(318);
      match(RccIRParser::RPAREN);
      break;
    }

    case 16: {
      _localctx = _tracker.createInstance<RccIRParser::VarExprContext>(_localctx);
      enterOuterAlt(_localctx, 16);
      setState(319);
      ref();
      break;
    }

    default:
      break;
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ArgListContext ------------------------------------------------------------------

RccIRParser::ArgListContext::ArgListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<RccIRParser::ExprContext *> RccIRParser::ArgListContext::expr() {
  return getRuleContexts<RccIRParser::ExprContext>();
}

RccIRParser::ExprContext* RccIRParser::ArgListContext::expr(size_t i) {
  return getRuleContext<RccIRParser::ExprContext>(i);
}

std::vector<tree::TerminalNode *> RccIRParser::ArgListContext::COMMA() {
  return getTokens(RccIRParser::COMMA);
}

tree::TerminalNode* RccIRParser::ArgListContext::COMMA(size_t i) {
  return getToken(RccIRParser::COMMA, i);
}


size_t RccIRParser::ArgListContext::getRuleIndex() const {
  return RccIRParser::RuleArgList;
}


std::any RccIRParser::ArgListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitArgList(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::ArgListContext* RccIRParser::argList() {
  ArgListContext *_localctx = _tracker.createInstance<ArgListContext>(_ctx, getState());
  enterRule(_localctx, 28, RccIRParser::RuleArgList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(322);
    expr();
    setState(327);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == RccIRParser::COMMA) {
      setState(323);
      match(RccIRParser::COMMA);
      setState(324);
      expr();
      setState(329);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BinOpContext ------------------------------------------------------------------

RccIRParser::BinOpContext::BinOpContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccIRParser::BinOpContext::PLUS() {
  return getToken(RccIRParser::PLUS, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::MINUS() {
  return getToken(RccIRParser::MINUS, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::STAR() {
  return getToken(RccIRParser::STAR, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::SLASH() {
  return getToken(RccIRParser::SLASH, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::PERCENT() {
  return getToken(RccIRParser::PERCENT, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::SHL() {
  return getToken(RccIRParser::SHL, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::SHR() {
  return getToken(RccIRParser::SHR, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::EQ() {
  return getToken(RccIRParser::EQ, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::NE() {
  return getToken(RccIRParser::NE, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::LT() {
  return getToken(RccIRParser::LT, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::LE() {
  return getToken(RccIRParser::LE, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::GT() {
  return getToken(RccIRParser::GT, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::GE() {
  return getToken(RccIRParser::GE, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::AMP() {
  return getToken(RccIRParser::AMP, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::CARET() {
  return getToken(RccIRParser::CARET, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::PIPE() {
  return getToken(RccIRParser::PIPE, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::ANDAND() {
  return getToken(RccIRParser::ANDAND, 0);
}

tree::TerminalNode* RccIRParser::BinOpContext::OROR() {
  return getToken(RccIRParser::OROR, 0);
}


size_t RccIRParser::BinOpContext::getRuleIndex() const {
  return RccIRParser::RuleBinOp;
}


std::any RccIRParser::BinOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccIRParserVisitor*>(visitor))
    return parserVisitor->visitBinOp(this);
  else
    return visitor->visitChildren(this);
}

RccIRParser::BinOpContext* RccIRParser::binOp() {
  BinOpContext *_localctx = _tracker.createInstance<BinOpContext>(_ctx, getState());
  enterRule(_localctx, 30, RccIRParser::RuleBinOp);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(330);
    _la = _input->LA(1);
    if (!((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 9006984506376192) != 0))) {
    _errHandler->recoverInline(this);
    }
    else {
      _errHandler->reportMatch(this);
      consume();
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

void RccIRParser::initialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  rccirparserParserInitialize();
#else
  ::antlr4::internal::call_once(rccirparserParserOnceFlag, rccirparserParserInitialize);
#endif
}
