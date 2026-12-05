
// Generated from KParser.g4 by ANTLR 4.13.2


#include "KParserVisitor.h"

#include "KParser.h"


using namespace antlrcpp;

using namespace antlr4;

namespace {

struct KParserStaticData final {
  KParserStaticData(std::vector<std::string> ruleNames,
                        std::vector<std::string> literalNames,
                        std::vector<std::string> symbolicNames)
      : ruleNames(std::move(ruleNames)), literalNames(std::move(literalNames)),
        symbolicNames(std::move(symbolicNames)),
        vocabulary(this->literalNames, this->symbolicNames) {}

  KParserStaticData(const KParserStaticData&) = delete;
  KParserStaticData(KParserStaticData&&) = delete;
  KParserStaticData& operator=(const KParserStaticData&) = delete;
  KParserStaticData& operator=(KParserStaticData&&) = delete;

  std::vector<antlr4::dfa::DFA> decisionToDFA;
  antlr4::atn::PredictionContextCache sharedContextCache;
  const std::vector<std::string> ruleNames;
  const std::vector<std::string> literalNames;
  const std::vector<std::string> symbolicNames;
  const antlr4::dfa::Vocabulary vocabulary;
  antlr4::atn::SerializedATNView serializedATN;
  std::unique_ptr<antlr4::atn::ATN> atn;
};

::antlr4::internal::OnceFlag kparserParserOnceFlag;
#if ANTLR4_USE_THREAD_LOCAL_CACHE
static thread_local
#endif
std::unique_ptr<KParserStaticData> kparserParserStaticData = nullptr;

void kparserParserInitialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  if (kparserParserStaticData != nullptr) {
    return;
  }
#else
  assert(kparserParserStaticData == nullptr);
#endif
  auto staticData = std::make_unique<KParserStaticData>(
    std::vector<std::string>{
      "program", "externalDecl", "classDecl", "typeParams", "classMember", 
      "declaration", "initDeclarator", "initializer", "arrayInit", "declarator", 
      "typeSpec", "functionDef", "type", "typeArgs", "returnType", "paramList", 
      "param", "block", "blockItem", "statement", "ifStmt", "expr", "assignExpr", 
      "assignOp", "ternary", "binary", "unary", "postfix", "postfixOp", 
      "argList", "primary", "typeName"
    },
    std::vector<std::string>{
      "", "'class'", "'int8'", "'int16'", "'int32'", "'int64'", "'void'", 
      "'if'", "'else'", "'return'", "'sizeof'", "'this'", "'('", "')'", 
      "'['", "']'", "'{'", "'}'", "';'", "','", "'.'", "'='", "'*'", "'-'", 
      "'!'", "'~'", "'/'", "'%'", "'+'", "'<='", "'>='", "'<'", "'>'", "'=='", 
      "'!='", "'&&'", "'||'", "'+='", "'-='", "'*='", "'/='", "'%='", "'++'", 
      "'--'", "'\\u003F'", "':'"
    },
    std::vector<std::string>{
      "", "CLASS_KW", "INT8_KW", "INT16_KW", "INT32_KW", "INT64_KW", "VOID_KW", 
      "IF_KW", "ELSE_KW", "RETURN_KW", "SIZEOF_KW", "THIS_KW", "LPAREN", 
      "RPAREN", "LBRACK", "RBRACK", "LBRACE", "RBRACE", "SEMI", "COMMA", 
      "DOT", "ASSIGN", "STAR", "MINUS", "BANG", "TILDE", "SLASH", "PERCENT", 
      "PLUS", "LE", "GE", "LT", "GT", "EQ", "NE", "ANDAND", "OROR", "PLUSEQ", 
      "MINUSEQ", "STAREQ", "SLASHEQ", "PERCENTEQ", "INC", "DEC", "QUESTION", 
      "COLON", "Identifier", "IntLiteral", "LineComment", "BlockComment", 
      "Whitespace"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,1,50,338,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,2,16,7,16,2,17,7,17,2,18,7,18,2,19,7,19,2,20,7,20,2,21,7,
  	21,2,22,7,22,2,23,7,23,2,24,7,24,2,25,7,25,2,26,7,26,2,27,7,27,2,28,7,
  	28,2,29,7,29,2,30,7,30,2,31,7,31,1,0,5,0,66,8,0,10,0,12,0,69,9,0,1,0,
  	1,0,1,1,1,1,1,1,3,1,76,8,1,1,2,1,2,1,2,3,2,81,8,2,1,2,1,2,5,2,85,8,2,
  	10,2,12,2,88,9,2,1,2,1,2,1,2,1,3,1,3,1,3,1,3,5,3,97,8,3,10,3,12,3,100,
  	9,3,1,3,1,3,1,4,1,4,3,4,106,8,4,1,5,1,5,1,5,1,5,5,5,112,8,5,10,5,12,5,
  	115,9,5,1,5,1,5,1,6,1,6,1,6,3,6,122,8,6,1,7,1,7,3,7,126,8,7,1,8,1,8,1,
  	8,1,8,5,8,132,8,8,10,8,12,8,135,9,8,1,8,1,8,1,9,1,9,1,9,3,9,142,8,9,1,
  	9,3,9,145,8,9,1,10,1,10,1,11,1,11,1,11,1,11,3,11,153,8,11,1,11,1,11,1,
  	11,1,12,1,12,1,12,3,12,161,8,12,3,12,163,8,12,1,13,1,13,1,13,1,13,5,13,
  	169,8,13,10,13,12,13,172,9,13,1,13,1,13,1,14,1,14,3,14,178,8,14,1,15,
  	1,15,1,15,1,15,5,15,184,8,15,10,15,12,15,187,9,15,3,15,189,8,15,1,16,
  	1,16,1,16,1,17,1,17,5,17,196,8,17,10,17,12,17,199,9,17,1,17,1,17,1,18,
  	1,18,3,18,205,8,18,1,19,1,19,1,19,1,19,3,19,211,8,19,1,19,1,19,3,19,215,
  	8,19,1,19,3,19,218,8,19,1,20,1,20,1,20,1,20,1,20,1,20,1,20,3,20,227,8,
  	20,1,21,1,21,1,21,5,21,232,8,21,10,21,12,21,235,9,21,1,22,1,22,1,22,1,
  	22,1,22,3,22,242,8,22,1,23,1,23,1,24,1,24,1,24,1,24,1,24,1,24,3,24,252,
  	8,24,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,
  	1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,5,25,275,8,25,10,25,12,25,278,
  	9,25,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,
  	1,26,1,26,3,26,295,8,26,1,27,1,27,5,27,299,8,27,10,27,12,27,302,9,27,
  	1,28,1,28,1,28,1,28,1,28,1,28,1,28,1,28,3,28,312,8,28,1,28,1,28,1,28,
  	3,28,317,8,28,1,29,1,29,1,29,5,29,322,8,29,10,29,12,29,325,9,29,1,30,
  	1,30,1,30,1,30,1,30,1,30,1,30,3,30,334,8,30,1,31,1,31,1,31,0,1,50,32,
  	0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48,
  	50,52,54,56,58,60,62,0,7,1,0,2,5,2,0,21,21,37,41,2,0,22,22,26,27,2,0,
  	23,23,28,28,1,0,29,32,1,0,33,34,3,0,23,25,28,28,42,43,356,0,67,1,0,0,
  	0,2,75,1,0,0,0,4,77,1,0,0,0,6,92,1,0,0,0,8,105,1,0,0,0,10,107,1,0,0,0,
  	12,118,1,0,0,0,14,125,1,0,0,0,16,127,1,0,0,0,18,138,1,0,0,0,20,146,1,
  	0,0,0,22,148,1,0,0,0,24,162,1,0,0,0,26,164,1,0,0,0,28,177,1,0,0,0,30,
  	188,1,0,0,0,32,190,1,0,0,0,34,193,1,0,0,0,36,204,1,0,0,0,38,217,1,0,0,
  	0,40,219,1,0,0,0,42,228,1,0,0,0,44,241,1,0,0,0,46,243,1,0,0,0,48,245,
  	1,0,0,0,50,253,1,0,0,0,52,294,1,0,0,0,54,296,1,0,0,0,56,316,1,0,0,0,58,
  	318,1,0,0,0,60,333,1,0,0,0,62,335,1,0,0,0,64,66,3,2,1,0,65,64,1,0,0,0,
  	66,69,1,0,0,0,67,65,1,0,0,0,67,68,1,0,0,0,68,70,1,0,0,0,69,67,1,0,0,0,
  	70,71,5,0,0,1,71,1,1,0,0,0,72,76,3,4,2,0,73,76,3,22,11,0,74,76,3,10,5,
  	0,75,72,1,0,0,0,75,73,1,0,0,0,75,74,1,0,0,0,76,3,1,0,0,0,77,78,5,1,0,
  	0,78,80,5,46,0,0,79,81,3,6,3,0,80,79,1,0,0,0,80,81,1,0,0,0,81,82,1,0,
  	0,0,82,86,5,16,0,0,83,85,3,8,4,0,84,83,1,0,0,0,85,88,1,0,0,0,86,84,1,
  	0,0,0,86,87,1,0,0,0,87,89,1,0,0,0,88,86,1,0,0,0,89,90,5,17,0,0,90,91,
  	5,18,0,0,91,5,1,0,0,0,92,93,5,31,0,0,93,98,5,46,0,0,94,95,5,19,0,0,95,
  	97,5,46,0,0,96,94,1,0,0,0,97,100,1,0,0,0,98,96,1,0,0,0,98,99,1,0,0,0,
  	99,101,1,0,0,0,100,98,1,0,0,0,101,102,5,32,0,0,102,7,1,0,0,0,103,106,
  	3,22,11,0,104,106,3,10,5,0,105,103,1,0,0,0,105,104,1,0,0,0,106,9,1,0,
  	0,0,107,108,3,24,12,0,108,113,3,12,6,0,109,110,5,19,0,0,110,112,3,12,
  	6,0,111,109,1,0,0,0,112,115,1,0,0,0,113,111,1,0,0,0,113,114,1,0,0,0,114,
  	116,1,0,0,0,115,113,1,0,0,0,116,117,5,18,0,0,117,11,1,0,0,0,118,121,3,
  	18,9,0,119,120,5,21,0,0,120,122,3,14,7,0,121,119,1,0,0,0,121,122,1,0,
  	0,0,122,13,1,0,0,0,123,126,3,44,22,0,124,126,3,16,8,0,125,123,1,0,0,0,
  	125,124,1,0,0,0,126,15,1,0,0,0,127,128,5,14,0,0,128,133,3,44,22,0,129,
  	130,5,19,0,0,130,132,3,44,22,0,131,129,1,0,0,0,132,135,1,0,0,0,133,131,
  	1,0,0,0,133,134,1,0,0,0,134,136,1,0,0,0,135,133,1,0,0,0,136,137,5,15,
  	0,0,137,17,1,0,0,0,138,144,5,46,0,0,139,141,5,14,0,0,140,142,5,47,0,0,
  	141,140,1,0,0,0,141,142,1,0,0,0,142,143,1,0,0,0,143,145,5,15,0,0,144,
  	139,1,0,0,0,144,145,1,0,0,0,145,19,1,0,0,0,146,147,7,0,0,0,147,21,1,0,
  	0,0,148,149,3,28,14,0,149,150,5,46,0,0,150,152,5,12,0,0,151,153,3,30,
  	15,0,152,151,1,0,0,0,152,153,1,0,0,0,153,154,1,0,0,0,154,155,5,13,0,0,
  	155,156,3,34,17,0,156,23,1,0,0,0,157,163,3,20,10,0,158,160,5,46,0,0,159,
  	161,3,26,13,0,160,159,1,0,0,0,160,161,1,0,0,0,161,163,1,0,0,0,162,157,
  	1,0,0,0,162,158,1,0,0,0,163,25,1,0,0,0,164,165,5,31,0,0,165,170,3,24,
  	12,0,166,167,5,19,0,0,167,169,3,24,12,0,168,166,1,0,0,0,169,172,1,0,0,
  	0,170,168,1,0,0,0,170,171,1,0,0,0,171,173,1,0,0,0,172,170,1,0,0,0,173,
  	174,5,32,0,0,174,27,1,0,0,0,175,178,3,24,12,0,176,178,5,6,0,0,177,175,
  	1,0,0,0,177,176,1,0,0,0,178,29,1,0,0,0,179,189,5,6,0,0,180,185,3,32,16,
  	0,181,182,5,19,0,0,182,184,3,32,16,0,183,181,1,0,0,0,184,187,1,0,0,0,
  	185,183,1,0,0,0,185,186,1,0,0,0,186,189,1,0,0,0,187,185,1,0,0,0,188,179,
  	1,0,0,0,188,180,1,0,0,0,189,31,1,0,0,0,190,191,3,24,12,0,191,192,3,18,
  	9,0,192,33,1,0,0,0,193,197,5,16,0,0,194,196,3,36,18,0,195,194,1,0,0,0,
  	196,199,1,0,0,0,197,195,1,0,0,0,197,198,1,0,0,0,198,200,1,0,0,0,199,197,
  	1,0,0,0,200,201,5,17,0,0,201,35,1,0,0,0,202,205,3,10,5,0,203,205,3,38,
  	19,0,204,202,1,0,0,0,204,203,1,0,0,0,205,37,1,0,0,0,206,218,3,34,17,0,
  	207,218,3,40,20,0,208,210,5,9,0,0,209,211,3,42,21,0,210,209,1,0,0,0,210,
  	211,1,0,0,0,211,212,1,0,0,0,212,218,5,18,0,0,213,215,3,42,21,0,214,213,
  	1,0,0,0,214,215,1,0,0,0,215,216,1,0,0,0,216,218,5,18,0,0,217,206,1,0,
  	0,0,217,207,1,0,0,0,217,208,1,0,0,0,217,214,1,0,0,0,218,39,1,0,0,0,219,
  	220,5,7,0,0,220,221,5,12,0,0,221,222,3,42,21,0,222,223,5,13,0,0,223,226,
  	3,38,19,0,224,225,5,8,0,0,225,227,3,38,19,0,226,224,1,0,0,0,226,227,1,
  	0,0,0,227,41,1,0,0,0,228,233,3,44,22,0,229,230,5,19,0,0,230,232,3,44,
  	22,0,231,229,1,0,0,0,232,235,1,0,0,0,233,231,1,0,0,0,233,234,1,0,0,0,
  	234,43,1,0,0,0,235,233,1,0,0,0,236,237,3,52,26,0,237,238,3,46,23,0,238,
  	239,3,44,22,0,239,242,1,0,0,0,240,242,3,48,24,0,241,236,1,0,0,0,241,240,
  	1,0,0,0,242,45,1,0,0,0,243,244,7,1,0,0,244,47,1,0,0,0,245,251,3,50,25,
  	0,246,247,5,44,0,0,247,248,3,42,21,0,248,249,5,45,0,0,249,250,3,48,24,
  	0,250,252,1,0,0,0,251,246,1,0,0,0,251,252,1,0,0,0,252,49,1,0,0,0,253,
  	254,6,25,-1,0,254,255,3,52,26,0,255,276,1,0,0,0,256,257,10,7,0,0,257,
  	258,7,2,0,0,258,275,3,50,25,8,259,260,10,6,0,0,260,261,7,3,0,0,261,275,
  	3,50,25,7,262,263,10,5,0,0,263,264,7,4,0,0,264,275,3,50,25,6,265,266,
  	10,4,0,0,266,267,7,5,0,0,267,275,3,50,25,5,268,269,10,3,0,0,269,270,5,
  	35,0,0,270,275,3,50,25,4,271,272,10,2,0,0,272,273,5,36,0,0,273,275,3,
  	50,25,3,274,256,1,0,0,0,274,259,1,0,0,0,274,262,1,0,0,0,274,265,1,0,0,
  	0,274,268,1,0,0,0,274,271,1,0,0,0,275,278,1,0,0,0,276,274,1,0,0,0,276,
  	277,1,0,0,0,277,51,1,0,0,0,278,276,1,0,0,0,279,280,7,6,0,0,280,295,3,
  	52,26,0,281,282,5,10,0,0,282,283,5,12,0,0,283,284,3,62,31,0,284,285,5,
  	13,0,0,285,295,1,0,0,0,286,287,5,10,0,0,287,295,3,52,26,0,288,289,5,12,
  	0,0,289,290,3,62,31,0,290,291,5,13,0,0,291,292,3,52,26,0,292,295,1,0,
  	0,0,293,295,3,54,27,0,294,279,1,0,0,0,294,281,1,0,0,0,294,286,1,0,0,0,
  	294,288,1,0,0,0,294,293,1,0,0,0,295,53,1,0,0,0,296,300,3,60,30,0,297,
  	299,3,56,28,0,298,297,1,0,0,0,299,302,1,0,0,0,300,298,1,0,0,0,300,301,
  	1,0,0,0,301,55,1,0,0,0,302,300,1,0,0,0,303,304,5,14,0,0,304,305,3,42,
  	21,0,305,306,5,15,0,0,306,317,1,0,0,0,307,308,5,20,0,0,308,317,5,46,0,
  	0,309,311,5,12,0,0,310,312,3,58,29,0,311,310,1,0,0,0,311,312,1,0,0,0,
  	312,313,1,0,0,0,313,317,5,13,0,0,314,317,5,42,0,0,315,317,5,43,0,0,316,
  	303,1,0,0,0,316,307,1,0,0,0,316,309,1,0,0,0,316,314,1,0,0,0,316,315,1,
  	0,0,0,317,57,1,0,0,0,318,323,3,44,22,0,319,320,5,19,0,0,320,322,3,44,
  	22,0,321,319,1,0,0,0,322,325,1,0,0,0,323,321,1,0,0,0,323,324,1,0,0,0,
  	324,59,1,0,0,0,325,323,1,0,0,0,326,334,5,11,0,0,327,334,5,46,0,0,328,
  	334,5,47,0,0,329,330,5,12,0,0,330,331,3,42,21,0,331,332,5,13,0,0,332,
  	334,1,0,0,0,333,326,1,0,0,0,333,327,1,0,0,0,333,328,1,0,0,0,333,329,1,
  	0,0,0,334,61,1,0,0,0,335,336,3,20,10,0,336,63,1,0,0,0,36,67,75,80,86,
  	98,105,113,121,125,133,141,144,152,160,162,170,177,185,188,197,204,210,
  	214,217,226,233,241,251,274,276,294,300,311,316,323,333
  };
  staticData->serializedATN = antlr4::atn::SerializedATNView(serializedATNSegment, sizeof(serializedATNSegment) / sizeof(serializedATNSegment[0]));

  antlr4::atn::ATNDeserializer deserializer;
  staticData->atn = deserializer.deserialize(staticData->serializedATN);

  const size_t count = staticData->atn->getNumberOfDecisions();
  staticData->decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) { 
    staticData->decisionToDFA.emplace_back(staticData->atn->getDecisionState(i), i);
  }
  kparserParserStaticData = std::move(staticData);
}

}

