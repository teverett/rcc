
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
      "'['", "']'", "'{'", "", "';'", "','", "'.'", "'='", "'*'", "'-'", 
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
      "Whitespace", "ASM_BEGIN", "ASM_TEXT", "ASM_END"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,1,53,347,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,2,16,7,16,2,17,7,17,2,18,7,18,2,19,7,19,2,20,7,20,2,21,7,
  	21,2,22,7,22,2,23,7,23,2,24,7,24,2,25,7,25,2,26,7,26,2,27,7,27,2,28,7,
  	28,2,29,7,29,2,30,7,30,2,31,7,31,1,0,5,0,66,8,0,10,0,12,0,69,9,0,1,0,
  	1,0,1,1,1,1,1,2,1,2,1,2,3,2,78,8,2,1,2,1,2,5,2,82,8,2,10,2,12,2,85,9,
  	2,1,2,1,2,1,2,1,3,1,3,1,3,1,3,5,3,94,8,3,10,3,12,3,97,9,3,1,3,1,3,1,4,
  	1,4,3,4,103,8,4,1,5,1,5,1,5,1,5,5,5,109,8,5,10,5,12,5,112,9,5,1,5,1,5,
  	1,6,1,6,1,6,3,6,119,8,6,1,7,1,7,3,7,123,8,7,1,8,1,8,1,8,1,8,5,8,129,8,
  	8,10,8,12,8,132,9,8,1,8,1,8,1,8,1,8,1,8,1,8,1,8,3,8,141,8,8,1,9,1,9,1,
  	9,3,9,146,8,9,1,9,3,9,149,8,9,1,10,1,10,1,11,1,11,1,11,1,11,3,11,157,
  	8,11,1,11,1,11,1,11,1,12,1,12,1,12,3,12,165,8,12,3,12,167,8,12,1,13,1,
  	13,1,13,1,13,5,13,173,8,13,10,13,12,13,176,9,13,1,13,1,13,1,14,1,14,3,
  	14,182,8,14,1,15,1,15,1,15,1,15,5,15,188,8,15,10,15,12,15,191,9,15,3,
  	15,193,8,15,1,16,1,16,1,16,1,17,1,17,5,17,200,8,17,10,17,12,17,203,9,
  	17,1,17,1,17,1,18,1,18,3,18,209,8,18,1,19,1,19,1,19,1,19,3,19,215,8,19,
  	1,19,1,19,1,19,3,19,220,8,19,1,19,1,19,3,19,224,8,19,1,19,3,19,227,8,
  	19,1,20,1,20,1,20,1,20,1,20,1,20,1,20,3,20,236,8,20,1,21,1,21,1,21,5,
  	21,241,8,21,10,21,12,21,244,9,21,1,22,1,22,1,22,1,22,1,22,3,22,251,8,
  	22,1,23,1,23,1,24,1,24,1,24,1,24,1,24,1,24,3,24,261,8,24,1,25,1,25,1,
  	25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,
  	25,1,25,1,25,1,25,1,25,5,25,284,8,25,10,25,12,25,287,9,25,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,3,26,304,
  	8,26,1,27,1,27,5,27,308,8,27,10,27,12,27,311,9,27,1,28,1,28,1,28,1,28,
  	1,28,1,28,1,28,1,28,3,28,321,8,28,1,28,1,28,1,28,3,28,326,8,28,1,29,1,
  	29,1,29,5,29,331,8,29,10,29,12,29,334,9,29,1,30,1,30,1,30,1,30,1,30,1,
  	30,1,30,3,30,343,8,30,1,31,1,31,1,31,0,1,50,32,0,2,4,6,8,10,12,14,16,
  	18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,58,60,62,
  	0,7,1,0,2,5,2,0,21,21,37,41,2,0,22,22,26,27,2,0,23,23,28,28,1,0,29,32,
  	1,0,33,34,3,0,23,25,28,28,42,43,366,0,67,1,0,0,0,2,72,1,0,0,0,4,74,1,
  	0,0,0,6,89,1,0,0,0,8,102,1,0,0,0,10,104,1,0,0,0,12,115,1,0,0,0,14,122,
  	1,0,0,0,16,140,1,0,0,0,18,142,1,0,0,0,20,150,1,0,0,0,22,152,1,0,0,0,24,
  	166,1,0,0,0,26,168,1,0,0,0,28,181,1,0,0,0,30,192,1,0,0,0,32,194,1,0,0,
  	0,34,197,1,0,0,0,36,208,1,0,0,0,38,226,1,0,0,0,40,228,1,0,0,0,42,237,
  	1,0,0,0,44,250,1,0,0,0,46,252,1,0,0,0,48,254,1,0,0,0,50,262,1,0,0,0,52,
  	303,1,0,0,0,54,305,1,0,0,0,56,325,1,0,0,0,58,327,1,0,0,0,60,342,1,0,0,
  	0,62,344,1,0,0,0,64,66,3,2,1,0,65,64,1,0,0,0,66,69,1,0,0,0,67,65,1,0,
  	0,0,67,68,1,0,0,0,68,70,1,0,0,0,69,67,1,0,0,0,70,71,5,0,0,1,71,1,1,0,
  	0,0,72,73,3,4,2,0,73,3,1,0,0,0,74,75,5,1,0,0,75,77,5,46,0,0,76,78,3,6,
  	3,0,77,76,1,0,0,0,77,78,1,0,0,0,78,79,1,0,0,0,79,83,5,16,0,0,80,82,3,
  	8,4,0,81,80,1,0,0,0,82,85,1,0,0,0,83,81,1,0,0,0,83,84,1,0,0,0,84,86,1,
  	0,0,0,85,83,1,0,0,0,86,87,5,17,0,0,87,88,5,18,0,0,88,5,1,0,0,0,89,90,
  	5,31,0,0,90,95,5,46,0,0,91,92,5,19,0,0,92,94,5,46,0,0,93,91,1,0,0,0,94,
  	97,1,0,0,0,95,93,1,0,0,0,95,96,1,0,0,0,96,98,1,0,0,0,97,95,1,0,0,0,98,
  	99,5,32,0,0,99,7,1,0,0,0,100,103,3,22,11,0,101,103,3,10,5,0,102,100,1,
  	0,0,0,102,101,1,0,0,0,103,9,1,0,0,0,104,105,3,24,12,0,105,110,3,12,6,
  	0,106,107,5,19,0,0,107,109,3,12,6,0,108,106,1,0,0,0,109,112,1,0,0,0,110,
  	108,1,0,0,0,110,111,1,0,0,0,111,113,1,0,0,0,112,110,1,0,0,0,113,114,5,
  	18,0,0,114,11,1,0,0,0,115,118,3,18,9,0,116,117,5,21,0,0,117,119,3,14,
  	7,0,118,116,1,0,0,0,118,119,1,0,0,0,119,13,1,0,0,0,120,123,3,44,22,0,
  	121,123,3,16,8,0,122,120,1,0,0,0,122,121,1,0,0,0,123,15,1,0,0,0,124,125,
  	5,14,0,0,125,130,3,44,22,0,126,127,5,19,0,0,127,129,3,44,22,0,128,126,
  	1,0,0,0,129,132,1,0,0,0,130,128,1,0,0,0,130,131,1,0,0,0,131,133,1,0,0,
  	0,132,130,1,0,0,0,133,134,5,15,0,0,134,141,1,0,0,0,135,136,5,14,0,0,136,
  	137,3,44,22,0,137,138,5,22,0,0,138,139,5,15,0,0,139,141,1,0,0,0,140,124,
  	1,0,0,0,140,135,1,0,0,0,141,17,1,0,0,0,142,148,5,46,0,0,143,145,5,14,
  	0,0,144,146,5,47,0,0,145,144,1,0,0,0,145,146,1,0,0,0,146,147,1,0,0,0,
  	147,149,5,15,0,0,148,143,1,0,0,0,148,149,1,0,0,0,149,19,1,0,0,0,150,151,
  	7,0,0,0,151,21,1,0,0,0,152,153,3,28,14,0,153,154,5,46,0,0,154,156,5,12,
  	0,0,155,157,3,30,15,0,156,155,1,0,0,0,156,157,1,0,0,0,157,158,1,0,0,0,
  	158,159,5,13,0,0,159,160,3,34,17,0,160,23,1,0,0,0,161,167,3,20,10,0,162,
  	164,5,46,0,0,163,165,3,26,13,0,164,163,1,0,0,0,164,165,1,0,0,0,165,167,
  	1,0,0,0,166,161,1,0,0,0,166,162,1,0,0,0,167,25,1,0,0,0,168,169,5,31,0,
  	0,169,174,3,24,12,0,170,171,5,19,0,0,171,173,3,24,12,0,172,170,1,0,0,
  	0,173,176,1,0,0,0,174,172,1,0,0,0,174,175,1,0,0,0,175,177,1,0,0,0,176,
  	174,1,0,0,0,177,178,5,32,0,0,178,27,1,0,0,0,179,182,3,24,12,0,180,182,
  	5,6,0,0,181,179,1,0,0,0,181,180,1,0,0,0,182,29,1,0,0,0,183,193,5,6,0,
  	0,184,189,3,32,16,0,185,186,5,19,0,0,186,188,3,32,16,0,187,185,1,0,0,
  	0,188,191,1,0,0,0,189,187,1,0,0,0,189,190,1,0,0,0,190,193,1,0,0,0,191,
  	189,1,0,0,0,192,183,1,0,0,0,192,184,1,0,0,0,193,31,1,0,0,0,194,195,3,
  	24,12,0,195,196,3,18,9,0,196,33,1,0,0,0,197,201,5,16,0,0,198,200,3,36,
  	18,0,199,198,1,0,0,0,200,203,1,0,0,0,201,199,1,0,0,0,201,202,1,0,0,0,
  	202,204,1,0,0,0,203,201,1,0,0,0,204,205,5,17,0,0,205,35,1,0,0,0,206,209,
  	3,10,5,0,207,209,3,38,19,0,208,206,1,0,0,0,208,207,1,0,0,0,209,37,1,0,
  	0,0,210,227,3,34,17,0,211,227,3,40,20,0,212,214,5,9,0,0,213,215,3,42,
  	21,0,214,213,1,0,0,0,214,215,1,0,0,0,215,216,1,0,0,0,216,227,5,18,0,0,
  	217,219,5,51,0,0,218,220,5,52,0,0,219,218,1,0,0,0,219,220,1,0,0,0,220,
  	221,1,0,0,0,221,227,5,53,0,0,222,224,3,42,21,0,223,222,1,0,0,0,223,224,
  	1,0,0,0,224,225,1,0,0,0,225,227,5,18,0,0,226,210,1,0,0,0,226,211,1,0,
  	0,0,226,212,1,0,0,0,226,217,1,0,0,0,226,223,1,0,0,0,227,39,1,0,0,0,228,
  	229,5,7,0,0,229,230,5,12,0,0,230,231,3,42,21,0,231,232,5,13,0,0,232,235,
  	3,38,19,0,233,234,5,8,0,0,234,236,3,38,19,0,235,233,1,0,0,0,235,236,1,
  	0,0,0,236,41,1,0,0,0,237,242,3,44,22,0,238,239,5,19,0,0,239,241,3,44,
  	22,0,240,238,1,0,0,0,241,244,1,0,0,0,242,240,1,0,0,0,242,243,1,0,0,0,
  	243,43,1,0,0,0,244,242,1,0,0,0,245,246,3,52,26,0,246,247,3,46,23,0,247,
  	248,3,44,22,0,248,251,1,0,0,0,249,251,3,48,24,0,250,245,1,0,0,0,250,249,
  	1,0,0,0,251,45,1,0,0,0,252,253,7,1,0,0,253,47,1,0,0,0,254,260,3,50,25,
  	0,255,256,5,44,0,0,256,257,3,42,21,0,257,258,5,45,0,0,258,259,3,48,24,
  	0,259,261,1,0,0,0,260,255,1,0,0,0,260,261,1,0,0,0,261,49,1,0,0,0,262,
  	263,6,25,-1,0,263,264,3,52,26,0,264,285,1,0,0,0,265,266,10,7,0,0,266,
  	267,7,2,0,0,267,284,3,50,25,8,268,269,10,6,0,0,269,270,7,3,0,0,270,284,
  	3,50,25,7,271,272,10,5,0,0,272,273,7,4,0,0,273,284,3,50,25,6,274,275,
  	10,4,0,0,275,276,7,5,0,0,276,284,3,50,25,5,277,278,10,3,0,0,278,279,5,
  	35,0,0,279,284,3,50,25,4,280,281,10,2,0,0,281,282,5,36,0,0,282,284,3,
  	50,25,3,283,265,1,0,0,0,283,268,1,0,0,0,283,271,1,0,0,0,283,274,1,0,0,
  	0,283,277,1,0,0,0,283,280,1,0,0,0,284,287,1,0,0,0,285,283,1,0,0,0,285,
  	286,1,0,0,0,286,51,1,0,0,0,287,285,1,0,0,0,288,289,7,6,0,0,289,304,3,
  	52,26,0,290,291,5,10,0,0,291,292,5,12,0,0,292,293,3,62,31,0,293,294,5,
  	13,0,0,294,304,1,0,0,0,295,296,5,10,0,0,296,304,3,52,26,0,297,298,5,12,
  	0,0,298,299,3,62,31,0,299,300,5,13,0,0,300,301,3,52,26,0,301,304,1,0,
  	0,0,302,304,3,54,27,0,303,288,1,0,0,0,303,290,1,0,0,0,303,295,1,0,0,0,
  	303,297,1,0,0,0,303,302,1,0,0,0,304,53,1,0,0,0,305,309,3,60,30,0,306,
  	308,3,56,28,0,307,306,1,0,0,0,308,311,1,0,0,0,309,307,1,0,0,0,309,310,
  	1,0,0,0,310,55,1,0,0,0,311,309,1,0,0,0,312,313,5,14,0,0,313,314,3,42,
  	21,0,314,315,5,15,0,0,315,326,1,0,0,0,316,317,5,20,0,0,317,326,5,46,0,
  	0,318,320,5,12,0,0,319,321,3,58,29,0,320,319,1,0,0,0,320,321,1,0,0,0,
  	321,322,1,0,0,0,322,326,5,13,0,0,323,326,5,42,0,0,324,326,5,43,0,0,325,
  	312,1,0,0,0,325,316,1,0,0,0,325,318,1,0,0,0,325,323,1,0,0,0,325,324,1,
  	0,0,0,326,57,1,0,0,0,327,332,3,44,22,0,328,329,5,19,0,0,329,331,3,44,
  	22,0,330,328,1,0,0,0,331,334,1,0,0,0,332,330,1,0,0,0,332,333,1,0,0,0,
  	333,59,1,0,0,0,334,332,1,0,0,0,335,343,5,11,0,0,336,343,5,46,0,0,337,
  	343,5,47,0,0,338,339,5,12,0,0,339,340,3,42,21,0,340,341,5,13,0,0,341,
  	343,1,0,0,0,342,335,1,0,0,0,342,336,1,0,0,0,342,337,1,0,0,0,342,338,1,
  	0,0,0,343,61,1,0,0,0,344,345,3,20,10,0,345,63,1,0,0,0,37,67,77,83,95,
  	102,110,118,122,130,140,145,148,156,164,166,174,181,189,192,201,208,214,
  	219,223,226,235,242,250,260,283,285,303,309,320,325,332,342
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
    while (_la == KParser::CLASS_KW) {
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
    enterOuterAlt(_localctx, 1);
    setState(72);
    classDecl();
   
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
    setState(74);
    match(KParser::CLASS_KW);
    setState(75);
    match(KParser::Identifier);
    setState(77);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LT) {
      setState(76);
      typeParams();
    }
    setState(79);
    match(KParser::LBRACE);
    setState(83);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(80);
      classMember();
      setState(85);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(86);
    match(KParser::RBRACE);
    setState(87);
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
    setState(89);
    match(KParser::LT);
    setState(90);
    match(KParser::Identifier);
    setState(95);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(91);
      match(KParser::COMMA);
      setState(92);
      match(KParser::Identifier);
      setState(97);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(98);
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
    setState(102);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 4, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(100);
      functionDef();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(101);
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
    setState(104);
    type();
    setState(105);
    initDeclarator();
    setState(110);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(106);
      match(KParser::COMMA);
      setState(107);
      initDeclarator();
      setState(112);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(113);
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
    setState(115);
    declarator();
    setState(118);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::ASSIGN) {
      setState(116);
      match(KParser::ASSIGN);
      setState(117);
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
    setState(122);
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
        setState(120);
        assignExpr();
        break;
      }

      case KParser::LBRACK: {
        enterOuterAlt(_localctx, 2);
        setState(121);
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

tree::TerminalNode* KParser::ArrayInitContext::STAR() {
  return getToken(KParser::STAR, 0);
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
    setState(140);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 9, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(124);
      match(KParser::LBRACK);
      setState(125);
      assignExpr();
      setState(130);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == KParser::COMMA) {
        setState(126);
        match(KParser::COMMA);
        setState(127);
        assignExpr();
        setState(132);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      setState(133);
      match(KParser::RBRACK);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(135);
      match(KParser::LBRACK);
      setState(136);
      assignExpr();
      setState(137);
      match(KParser::STAR);
      setState(138);
      match(KParser::RBRACK);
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
    setState(142);
    match(KParser::Identifier);
    setState(148);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LBRACK) {
      setState(143);
      match(KParser::LBRACK);
      setState(145);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == KParser::IntLiteral) {
        setState(144);
        match(KParser::IntLiteral);
      }
      setState(147);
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
    setState(150);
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
    setState(152);
    returnType();
    setState(153);
    match(KParser::Identifier);
    setState(154);
    match(KParser::LPAREN);
    setState(156);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(155);
      paramList();
    }
    setState(158);
    match(KParser::RPAREN);
    setState(159);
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
    setState(166);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW: {
        _localctx = _tracker.createInstance<KParser::ScalarTypeContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(161);
        typeSpec();
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::NamedTypeContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(162);
        match(KParser::Identifier);
        setState(164);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == KParser::LT) {
          setState(163);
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
    setState(168);
    match(KParser::LT);
    setState(169);
    type();
    setState(174);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(170);
      match(KParser::COMMA);
      setState(171);
      type();
      setState(176);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(177);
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
    setState(181);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 1);
        setState(179);
        type();
        break;
      }

      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(180);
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
    setState(192);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 1);
        setState(183);
        match(KParser::VOID_KW);
        break;
      }

      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 2);
        setState(184);
        param();
        setState(189);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == KParser::COMMA) {
          setState(185);
          match(KParser::COMMA);
          setState(186);
          param();
          setState(191);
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
    setState(194);
    type();
    setState(195);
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
    setState(197);
    match(KParser::LBRACE);
    setState(201);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 2476100513242812) != 0)) {
      setState(198);
      blockItem();
      setState(203);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(204);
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
    setState(208);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 20, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(206);
      declaration();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(207);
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
//----------------- AsmStatementContext ------------------------------------------------------------------

tree::TerminalNode* KParser::AsmStatementContext::ASM_BEGIN() {
  return getToken(KParser::ASM_BEGIN, 0);
}

tree::TerminalNode* KParser::AsmStatementContext::ASM_END() {
  return getToken(KParser::ASM_END, 0);
}

tree::TerminalNode* KParser::AsmStatementContext::ASM_TEXT() {
  return getToken(KParser::ASM_TEXT, 0);
}

KParser::AsmStatementContext::AsmStatementContext(StatementContext *ctx) { copyFrom(ctx); }


std::any KParser::AsmStatementContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<KParserVisitor*>(visitor))
    return parserVisitor->visitAsmStatement(this);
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
    setState(226);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::LBRACE: {
        _localctx = _tracker.createInstance<KParser::BlockStatementContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(210);
        block();
        break;
      }

      case KParser::IF_KW: {
        _localctx = _tracker.createInstance<KParser::IfStatementContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(211);
        ifStmt();
        break;
      }

      case KParser::RETURN_KW: {
        _localctx = _tracker.createInstance<KParser::ReturnStatementContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(212);
        match(KParser::RETURN_KW);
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

      case KParser::ASM_BEGIN: {
        _localctx = _tracker.createInstance<KParser::AsmStatementContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(217);
        match(KParser::ASM_BEGIN);
        setState(219);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == KParser::ASM_TEXT) {
          setState(218);
          antlrcpp::downCast<AsmStatementContext *>(_localctx)->text = match(KParser::ASM_TEXT);
        }
        setState(221);
        match(KParser::ASM_END);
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
        enterOuterAlt(_localctx, 5);
        setState(223);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(222);
          expr();
        }
        setState(225);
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
    setState(228);
    match(KParser::IF_KW);
    setState(229);
    match(KParser::LPAREN);
    setState(230);
    expr();
    setState(231);
    match(KParser::RPAREN);
    setState(232);
    statement();
    setState(235);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 25, _ctx)) {
    case 1: {
      setState(233);
      match(KParser::ELSE_KW);
      setState(234);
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
    setState(237);
    assignExpr();
    setState(242);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(238);
      match(KParser::COMMA);
      setState(239);
      assignExpr();
      setState(244);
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
    setState(250);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 27, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::AssignContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(245);
      unary();
      setState(246);
      assignOp();
      setState(247);
      assignExpr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::PlainTernaryContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(249);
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
    setState(252);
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
    setState(254);
    binary(0);
    setState(260);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::QUESTION) {
      setState(255);
      match(KParser::QUESTION);
      setState(256);
      expr();
      setState(257);
      match(KParser::COLON);
      setState(258);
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

    setState(263);
    unary();
    _ctx->stop = _input->LT(-1);
    setState(285);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 30, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty())
          triggerExitRuleEvent();
        previousContext = _localctx;
        setState(283);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 29, _ctx)) {
        case 1: {
          auto newContext = _tracker.createInstance<MulDivModContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(265);

          if (!(precpred(_ctx, 7))) throw FailedPredicateException(this, "precpred(_ctx, 7)");
          setState(266);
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
          setState(267);
          binary(8);
          break;
        }

        case 2: {
          auto newContext = _tracker.createInstance<AddSubContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(268);

          if (!(precpred(_ctx, 6))) throw FailedPredicateException(this, "precpred(_ctx, 6)");
          setState(269);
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
          setState(270);
          binary(7);
          break;
        }

        case 3: {
          auto newContext = _tracker.createInstance<RelationalContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(271);

          if (!(precpred(_ctx, 5))) throw FailedPredicateException(this, "precpred(_ctx, 5)");
          setState(272);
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
          setState(273);
          binary(6);
          break;
        }

        case 4: {
          auto newContext = _tracker.createInstance<EqualityContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(274);

          if (!(precpred(_ctx, 4))) throw FailedPredicateException(this, "precpred(_ctx, 4)");
          setState(275);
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
          setState(276);
          binary(5);
          break;
        }

        case 5: {
          auto newContext = _tracker.createInstance<LogicalAndContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(277);

          if (!(precpred(_ctx, 3))) throw FailedPredicateException(this, "precpred(_ctx, 3)");
          setState(278);
          antlrcpp::downCast<LogicalAndContext *>(_localctx)->op = match(KParser::ANDAND);
          setState(279);
          binary(4);
          break;
        }

        case 6: {
          auto newContext = _tracker.createInstance<LogicalOrContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(280);

          if (!(precpred(_ctx, 2))) throw FailedPredicateException(this, "precpred(_ctx, 2)");
          setState(281);
          antlrcpp::downCast<LogicalOrContext *>(_localctx)->op = match(KParser::OROR);
          setState(282);
          binary(3);
          break;
        }

        default:
          break;
        } 
      }
      setState(287);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 30, _ctx);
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
    setState(303);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 31, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::UnaryOpContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(288);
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
      setState(289);
      unary();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::SizeofTypeExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(290);
      match(KParser::SIZEOF_KW);
      setState(291);
      match(KParser::LPAREN);
      setState(292);
      typeName();
      setState(293);
      match(KParser::RPAREN);
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<KParser::SizeofExprExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(295);
      match(KParser::SIZEOF_KW);
      setState(296);
      unary();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<KParser::CastExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(297);
      match(KParser::LPAREN);
      setState(298);
      typeName();
      setState(299);
      match(KParser::RPAREN);
      setState(300);
      unary();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<KParser::PostfixUnaryContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(302);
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
    setState(305);
    primary();
    setState(309);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 32, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(306);
        postfixOp(); 
      }
      setState(311);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 32, _ctx);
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
    setState(325);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::LBRACK: {
        _localctx = _tracker.createInstance<KParser::IndexOpContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(312);
        match(KParser::LBRACK);
        setState(313);
        expr();
        setState(314);
        match(KParser::RBRACK);
        break;
      }

      case KParser::DOT: {
        _localctx = _tracker.createInstance<KParser::MemberOpContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(316);
        match(KParser::DOT);
        setState(317);
        match(KParser::Identifier);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::CallOpContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(318);
        match(KParser::LPAREN);
        setState(320);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(319);
          argList();
        }
        setState(322);
        match(KParser::RPAREN);
        break;
      }

      case KParser::INC: {
        _localctx = _tracker.createInstance<KParser::PostIncOpContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(323);
        match(KParser::INC);
        break;
      }

      case KParser::DEC: {
        _localctx = _tracker.createInstance<KParser::PostDecOpContext>(_localctx);
        enterOuterAlt(_localctx, 5);
        setState(324);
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
    setState(327);
    assignExpr();
    setState(332);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(328);
      match(KParser::COMMA);
      setState(329);
      assignExpr();
      setState(334);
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
    setState(342);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::THIS_KW: {
        _localctx = _tracker.createInstance<KParser::ThisExprContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(335);
        match(KParser::THIS_KW);
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::IdentExprContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(336);
        match(KParser::Identifier);
        break;
      }

      case KParser::IntLiteral: {
        _localctx = _tracker.createInstance<KParser::IntLitExprContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(337);
        match(KParser::IntLiteral);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::ParenExprContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(338);
        match(KParser::LPAREN);
        setState(339);
        expr();
        setState(340);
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
    setState(344);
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