KParser::KParser(TokenStream *input) : KParser(input, antlr4::atn::ParserATNSimulatorOptions()) {}

KParser::KParser(TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options) : Parser(input) {
  KParser::initialize();
  _interpreter = new atn::ParserATNSimulator(this, *kparserParserStaticData->atn, kparserParserStaticData->decisionToDFA, kparserParserStaticData->sharedContextCache, options);
}

KParser::~KParser() {
  delete _interpreter;
}

const atn::ATN& KParser::getATN() const {
  return *kparserParserStaticData->atn;
}

std::string KParser::getGrammarFileName() const {
  return "KParser.g4";
}

const std::vector<std::string>& KParser::getRuleNames() const {
  return kparserParserStaticData->ruleNames;
}

const dfa::Vocabulary& KParser::getVocabulary() const {
  return kparserParserStaticData->vocabulary;
}

antlr4::atn::SerializedATNView KParser::getSerializedATN() const {
  return kparserParserStaticData->serializedATN;
}


//----------------- ProgramContext ------------------------------------------------------------------

KParser::ProgramContext::ProgramContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::ProgramContext::EOF() {
  return getToken(KParser::EOF, 0);
}

std::vector<KParser::ExternalDeclContext *> KParser::ProgramContext::externalDecl() {
  return getRuleContexts<KParser::ExternalDeclContext>();
}

KParser::ExternalDeclContext* KParser::ProgramContext::externalDecl(size_t i) {
  return getRuleContext<KParser::ExternalDeclContext>(i);
}


size_t KParser::ProgramContext::getRuleIndex() const {
  return KParser::RuleProgram;
}


std::any KParser::ProgramContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitProgram(this);
  else
    return visitor->visitChildren(this);
}

KParser::ProgramContext* KParser::program() {
  ProgramContext *_localctx = _tracker.createInstance<ProgramContext>(_ctx, getState());
  enterRule(_localctx, 0, KParser::RuleProgram);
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
    setState(67);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177790) != 0)) {
      setState(64);
      externalDecl();
      setState(69);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(70);
    match(KParser::EOF);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExternalDeclContext ------------------------------------------------------------------

KParser::ExternalDeclContext::ExternalDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::ClassDeclContext* KParser::ExternalDeclContext::classDecl() {
  return getRuleContext<KParser::ClassDeclContext>(0);
}

KParser::FunctionDefContext* KParser::ExternalDeclContext::functionDef() {
  return getRuleContext<KParser::FunctionDefContext>(0);
}

KParser::DeclarationContext* KParser::ExternalDeclContext::declaration() {
  return getRuleContext<KParser::DeclarationContext>(0);
}


size_t KParser::ExternalDeclContext::getRuleIndex() const {
  return KParser::RuleExternalDecl;
}


std::any KParser::ExternalDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitExternalDecl(this);
  else
    return visitor->visitChildren(this);
}

KParser::ExternalDeclContext* KParser::externalDecl() {
  ExternalDeclContext *_localctx = _tracker.createInstance<ExternalDeclContext>(_ctx, getState());
  enterRule(_localctx, 2, KParser::RuleExternalDecl);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(75);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 1, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(72);
      classDecl();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(73);
      functionDef();
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(74);
      declaration();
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

//----------------- ClassDeclContext ------------------------------------------------------------------

KParser::ClassDeclContext::ClassDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::ClassDeclContext::CLASS_KW() {
  return getToken(KParser::CLASS_KW, 0);
}

tree::TerminalNode* KParser::ClassDeclContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

tree::TerminalNode* KParser::ClassDeclContext::LBRACE() {
  return getToken(KParser::LBRACE, 0);
}

tree::TerminalNode* KParser::ClassDeclContext::RBRACE() {
  return getToken(KParser::RBRACE, 0);
}

tree::TerminalNode* KParser::ClassDeclContext::SEMI() {
  return getToken(KParser::SEMI, 0);
}

KParser::TypeParamsContext* KParser::ClassDeclContext::typeParams() {
  return getRuleContext<KParser::TypeParamsContext>(0);
}

std::vector<KParser::ClassMemberContext *> KParser::ClassDeclContext::classMember() {
  return getRuleContexts<KParser::ClassMemberContext>();
}

KParser::ClassMemberContext* KParser::ClassDeclContext::classMember(size_t i) {
  return getRuleContext<KParser::ClassMemberContext>(i);
}


size_t KParser::ClassDeclContext::getRuleIndex() const {
  return KParser::RuleClassDecl;
}


std::any KParser::ClassDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitClassDecl(this);
  else
    return visitor->visitChildren(this);
}

KParser::ClassDeclContext* KParser::classDecl() {
  ClassDeclContext *_localctx = _tracker.createInstance<ClassDeclContext>(_ctx, getState());
  enterRule(_localctx, 4, KParser::RuleClassDecl);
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
    setState(77);
    match(KParser::CLASS_KW);
    setState(78);
    match(KParser::Identifier);
    setState(80);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LT) {
      setState(79);
      typeParams();
    }
    setState(82);
    match(KParser::LBRACE);
    setState(86);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(83);
      classMember();
      setState(88);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(89);
    match(KParser::RBRACE);
    setState(90);
    match(KParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeParamsContext ------------------------------------------------------------------

KParser::TypeParamsContext::TypeParamsContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::TypeParamsContext::LT() {
  return getToken(KParser::LT, 0);
}

std::vector<tree::TerminalNode *> KParser::TypeParamsContext::Identifier() {
  return getTokens(KParser::Identifier);
}

tree::TerminalNode* KParser::TypeParamsContext::Identifier(size_t i) {
  return getToken(KParser::Identifier, i);
}

tree::TerminalNode* KParser::TypeParamsContext::GT() {
  return getToken(KParser::GT, 0);
}

std::vector<tree::TerminalNode *> KParser::TypeParamsContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::TypeParamsContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::TypeParamsContext::getRuleIndex() const {
  return KParser::RuleTypeParams;
}


std::any KParser::TypeParamsContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitTypeParams(this);
  else
    return visitor->visitChildren(this);
}

KParser::TypeParamsContext* KParser::typeParams() {
  TypeParamsContext *_localctx = _tracker.createInstance<TypeParamsContext>(_ctx, getState());
  enterRule(_localctx, 6, KParser::RuleTypeParams);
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
    setState(92);
    match(KParser::LT);
    setState(93);
    match(KParser::Identifier);
    setState(98);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(94);
      match(KParser::COMMA);
      setState(95);
      match(KParser::Identifier);
      setState(100);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(101);
    match(KParser::GT);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ClassMemberContext ------------------------------------------------------------------

KParser::ClassMemberContext::ClassMemberContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::FunctionDefContext* KParser::ClassMemberContext::functionDef() {
  return getRuleContext<KParser::FunctionDefContext>(0);
}

KParser::DeclarationContext* KParser::ClassMemberContext::declaration() {
  return getRuleContext<KParser::DeclarationContext>(0);
}


size_t KParser::ClassMemberContext::getRuleIndex() const {
  return KParser::RuleClassMember;
}


std::any KParser::ClassMemberContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitClassMember(this);
  else
    return visitor->visitChildren(this);
}

KParser::ClassMemberContext* KParser::classMember() {
  ClassMemberContext *_localctx = _tracker.createInstance<ClassMemberContext>(_ctx, getState());
  enterRule(_localctx, 8, KParser::RuleClassMember);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(105);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 5, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(103);
      functionDef();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(104);
      declaration();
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

//----------------- DeclarationContext ------------------------------------------------------------------

KParser::DeclarationContext::DeclarationContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::TypeContext* KParser::DeclarationContext::type() {
  return getRuleContext<KParser::TypeContext>(0);
}

std::vector<KParser::InitDeclaratorContext *> KParser::DeclarationContext::initDeclarator() {
  return getRuleContexts<KParser::InitDeclaratorContext>();
}

KParser::InitDeclaratorContext* KParser::DeclarationContext::initDeclarator(size_t i) {
  return getRuleContext<KParser::InitDeclaratorContext>(i);
}

tree::TerminalNode* KParser::DeclarationContext::SEMI() {
  return getToken(KParser::SEMI, 0);
}

std::vector<tree::TerminalNode *> KParser::DeclarationContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::DeclarationContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::DeclarationContext::getRuleIndex() const {
  return KParser::RuleDeclaration;
}


std::any KParser::DeclarationContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitDeclaration(this);
  else
    return visitor->visitChildren(this);
}

KParser::DeclarationContext* KParser::declaration() {
  DeclarationContext *_localctx = _tracker.createInstance<DeclarationContext>(_ctx, getState());
  enterRule(_localctx, 10, KParser::RuleDeclaration);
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
    setState(107);
    type();
    setState(108);
    initDeclarator();
    setState(113);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(109);
      match(KParser::COMMA);
      setState(110);
      initDeclarator();
      setState(115);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(116);
    match(KParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- InitDeclaratorContext ------------------------------------------------------------------

KParser::InitDeclaratorContext::InitDeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::DeclaratorContext* KParser::InitDeclaratorContext::declarator() {
  return getRuleContext<KParser::DeclaratorContext>(0);
}

tree::TerminalNode* KParser::InitDeclaratorContext::ASSIGN() {
  return getToken(KParser::ASSIGN, 0);
}

KParser::InitializerContext* KParser::InitDeclaratorContext::initializer() {
  return getRuleContext<KParser::InitializerContext>(0);
}


size_t KParser::InitDeclaratorContext::getRuleIndex() const {
  return KParser::RuleInitDeclarator;
}


std::any KParser::InitDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitInitDeclarator(this);
  else
    return visitor->visitChildren(this);
}

KParser::InitDeclaratorContext* KParser::initDeclarator() {
  InitDeclaratorContext *_localctx = _tracker.createInstance<InitDeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 12, KParser::RuleInitDeclarator);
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
    setState(118);
    declarator();
    setState(121);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::ASSIGN) {
      setState(119);
      match(KParser::ASSIGN);
      setState(120);
      initializer();
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- InitializerContext ------------------------------------------------------------------

KParser::InitializerContext::InitializerContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::AssignExprContext* KParser::InitializerContext::assignExpr() {
  return getRuleContext<KParser::AssignExprContext>(0);
}

KParser::ArrayInitContext* KParser::InitializerContext::arrayInit() {
  return getRuleContext<KParser::ArrayInitContext>(0);
}


size_t KParser::InitializerContext::getRuleIndex() const {
  return KParser::RuleInitializer;
}


std::any KParser::InitializerContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitInitializer(this);
  else
    return visitor->visitChildren(this);
}

KParser::InitializerContext* KParser::initializer() {
  InitializerContext *_localctx = _tracker.createInstance<InitializerContext>(_ctx, getState());
  enterRule(_localctx, 14, KParser::RuleInitializer);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(125);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::SIZEOF_KW:
      case KParser::THIS_KW:
      case KParser::LPAREN:
      case KParser::MINUS:
      case KParser::BANG:
      case KParser::TILDE:
      case KParser::PLUS:
      case KParser::INC:
      case KParser::DEC:
      case KParser::Identifier:
      case KParser::IntLiteral: {
        enterOuterAlt(_localctx, 1);
        setState(123);
        assignExpr();
        break;
      }

      case KParser::LBRACK: {
        enterOuterAlt(_localctx, 2);
        setState(124);
        arrayInit();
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

//----------------- ArrayInitContext ------------------------------------------------------------------

KParser::ArrayInitContext::ArrayInitContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::ArrayInitContext::LBRACK() {
  return getToken(KParser::LBRACK, 0);
}

std::vector<KParser::AssignExprContext *> KParser::ArrayInitContext::assignExpr() {
  return getRuleContexts<KParser::AssignExprContext>();
}

KParser::AssignExprContext* KParser::ArrayInitContext::assignExpr(size_t i) {
  return getRuleContext<KParser::AssignExprContext>(i);
}

tree::TerminalNode* KParser::ArrayInitContext::RBRACK() {
  return getToken(KParser::RBRACK, 0);
}

std::vector<tree::TerminalNode *> KParser::ArrayInitContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::ArrayInitContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::ArrayInitContext::getRuleIndex() const {
  return KParser::RuleArrayInit;
}


std::any KParser::ArrayInitContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitArrayInit(this);
  else
    return visitor->visitChildren(this);
}

KParser::ArrayInitContext* KParser::arrayInit() {
  ArrayInitContext *_localctx = _tracker.createInstance<ArrayInitContext>(_ctx, getState());
  enterRule(_localctx, 16, KParser::RuleArrayInit);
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
    setState(127);
    match(KParser::LBRACK);
    setState(128);
    assignExpr();
    setState(133);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(129);
      match(KParser::COMMA);
      setState(130);
      assignExpr();
      setState(135);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(136);
    match(KParser::RBRACK);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- DeclaratorContext ------------------------------------------------------------------

KParser::DeclaratorContext::DeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::DeclaratorContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

tree::TerminalNode* KParser::DeclaratorContext::LBRACK() {
  return getToken(KParser::LBRACK, 0);
}

tree::TerminalNode* KParser::DeclaratorContext::RBRACK() {
  return getToken(KParser::RBRACK, 0);
}

tree::TerminalNode* KParser::DeclaratorContext::IntLiteral() {
  return getToken(KParser::IntLiteral, 0);
}


size_t KParser::DeclaratorContext::getRuleIndex() const {
  return KParser::RuleDeclarator;
}


std::any KParser::DeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitDeclarator(this);
  else
    return visitor->visitChildren(this);
}

KParser::DeclaratorContext* KParser::declarator() {
  DeclaratorContext *_localctx = _tracker.createInstance<DeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 18, KParser::RuleDeclarator);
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
    setState(138);
    match(KParser::Identifier);
    setState(144);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LBRACK) {
      setState(139);
      match(KParser::LBRACK);
      setState(141);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == KParser::IntLiteral) {
        setState(140);
        match(KParser::IntLiteral);
      }
      setState(143);
      match(KParser::RBRACK);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeSpecContext ------------------------------------------------------------------

KParser::TypeSpecContext::TypeSpecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::TypeSpecContext::INT8_KW() {
  return getToken(KParser::INT8_KW, 0);
}

tree::TerminalNode* KParser::TypeSpecContext::INT16_KW() {
  return getToken(KParser::INT16_KW, 0);
}

tree::TerminalNode* KParser::TypeSpecContext::INT32_KW() {
  return getToken(KParser::INT32_KW, 0);
}

tree::TerminalNode* KParser::TypeSpecContext::INT64_KW() {
  return getToken(KParser::INT64_KW, 0);
}


size_t KParser::TypeSpecContext::getRuleIndex() const {
  return KParser::RuleTypeSpec;
}


std::any KParser::TypeSpecContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitTypeSpec(this);
  else
    return visitor->visitChildren(this);
}

KParser::TypeSpecContext* KParser::typeSpec() {
  TypeSpecContext *_localctx = _tracker.createInstance<TypeSpecContext>(_ctx, getState());
  enterRule(_localctx, 20, KParser::RuleTypeSpec);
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
    setState(146);
    _la = _input->LA(1);
    if (!((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 60) != 0))) {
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

//----------------- FunctionDefContext ------------------------------------------------------------------

KParser::FunctionDefContext::FunctionDefContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::ReturnTypeContext* KParser::FunctionDefContext::returnType() {
  return getRuleContext<KParser::ReturnTypeContext>(0);
}

tree::TerminalNode* KParser::FunctionDefContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

tree::TerminalNode* KParser::FunctionDefContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

tree::TerminalNode* KParser::FunctionDefContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

KParser::BlockContext* KParser::FunctionDefContext::block() {
  return getRuleContext<KParser::BlockContext>(0);
}

KParser::ParamListContext* KParser::FunctionDefContext::paramList() {
  return getRuleContext<KParser::ParamListContext>(0);
}


size_t KParser::FunctionDefContext::getRuleIndex() const {
  return KParser::RuleFunctionDef;
}


std::any KParser::FunctionDefContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitFunctionDef(this);
  else
    return visitor->visitChildren(this);
}

KParser::FunctionDefContext* KParser::functionDef() {
  FunctionDefContext *_localctx = _tracker.createInstance<FunctionDefContext>(_ctx, getState());
  enterRule(_localctx, 22, KParser::RuleFunctionDef);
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
    setState(148);
    returnType();
    setState(149);
    match(KParser::Identifier);
    setState(150);
    match(KParser::LPAREN);
    setState(152);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(151);
      paramList();
    }
    setState(154);
    match(KParser::RPAREN);
    setState(155);
    block();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeContext ------------------------------------------------------------------

KParser::TypeContext::TypeContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::TypeContext::getRuleIndex() const {
  return KParser::RuleType;
}

void KParser::TypeContext::copyFrom(TypeContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- NamedTypeContext ------------------------------------------------------------------

tree::TerminalNode* KParser::NamedTypeContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

KParser::TypeArgsContext* KParser::NamedTypeContext::typeArgs() {
  return getRuleContext<KParser::TypeArgsContext>(0);
}

KParser::NamedTypeContext::NamedTypeContext(TypeContext *ctx) { copyFrom(ctx); }


std::any KParser::NamedTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitNamedType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ScalarTypeContext ------------------------------------------------------------------

KParser::TypeSpecContext* KParser::ScalarTypeContext::typeSpec() {
  return getRuleContext<KParser::TypeSpecContext>(0);
}

KParser::ScalarTypeContext::ScalarTypeContext(TypeContext *ctx) { copyFrom(ctx); }


std::any KParser::ScalarTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitScalarType(this);
  else
    return visitor->visitChildren(this);
}
KParser::TypeContext* KParser::type() {
  TypeContext *_localctx = _tracker.createInstance<TypeContext>(_ctx, getState());
  enterRule(_localctx, 24, KParser::RuleType);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(162);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW: {
        _localctx = _tracker.createInstance<KParser::ScalarTypeContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(157);
        typeSpec();
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::NamedTypeContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(158);
        match(KParser::Identifier);
        setState(160);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == KParser::LT) {
          setState(159);
          typeArgs();
        }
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

//----------------- TypeArgsContext ------------------------------------------------------------------

KParser::TypeArgsContext::TypeArgsContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::TypeArgsContext::LT() {
  return getToken(KParser::LT, 0);
}

std::vector<KParser::TypeContext *> KParser::TypeArgsContext::type() {
  return getRuleContexts<KParser::TypeContext>();
}

KParser::TypeContext* KParser::TypeArgsContext::type(size_t i) {
  return getRuleContext<KParser::TypeContext>(i);
}

tree::TerminalNode* KParser::TypeArgsContext::GT() {
  return getToken(KParser::GT, 0);
}

std::vector<tree::TerminalNode *> KParser::TypeArgsContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::TypeArgsContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::TypeArgsContext::getRuleIndex() const {
  return KParser::RuleTypeArgs;
}


std::any KParser::TypeArgsContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitTypeArgs(this);
  else
    return visitor->visitChildren(this);
}

KParser::TypeArgsContext* KParser::typeArgs() {
  TypeArgsContext *_localctx = _tracker.createInstance<TypeArgsContext>(_ctx, getState());
  enterRule(_localctx, 26, KParser::RuleTypeArgs);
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
    setState(164);
    match(KParser::LT);
    setState(165);
    type();
    setState(170);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(166);
      match(KParser::COMMA);
      setState(167);
      type();
      setState(172);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(173);
    match(KParser::GT);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ReturnTypeContext ------------------------------------------------------------------

KParser::ReturnTypeContext::ReturnTypeContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::TypeContext* KParser::ReturnTypeContext::type() {
  return getRuleContext<KParser::TypeContext>(0);
}

tree::TerminalNode* KParser::ReturnTypeContext::VOID_KW() {
  return getToken(KParser::VOID_KW, 0);
}


size_t KParser::ReturnTypeContext::getRuleIndex() const {
  return KParser::RuleReturnType;
}


std::any KParser::ReturnTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitReturnType(this);
  else
    return visitor->visitChildren(this);
}

KParser::ReturnTypeContext* KParser::returnType() {
  ReturnTypeContext *_localctx = _tracker.createInstance<ReturnTypeContext>(_ctx, getState());
  enterRule(_localctx, 28, KParser::RuleReturnType);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(177);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 1);
        setState(175);
        type();
        break;
      }

      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(176);
        match(KParser::VOID_KW);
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

//----------------- ParamListContext ------------------------------------------------------------------

KParser::ParamListContext::ParamListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::ParamListContext::VOID_KW() {
  return getToken(KParser::VOID_KW, 0);
}

std::vector<KParser::ParamContext *> KParser::ParamListContext::param() {
  return getRuleContexts<KParser::ParamContext>();
}

KParser::ParamContext* KParser::ParamListContext::param(size_t i) {
  return getRuleContext<KParser::ParamContext>(i);
}

std::vector<tree::TerminalNode *> KParser::ParamListContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::ParamListContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::ParamListContext::getRuleIndex() const {
  return KParser::RuleParamList;
}


std::any KParser::ParamListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitParamList(this);
  else
    return visitor->visitChildren(this);
}

KParser::ParamListContext* KParser::paramList() {
  ParamListContext *_localctx = _tracker.createInstance<ParamListContext>(_ctx, getState());
  enterRule(_localctx, 30, KParser::RuleParamList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(188);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 1);
        setState(179);
        match(KParser::VOID_KW);
        break;
      }

      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 2);
        setState(180);
        param();
        setState(185);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == KParser::COMMA) {
          setState(181);
          match(KParser::COMMA);
          setState(182);
          param();
          setState(187);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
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

//----------------- ParamContext ------------------------------------------------------------------

KParser::ParamContext::ParamContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::TypeContext* KParser::ParamContext::type() {
  return getRuleContext<KParser::TypeContext>(0);
}

KParser::DeclaratorContext* KParser::ParamContext::declarator() {
  return getRuleContext<KParser::DeclaratorContext>(0);
}


size_t KParser::ParamContext::getRuleIndex() const {
  return KParser::RuleParam;
}


std::any KParser::ParamContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitParam(this);
  else
    return visitor->visitChildren(this);
}

KParser::ParamContext* KParser::param() {
  ParamContext *_localctx = _tracker.createInstance<ParamContext>(_ctx, getState());
  enterRule(_localctx, 32, KParser::RuleParam);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(190);
    type();
    setState(191);
    declarator();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BlockContext ------------------------------------------------------------------

KParser::BlockContext::BlockContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::BlockContext::LBRACE() {
  return getToken(KParser::LBRACE, 0);
}

tree::TerminalNode* KParser::BlockContext::RBRACE() {
  return getToken(KParser::RBRACE, 0);
}

std::vector<KParser::BlockItemContext *> KParser::BlockContext::blockItem() {
  return getRuleContexts<KParser::BlockItemContext>();
}

KParser::BlockItemContext* KParser::BlockContext::blockItem(size_t i) {
  return getRuleContext<KParser::BlockItemContext>(i);
}


size_t KParser::BlockContext::getRuleIndex() const {
  return KParser::RuleBlock;
}


std::any KParser::BlockContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitBlock(this);
  else
    return visitor->visitChildren(this);
}

KParser::BlockContext* KParser::block() {
  BlockContext *_localctx = _tracker.createInstance<BlockContext>(_ctx, getState());
  enterRule(_localctx, 34, KParser::RuleBlock);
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
    setState(193);
    match(KParser::LBRACE);
    setState(197);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 224300699557564) != 0)) {
      setState(194);
      blockItem();
      setState(199);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(200);
    match(KParser::RBRACE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BlockItemContext ------------------------------------------------------------------

KParser::BlockItemContext::BlockItemContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::DeclarationContext* KParser::BlockItemContext::declaration() {
  return getRuleContext<KParser::DeclarationContext>(0);
}

KParser::StatementContext* KParser::BlockItemContext::statement() {
  return getRuleContext<KParser::StatementContext>(0);
}


size_t KParser::BlockItemContext::getRuleIndex() const {
  return KParser::RuleBlockItem;
}


std::any KParser::BlockItemContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitBlockItem(this);
  else
    return visitor->visitChildren(this);
}

KParser::BlockItemContext* KParser::blockItem() {
  BlockItemContext *_localctx = _tracker.createInstance<BlockItemContext>(_ctx, getState());
  enterRule(_localctx, 36, KParser::RuleBlockItem);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(204);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 20, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(202);
      declaration();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(203);
      statement();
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

//----------------- StatementContext ------------------------------------------------------------------

KParser::StatementContext::StatementContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::StatementContext::getRuleIndex() const {
  return KParser::RuleStatement;
}

void KParser::StatementContext::copyFrom(StatementContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- BlockStatementContext ------------------------------------------------------------------

KParser::BlockContext* KParser::BlockStatementContext::block() {
  return getRuleContext<KParser::BlockContext>(0);
}

KParser::BlockStatementContext::BlockStatementContext(StatementContext *ctx) { copyFrom(ctx); }


std::any KParser::BlockStatementContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitBlockStatement(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExprStatementContext ------------------------------------------------------------------

tree::TerminalNode* KParser::ExprStatementContext::SEMI() {
  return getToken(KParser::SEMI, 0);
}

KParser::ExprContext* KParser::ExprStatementContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

KParser::ExprStatementContext::ExprStatementContext(StatementContext *ctx) { copyFrom(ctx); }


std::any KParser::ExprStatementContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitExprStatement(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IfStatementContext ------------------------------------------------------------------

KParser::IfStmtContext* KParser::IfStatementContext::ifStmt() {
  return getRuleContext<KParser::IfStmtContext>(0);
}

KParser::IfStatementContext::IfStatementContext(StatementContext *ctx) { copyFrom(ctx); }


std::any KParser::IfStatementContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitIfStatement(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ReturnStatementContext ------------------------------------------------------------------

tree::TerminalNode* KParser::ReturnStatementContext::RETURN_KW() {
  return getToken(KParser::RETURN_KW, 0);
}

tree::TerminalNode* KParser::ReturnStatementContext::SEMI() {
  return getToken(KParser::SEMI, 0);
}

KParser::ExprContext* KParser::ReturnStatementContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

KParser::ReturnStatementContext::ReturnStatementContext(StatementContext *ctx) { copyFrom(ctx); }


std::any KParser::ReturnStatementContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitReturnStatement(this);
  else
    return visitor->visitChildren(this);
}
KParser::StatementContext* KParser::statement() {
  StatementContext *_localctx = _tracker.createInstance<StatementContext>(_ctx, getState());
  enterRule(_localctx, 38, KParser::RuleStatement);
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
    switch (_input->LA(1)) {
      case KParser::LBRACE: {
        _localctx = _tracker.createInstance<KParser::BlockStatementContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(206);
        block();
        break;
      }

      case KParser::IF_KW: {
        _localctx = _tracker.createInstance<KParser::IfStatementContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(207);
        ifStmt();
        break;
      }

      case KParser::RETURN_KW: {
        _localctx = _tracker.createInstance<KParser::ReturnStatementContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(208);
        match(KParser::RETURN_KW);
        setState(210);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(209);
          expr();
        }
        setState(212);
        match(KParser::SEMI);
        break;
      }

      case KParser::SIZEOF_KW:
      case KParser::THIS_KW:
      case KParser::LPAREN:
      case KParser::SEMI:
      case KParser::MINUS:
      case KParser::BANG:
      case KParser::TILDE:
      case KParser::PLUS:
      case KParser::INC:
      case KParser::DEC:
      case KParser::Identifier:
      case KParser::IntLiteral: {
        _localctx = _tracker.createInstance<KParser::ExprStatementContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(214);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(213);
          expr();
        }
        setState(216);
        match(KParser::SEMI);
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

//----------------- IfStmtContext ------------------------------------------------------------------

KParser::IfStmtContext::IfStmtContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::IfStmtContext::IF_KW() {
  return getToken(KParser::IF_KW, 0);
}

tree::TerminalNode* KParser::IfStmtContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

KParser::ExprContext* KParser::IfStmtContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

tree::TerminalNode* KParser::IfStmtContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

std::vector<KParser::StatementContext *> KParser::IfStmtContext::statement() {
  return getRuleContexts<KParser::StatementContext>();
}

KParser::StatementContext* KParser::IfStmtContext::statement(size_t i) {
  return getRuleContext<KParser::StatementContext>(i);
}

tree::TerminalNode* KParser::IfStmtContext::ELSE_KW() {
  return getToken(KParser::ELSE_KW, 0);
}


size_t KParser::IfStmtContext::getRuleIndex() const {
  return KParser::RuleIfStmt;
}


std::any KParser::IfStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitIfStmt(this);
  else
    return visitor->visitChildren(this);
}

KParser::IfStmtContext* KParser::ifStmt() {
  IfStmtContext *_localctx = _tracker.createInstance<IfStmtContext>(_ctx, getState());
  enterRule(_localctx, 40, KParser::RuleIfStmt);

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
    match(KParser::IF_KW);
    setState(220);
    match(KParser::LPAREN);
    setState(221);
    expr();
    setState(222);
    match(KParser::RPAREN);
    setState(223);
    statement();
    setState(226);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 24, _ctx)) {
    case 1: {
      setState(224);
      match(KParser::ELSE_KW);
      setState(225);
      statement();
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

//----------------- ExprContext ------------------------------------------------------------------

KParser::ExprContext::ExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<KParser::AssignExprContext *> KParser::ExprContext::assignExpr() {
  return getRuleContexts<KParser::AssignExprContext>();
}

KParser::AssignExprContext* KParser::ExprContext::assignExpr(size_t i) {
  return getRuleContext<KParser::AssignExprContext>(i);
}

std::vector<tree::TerminalNode *> KParser::ExprContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::ExprContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::ExprContext::getRuleIndex() const {
  return KParser::RuleExpr;
}


std::any KParser::ExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitExpr(this);
  else
    return visitor->visitChildren(this);
}

KParser::ExprContext* KParser::expr() {
  ExprContext *_localctx = _tracker.createInstance<ExprContext>(_ctx, getState());
  enterRule(_localctx, 42, KParser::RuleExpr);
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
    setState(228);
    assignExpr();
    setState(233);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(229);
      match(KParser::COMMA);
      setState(230);
      assignExpr();
      setState(235);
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

//----------------- AssignExprContext ------------------------------------------------------------------

KParser::AssignExprContext::AssignExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::AssignExprContext::getRuleIndex() const {
  return KParser::RuleAssignExpr;
}

void KParser::AssignExprContext::copyFrom(AssignExprContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- PlainTernaryContext ------------------------------------------------------------------

KParser::TernaryContext* KParser::PlainTernaryContext::ternary() {
  return getRuleContext<KParser::TernaryContext>(0);
}

KParser::PlainTernaryContext::PlainTernaryContext(AssignExprContext *ctx) { copyFrom(ctx); }


std::any KParser::PlainTernaryContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitPlainTernary(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignContext ------------------------------------------------------------------

KParser::UnaryContext* KParser::AssignContext::unary() {
  return getRuleContext<KParser::UnaryContext>(0);
}

KParser::AssignOpContext* KParser::AssignContext::assignOp() {
  return getRuleContext<KParser::AssignOpContext>(0);
}

KParser::AssignExprContext* KParser::AssignContext::assignExpr() {
  return getRuleContext<KParser::AssignExprContext>(0);
}

KParser::AssignContext::AssignContext(AssignExprContext *ctx) { copyFrom(ctx); }


std::any KParser::AssignContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitAssign(this);
  else
    return visitor->visitChildren(this);
}
KParser::AssignExprContext* KParser::assignExpr() {
  AssignExprContext *_localctx = _tracker.createInstance<AssignExprContext>(_ctx, getState());
  enterRule(_localctx, 44, KParser::RuleAssignExpr);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(241);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 26, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::AssignContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(236);
      unary();
      setState(237);
      assignOp();
      setState(238);
      assignExpr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::PlainTernaryContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(240);
      ternary();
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

//----------------- AssignOpContext ------------------------------------------------------------------

KParser::AssignOpContext::AssignOpContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* KParser::AssignOpContext::ASSIGN() {
  return getToken(KParser::ASSIGN, 0);
}

tree::TerminalNode* KParser::AssignOpContext::PLUSEQ() {
  return getToken(KParser::PLUSEQ, 0);
}

tree::TerminalNode* KParser::AssignOpContext::MINUSEQ() {
  return getToken(KParser::MINUSEQ, 0);
}

tree::TerminalNode* KParser::AssignOpContext::STAREQ() {
  return getToken(KParser::STAREQ, 0);
}

tree::TerminalNode* KParser::AssignOpContext::SLASHEQ() {
  return getToken(KParser::SLASHEQ, 0);
}

tree::TerminalNode* KParser::AssignOpContext::PERCENTEQ() {
  return getToken(KParser::PERCENTEQ, 0);
}


size_t KParser::AssignOpContext::getRuleIndex() const {
  return KParser::RuleAssignOp;
}


std::any KParser::AssignOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitAssignOp(this);
  else
    return visitor->visitChildren(this);
}

KParser::AssignOpContext* KParser::assignOp() {
  AssignOpContext *_localctx = _tracker.createInstance<AssignOpContext>(_ctx, getState());
  enterRule(_localctx, 46, KParser::RuleAssignOp);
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
    setState(243);
    _la = _input->LA(1);
    if (!((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 4260609654784) != 0))) {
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

//----------------- TernaryContext ------------------------------------------------------------------

KParser::TernaryContext::TernaryContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::BinaryContext* KParser::TernaryContext::binary() {
  return getRuleContext<KParser::BinaryContext>(0);
}

tree::TerminalNode* KParser::TernaryContext::QUESTION() {
  return getToken(KParser::QUESTION, 0);
}

KParser::ExprContext* KParser::TernaryContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

tree::TerminalNode* KParser::TernaryContext::COLON() {
  return getToken(KParser::COLON, 0);
}

KParser::TernaryContext* KParser::TernaryContext::ternary() {
  return getRuleContext<KParser::TernaryContext>(0);
}


size_t KParser::TernaryContext::getRuleIndex() const {
  return KParser::RuleTernary;
}


std::any KParser::TernaryContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitTernary(this);
  else
    return visitor->visitChildren(this);
}

KParser::TernaryContext* KParser::ternary() {
  TernaryContext *_localctx = _tracker.createInstance<TernaryContext>(_ctx, getState());
  enterRule(_localctx, 48, KParser::RuleTernary);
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
    setState(245);
    binary(0);
    setState(251);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::QUESTION) {
      setState(246);
      match(KParser::QUESTION);
      setState(247);
      expr();
      setState(248);
      match(KParser::COLON);
      setState(249);
      ternary();
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BinaryContext ------------------------------------------------------------------

KParser::BinaryContext::BinaryContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::BinaryContext::getRuleIndex() const {
  return KParser::RuleBinary;
}

void KParser::BinaryContext::copyFrom(BinaryContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- MulDivModContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::MulDivModContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::MulDivModContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::MulDivModContext::STAR() {
  return getToken(KParser::STAR, 0);
}

tree::TerminalNode* KParser::MulDivModContext::SLASH() {
  return getToken(KParser::SLASH, 0);
}

tree::TerminalNode* KParser::MulDivModContext::PERCENT() {
  return getToken(KParser::PERCENT, 0);
}

KParser::MulDivModContext::MulDivModContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::MulDivModContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitMulDivMod(this);
  else
    return visitor->visitChildren(this);
}
//----------------- UnaryBinaryContext ------------------------------------------------------------------

KParser::UnaryContext* KParser::UnaryBinaryContext::unary() {
  return getRuleContext<KParser::UnaryContext>(0);
}

KParser::UnaryBinaryContext::UnaryBinaryContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::UnaryBinaryContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitUnaryBinary(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LogicalAndContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::LogicalAndContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::LogicalAndContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::LogicalAndContext::ANDAND() {
  return getToken(KParser::ANDAND, 0);
}

KParser::LogicalAndContext::LogicalAndContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::LogicalAndContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitLogicalAnd(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AddSubContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::AddSubContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::AddSubContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::AddSubContext::PLUS() {
  return getToken(KParser::PLUS, 0);
}

tree::TerminalNode* KParser::AddSubContext::MINUS() {
  return getToken(KParser::MINUS, 0);
}

KParser::AddSubContext::AddSubContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::AddSubContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitAddSub(this);
  else
    return visitor->visitChildren(this);
}
//----------------- RelationalContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::RelationalContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::RelationalContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::RelationalContext::LT() {
  return getToken(KParser::LT, 0);
}

tree::TerminalNode* KParser::RelationalContext::GT() {
  return getToken(KParser::GT, 0);
}

tree::TerminalNode* KParser::RelationalContext::LE() {
  return getToken(KParser::LE, 0);
}

tree::TerminalNode* KParser::RelationalContext::GE() {
  return getToken(KParser::GE, 0);
}

KParser::RelationalContext::RelationalContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::RelationalContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitRelational(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LogicalOrContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::LogicalOrContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::LogicalOrContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::LogicalOrContext::OROR() {
  return getToken(KParser::OROR, 0);
}

KParser::LogicalOrContext::LogicalOrContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::LogicalOrContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitLogicalOr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- EqualityContext ------------------------------------------------------------------

std::vector<KParser::BinaryContext *> KParser::EqualityContext::binary() {
  return getRuleContexts<KParser::BinaryContext>();
}

KParser::BinaryContext* KParser::EqualityContext::binary(size_t i) {
  return getRuleContext<KParser::BinaryContext>(i);
}

tree::TerminalNode* KParser::EqualityContext::EQ() {
  return getToken(KParser::EQ, 0);
}

tree::TerminalNode* KParser::EqualityContext::NE() {
  return getToken(KParser::NE, 0);
}

KParser::EqualityContext::EqualityContext(BinaryContext *ctx) { copyFrom(ctx); }


std::any KParser::EqualityContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitEquality(this);
  else
    return visitor->visitChildren(this);
}

KParser::BinaryContext* KParser::binary() {
   return binary(0);
}

KParser::BinaryContext* KParser::binary(int precedence) {
  ParserRuleContext *parentContext = _ctx;
  size_t parentState = getState();
  KParser::BinaryContext *_localctx = _tracker.createInstance<BinaryContext>(_ctx, parentState);
  KParser::BinaryContext *previousContext = _localctx;
  (void)previousContext; // Silence compiler, in case the context is not used by generated code.
  size_t startState = 50;
  enterRecursionRule(_localctx, 50, KParser::RuleBinary, precedence);

    size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    unrollRecursionContexts(parentContext);
  });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    _localctx = _tracker.createInstance<UnaryBinaryContext>(_localctx);
    _ctx = _localctx;
    previousContext = _localctx;

    setState(254);
    unary();
    _ctx->stop = _input->LT(-1);
    setState(276);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 29, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty())
          triggerExitRuleEvent();
        previousContext = _localctx;
        setState(274);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 28, _ctx)) {
        case 1: {
          auto newContext = _tracker.createInstance<MulDivModContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(256);

          if (!(precpred(_ctx, 7))) throw FailedPredicateException(this, "precpred(_ctx, 7)");
          setState(257);
          antlrcpp::downCast<MulDivModContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 205520896) != 0))) {
            antlrcpp::downCast<MulDivModContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(258);
          binary(8);
          break;
        }

        case 2: {
          auto newContext = _tracker.createInstance<AddSubContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(259);

          if (!(precpred(_ctx, 6))) throw FailedPredicateException(this, "precpred(_ctx, 6)");
          setState(260);
          antlrcpp::downCast<AddSubContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!(_la == KParser::MINUS

          || _la == KParser::PLUS)) {
            antlrcpp::downCast<AddSubContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(261);
          binary(7);
          break;
        }

        case 3: {
          auto newContext = _tracker.createInstance<RelationalContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(262);

          if (!(precpred(_ctx, 5))) throw FailedPredicateException(this, "precpred(_ctx, 5)");
          setState(263);
          antlrcpp::downCast<RelationalContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 8053063680) != 0))) {
            antlrcpp::downCast<RelationalContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(264);
          binary(6);
          break;
        }

        case 4: {
          auto newContext = _tracker.createInstance<EqualityContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(265);

          if (!(precpred(_ctx, 4))) throw FailedPredicateException(this, "precpred(_ctx, 4)");
          setState(266);
          antlrcpp::downCast<EqualityContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!(_la == KParser::EQ

          || _la == KParser::NE)) {
            antlrcpp::downCast<EqualityContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(267);
          binary(5);
          break;
        }

        case 5: {
          auto newContext = _tracker.createInstance<LogicalAndContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(268);

          if (!(precpred(_ctx, 3))) throw FailedPredicateException(this, "precpred(_ctx, 3)");
          setState(269);
          antlrcpp::downCast<LogicalAndContext *>(_localctx)->op = match(KParser::ANDAND);
          setState(270);
          binary(4);
          break;
        }

        case 6: {
          auto newContext = _tracker.createInstance<LogicalOrContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(271);

          if (!(precpred(_ctx, 2))) throw FailedPredicateException(this, "precpred(_ctx, 2)");
          setState(272);
          antlrcpp::downCast<LogicalOrContext *>(_localctx)->op = match(KParser::OROR);
          setState(273);
          binary(3);
          break;
        }

        default:
          break;
        } 
      }
      setState(278);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 29, _ctx);
    }
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- UnaryContext ------------------------------------------------------------------

KParser::UnaryContext::UnaryContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::UnaryContext::getRuleIndex() const {
  return KParser::RuleUnary;
}

void KParser::UnaryContext::copyFrom(UnaryContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- SizeofExprExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::SizeofExprExprContext::SIZEOF_KW() {
  return getToken(KParser::SIZEOF_KW, 0);
}

KParser::UnaryContext* KParser::SizeofExprExprContext::unary() {
  return getRuleContext<KParser::UnaryContext>(0);
}

KParser::SizeofExprExprContext::SizeofExprExprContext(UnaryContext *ctx) { copyFrom(ctx); }


std::any KParser::SizeofExprExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitSizeofExprExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostfixUnaryContext ------------------------------------------------------------------

KParser::PostfixContext* KParser::PostfixUnaryContext::postfix() {
  return getRuleContext<KParser::PostfixContext>(0);
}

KParser::PostfixUnaryContext::PostfixUnaryContext(UnaryContext *ctx) { copyFrom(ctx); }


std::any KParser::PostfixUnaryContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitPostfixUnary(this);
  else
    return visitor->visitChildren(this);
}
//----------------- SizeofTypeExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::SizeofTypeExprContext::SIZEOF_KW() {
  return getToken(KParser::SIZEOF_KW, 0);
}

tree::TerminalNode* KParser::SizeofTypeExprContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

KParser::TypeNameContext* KParser::SizeofTypeExprContext::typeName() {
  return getRuleContext<KParser::TypeNameContext>(0);
}

tree::TerminalNode* KParser::SizeofTypeExprContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

KParser::SizeofTypeExprContext::SizeofTypeExprContext(UnaryContext *ctx) { copyFrom(ctx); }


std::any KParser::SizeofTypeExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitSizeofTypeExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CastExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::CastExprContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

KParser::TypeNameContext* KParser::CastExprContext::typeName() {
  return getRuleContext<KParser::TypeNameContext>(0);
}

tree::TerminalNode* KParser::CastExprContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

KParser::UnaryContext* KParser::CastExprContext::unary() {
  return getRuleContext<KParser::UnaryContext>(0);
}

KParser::CastExprContext::CastExprContext(UnaryContext *ctx) { copyFrom(ctx); }


std::any KParser::CastExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitCastExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- UnaryOpContext ------------------------------------------------------------------

KParser::UnaryContext* KParser::UnaryOpContext::unary() {
  return getRuleContext<KParser::UnaryContext>(0);
}

tree::TerminalNode* KParser::UnaryOpContext::MINUS() {
  return getToken(KParser::MINUS, 0);
}

tree::TerminalNode* KParser::UnaryOpContext::PLUS() {
  return getToken(KParser::PLUS, 0);
}

tree::TerminalNode* KParser::UnaryOpContext::BANG() {
  return getToken(KParser::BANG, 0);
}

tree::TerminalNode* KParser::UnaryOpContext::TILDE() {
  return getToken(KParser::TILDE, 0);
}

tree::TerminalNode* KParser::UnaryOpContext::INC() {
  return getToken(KParser::INC, 0);
}

tree::TerminalNode* KParser::UnaryOpContext::DEC() {
  return getToken(KParser::DEC, 0);
}

KParser::UnaryOpContext::UnaryOpContext(UnaryContext *ctx) { copyFrom(ctx); }


std::any KParser::UnaryOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitUnaryOp(this);
  else
    return visitor->visitChildren(this);
}
KParser::UnaryContext* KParser::unary() {
  UnaryContext *_localctx = _tracker.createInstance<UnaryContext>(_ctx, getState());
  enterRule(_localctx, 52, KParser::RuleUnary);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(294);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 30, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::UnaryOpContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(279);
      antlrcpp::downCast<UnaryOpContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 13194466689024) != 0))) {
        antlrcpp::downCast<UnaryOpContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(280);
      unary();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::SizeofTypeExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(281);
      match(KParser::SIZEOF_KW);
      setState(282);
      match(KParser::LPAREN);
      setState(283);
      typeName();
      setState(284);
      match(KParser::RPAREN);
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<KParser::SizeofExprExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(286);
      match(KParser::SIZEOF_KW);
      setState(287);
      unary();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<KParser::CastExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(288);
      match(KParser::LPAREN);
      setState(289);
      typeName();
      setState(290);
      match(KParser::RPAREN);
      setState(291);
      unary();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<KParser::PostfixUnaryContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(293);
      postfix();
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

//----------------- PostfixContext ------------------------------------------------------------------

KParser::PostfixContext::PostfixContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::PrimaryContext* KParser::PostfixContext::primary() {
  return getRuleContext<KParser::PrimaryContext>(0);
}

std::vector<KParser::PostfixOpContext *> KParser::PostfixContext::postfixOp() {
  return getRuleContexts<KParser::PostfixOpContext>();
}

KParser::PostfixOpContext* KParser::PostfixContext::postfixOp(size_t i) {
  return getRuleContext<KParser::PostfixOpContext>(i);
}


size_t KParser::PostfixContext::getRuleIndex() const {
  return KParser::RulePostfix;
}


std::any KParser::PostfixContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitPostfix(this);
  else
    return visitor->visitChildren(this);
}

KParser::PostfixContext* KParser::postfix() {
  PostfixContext *_localctx = _tracker.createInstance<PostfixContext>(_ctx, getState());
  enterRule(_localctx, 54, KParser::RulePostfix);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(296);
    primary();
    setState(300);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 31, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(297);
        postfixOp(); 
      }
      setState(302);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 31, _ctx);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- PostfixOpContext ------------------------------------------------------------------

KParser::PostfixOpContext::PostfixOpContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::PostfixOpContext::getRuleIndex() const {
  return KParser::RulePostfixOp;
}

void KParser::PostfixOpContext::copyFrom(PostfixOpContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- MemberOpContext ------------------------------------------------------------------

tree::TerminalNode* KParser::MemberOpContext::DOT() {
  return getToken(KParser::DOT, 0);
}

tree::TerminalNode* KParser::MemberOpContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

KParser::MemberOpContext::MemberOpContext(PostfixOpContext *ctx) { copyFrom(ctx); }


std::any KParser::MemberOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitMemberOp(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CallOpContext ------------------------------------------------------------------

tree::TerminalNode* KParser::CallOpContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

tree::TerminalNode* KParser::CallOpContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

KParser::ArgListContext* KParser::CallOpContext::argList() {
  return getRuleContext<KParser::ArgListContext>(0);
}

KParser::CallOpContext::CallOpContext(PostfixOpContext *ctx) { copyFrom(ctx); }


std::any KParser::CallOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitCallOp(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostIncOpContext ------------------------------------------------------------------

tree::TerminalNode* KParser::PostIncOpContext::INC() {
  return getToken(KParser::INC, 0);
}

KParser::PostIncOpContext::PostIncOpContext(PostfixOpContext *ctx) { copyFrom(ctx); }


std::any KParser::PostIncOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitPostIncOp(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IndexOpContext ------------------------------------------------------------------

tree::TerminalNode* KParser::IndexOpContext::LBRACK() {
  return getToken(KParser::LBRACK, 0);
}

KParser::ExprContext* KParser::IndexOpContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

tree::TerminalNode* KParser::IndexOpContext::RBRACK() {
  return getToken(KParser::RBRACK, 0);
}

KParser::IndexOpContext::IndexOpContext(PostfixOpContext *ctx) { copyFrom(ctx); }


std::any KParser::IndexOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitIndexOp(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostDecOpContext ------------------------------------------------------------------

tree::TerminalNode* KParser::PostDecOpContext::DEC() {
  return getToken(KParser::DEC, 0);
}

KParser::PostDecOpContext::PostDecOpContext(PostfixOpContext *ctx) { copyFrom(ctx); }


std::any KParser::PostDecOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitPostDecOp(this);
  else
    return visitor->visitChildren(this);
}
KParser::PostfixOpContext* KParser::postfixOp() {
  PostfixOpContext *_localctx = _tracker.createInstance<PostfixOpContext>(_ctx, getState());
  enterRule(_localctx, 56, KParser::RulePostfixOp);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(316);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::LBRACK: {
        _localctx = _tracker.createInstance<KParser::IndexOpContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(303);
        match(KParser::LBRACK);
        setState(304);
        expr();
        setState(305);
        match(KParser::RBRACK);
        break;
      }

      case KParser::DOT: {
        _localctx = _tracker.createInstance<KParser::MemberOpContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(307);
        match(KParser::DOT);
        setState(308);
        match(KParser::Identifier);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::CallOpContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(309);
        match(KParser::LPAREN);
        setState(311);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(310);
          argList();
        }
        setState(313);
        match(KParser::RPAREN);
        break;
      }

      case KParser::INC: {
        _localctx = _tracker.createInstance<KParser::PostIncOpContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(314);
        match(KParser::INC);
        break;
      }

      case KParser::DEC: {
        _localctx = _tracker.createInstance<KParser::PostDecOpContext>(_localctx);
        enterOuterAlt(_localctx, 5);
        setState(315);
        match(KParser::DEC);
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

//----------------- ArgListContext ------------------------------------------------------------------

KParser::ArgListContext::ArgListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<KParser::AssignExprContext *> KParser::ArgListContext::assignExpr() {
  return getRuleContexts<KParser::AssignExprContext>();
}

KParser::AssignExprContext* KParser::ArgListContext::assignExpr(size_t i) {
  return getRuleContext<KParser::AssignExprContext>(i);
}

std::vector<tree::TerminalNode *> KParser::ArgListContext::COMMA() {
  return getTokens(KParser::COMMA);
}

tree::TerminalNode* KParser::ArgListContext::COMMA(size_t i) {
  return getToken(KParser::COMMA, i);
}


size_t KParser::ArgListContext::getRuleIndex() const {
  return KParser::RuleArgList;
}


std::any KParser::ArgListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitArgList(this);
  else
    return visitor->visitChildren(this);
}

KParser::ArgListContext* KParser::argList() {
  ArgListContext *_localctx = _tracker.createInstance<ArgListContext>(_ctx, getState());
  enterRule(_localctx, 58, KParser::RuleArgList);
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
    setState(318);
    assignExpr();
    setState(323);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(319);
      match(KParser::COMMA);
      setState(320);
      assignExpr();
      setState(325);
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

//----------------- PrimaryContext ------------------------------------------------------------------

KParser::PrimaryContext::PrimaryContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t KParser::PrimaryContext::getRuleIndex() const {
  return KParser::RulePrimary;
}

void KParser::PrimaryContext::copyFrom(PrimaryContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- IdentExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::IdentExprContext::Identifier() {
  return getToken(KParser::Identifier, 0);
}

KParser::IdentExprContext::IdentExprContext(PrimaryContext *ctx) { copyFrom(ctx); }


std::any KParser::IdentExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitIdentExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ThisExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::ThisExprContext::THIS_KW() {
  return getToken(KParser::THIS_KW, 0);
}

KParser::ThisExprContext::ThisExprContext(PrimaryContext *ctx) { copyFrom(ctx); }


std::any KParser::ThisExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitThisExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IntLitExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::IntLitExprContext::IntLiteral() {
  return getToken(KParser::IntLiteral, 0);
}

KParser::IntLitExprContext::IntLitExprContext(PrimaryContext *ctx) { copyFrom(ctx); }


std::any KParser::IntLitExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitIntLitExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ParenExprContext ------------------------------------------------------------------

tree::TerminalNode* KParser::ParenExprContext::LPAREN() {
  return getToken(KParser::LPAREN, 0);
}

KParser::ExprContext* KParser::ParenExprContext::expr() {
  return getRuleContext<KParser::ExprContext>(0);
}

tree::TerminalNode* KParser::ParenExprContext::RPAREN() {
  return getToken(KParser::RPAREN, 0);
}

KParser::ParenExprContext::ParenExprContext(PrimaryContext *ctx) { copyFrom(ctx); }


std::any KParser::ParenExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitParenExpr(this);
  else
    return visitor->visitChildren(this);
}
KParser::PrimaryContext* KParser::primary() {
  PrimaryContext *_localctx = _tracker.createInstance<PrimaryContext>(_ctx, getState());
  enterRule(_localctx, 60, KParser::RulePrimary);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(333);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::THIS_KW: {
        _localctx = _tracker.createInstance<KParser::ThisExprContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(326);
        match(KParser::THIS_KW);
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::IdentExprContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(327);
        match(KParser::Identifier);
        break;
      }

      case KParser::IntLiteral: {
        _localctx = _tracker.createInstance<KParser::IntLitExprContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(328);
        match(KParser::IntLiteral);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::ParenExprContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(329);
        match(KParser::LPAREN);
        setState(330);
        expr();
        setState(331);
        match(KParser::RPAREN);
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

//----------------- TypeNameContext ------------------------------------------------------------------

KParser::TypeNameContext::TypeNameContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

KParser::TypeSpecContext* KParser::TypeNameContext::typeSpec() {
  return getRuleContext<KParser::TypeSpecContext>(0);
}


size_t KParser::TypeNameContext::getRuleIndex() const {
  return KParser::RuleTypeName;
}


std::any KParser::TypeNameContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitTypeName(this);
  else
    return visitor->visitChildren(this);
}

KParser::TypeNameContext* KParser::typeName() {
  TypeNameContext *_localctx = _tracker.createInstance<TypeNameContext>(_ctx, getState());
  enterRule(_localctx, 62, KParser::RuleTypeName);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(335);
    typeSpec();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

bool KParser::sempred(RuleContext *context, size_t ruleIndex, size_t predicateIndex) {
  switch (ruleIndex) {
    case 25: return binarySempred(antlrcpp::downCast<BinaryContext *>(context), predicateIndex);

  default:
    break;
  }
  return true;
}

bool KParser::binarySempred(BinaryContext *_localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 0: return precpred(_ctx, 7);
    case 1: return precpred(_ctx, 6);
    case 2: return precpred(_ctx, 5);
    case 3: return precpred(_ctx, 4);
    case 4: return precpred(_ctx, 3);
    case 5: return precpred(_ctx, 2);

  default:
    break;
  }
  return true;
}

void KParser::initialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  kparserParserInitialize();
#else
  ::antlr4::internal::call_once(kparserParserOnceFlag, kparserParserInitialize);
#endif
}
