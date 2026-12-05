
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
      "declaration", "initDeclarator", "declarator", "typeSpec", "functionDef", 
      "type", "typeArgs", "returnType", "paramList", "param", "block", "blockItem", 
      "statement", "ifStmt", "expr", "assignExpr", "assignOp", "ternary", 
      "binary", "unary", "postfix", "postfixOp", "argList", "primary", "typeName"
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
  	4,1,50,319,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,2,16,7,16,2,17,7,17,2,18,7,18,2,19,7,19,2,20,7,20,2,21,7,
  	21,2,22,7,22,2,23,7,23,2,24,7,24,2,25,7,25,2,26,7,26,2,27,7,27,2,28,7,
  	28,2,29,7,29,1,0,5,0,62,8,0,10,0,12,0,65,9,0,1,0,1,0,1,1,1,1,1,1,3,1,
  	72,8,1,1,2,1,2,1,2,3,2,77,8,2,1,2,1,2,5,2,81,8,2,10,2,12,2,84,9,2,1,2,
  	1,2,1,2,1,3,1,3,1,3,1,3,5,3,93,8,3,10,3,12,3,96,9,3,1,3,1,3,1,4,1,4,3,
  	4,102,8,4,1,5,1,5,1,5,1,5,5,5,108,8,5,10,5,12,5,111,9,5,1,5,1,5,1,6,1,
  	6,1,6,3,6,118,8,6,1,7,1,7,1,7,3,7,123,8,7,1,7,3,7,126,8,7,1,8,1,8,1,9,
  	1,9,1,9,1,9,3,9,134,8,9,1,9,1,9,1,9,1,10,1,10,1,10,3,10,142,8,10,3,10,
  	144,8,10,1,11,1,11,1,11,1,11,5,11,150,8,11,10,11,12,11,153,9,11,1,11,
  	1,11,1,12,1,12,3,12,159,8,12,1,13,1,13,1,13,1,13,5,13,165,8,13,10,13,
  	12,13,168,9,13,3,13,170,8,13,1,14,1,14,1,14,1,15,1,15,5,15,177,8,15,10,
  	15,12,15,180,9,15,1,15,1,15,1,16,1,16,3,16,186,8,16,1,17,1,17,1,17,1,
  	17,3,17,192,8,17,1,17,1,17,3,17,196,8,17,1,17,3,17,199,8,17,1,18,1,18,
  	1,18,1,18,1,18,1,18,1,18,3,18,208,8,18,1,19,1,19,1,19,5,19,213,8,19,10,
  	19,12,19,216,9,19,1,20,1,20,1,20,1,20,1,20,3,20,223,8,20,1,21,1,21,1,
  	22,1,22,1,22,1,22,1,22,1,22,3,22,233,8,22,1,23,1,23,1,23,1,23,1,23,1,
  	23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,23,1,
  	23,1,23,5,23,256,8,23,10,23,12,23,259,9,23,1,24,1,24,1,24,1,24,1,24,1,
  	24,1,24,1,24,1,24,1,24,1,24,1,24,1,24,1,24,1,24,3,24,276,8,24,1,25,1,
  	25,5,25,280,8,25,10,25,12,25,283,9,25,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,3,26,293,8,26,1,26,1,26,1,26,3,26,298,8,26,1,27,1,27,1,27,5,27,
  	303,8,27,10,27,12,27,306,9,27,1,28,1,28,1,28,1,28,1,28,1,28,1,28,3,28,
  	315,8,28,1,29,1,29,1,29,0,1,46,30,0,2,4,6,8,10,12,14,16,18,20,22,24,26,
  	28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,58,0,7,1,0,2,5,2,0,21,21,
  	37,41,2,0,22,22,26,27,2,0,23,23,28,28,1,0,29,32,1,0,33,34,3,0,23,25,28,
  	28,42,43,337,0,63,1,0,0,0,2,71,1,0,0,0,4,73,1,0,0,0,6,88,1,0,0,0,8,101,
  	1,0,0,0,10,103,1,0,0,0,12,114,1,0,0,0,14,119,1,0,0,0,16,127,1,0,0,0,18,
  	129,1,0,0,0,20,143,1,0,0,0,22,145,1,0,0,0,24,158,1,0,0,0,26,169,1,0,0,
  	0,28,171,1,0,0,0,30,174,1,0,0,0,32,185,1,0,0,0,34,198,1,0,0,0,36,200,
  	1,0,0,0,38,209,1,0,0,0,40,222,1,0,0,0,42,224,1,0,0,0,44,226,1,0,0,0,46,
  	234,1,0,0,0,48,275,1,0,0,0,50,277,1,0,0,0,52,297,1,0,0,0,54,299,1,0,0,
  	0,56,314,1,0,0,0,58,316,1,0,0,0,60,62,3,2,1,0,61,60,1,0,0,0,62,65,1,0,
  	0,0,63,61,1,0,0,0,63,64,1,0,0,0,64,66,1,0,0,0,65,63,1,0,0,0,66,67,5,0,
  	0,1,67,1,1,0,0,0,68,72,3,4,2,0,69,72,3,18,9,0,70,72,3,10,5,0,71,68,1,
  	0,0,0,71,69,1,0,0,0,71,70,1,0,0,0,72,3,1,0,0,0,73,74,5,1,0,0,74,76,5,
  	46,0,0,75,77,3,6,3,0,76,75,1,0,0,0,76,77,1,0,0,0,77,78,1,0,0,0,78,82,
  	5,16,0,0,79,81,3,8,4,0,80,79,1,0,0,0,81,84,1,0,0,0,82,80,1,0,0,0,82,83,
  	1,0,0,0,83,85,1,0,0,0,84,82,1,0,0,0,85,86,5,17,0,0,86,87,5,18,0,0,87,
  	5,1,0,0,0,88,89,5,31,0,0,89,94,5,46,0,0,90,91,5,19,0,0,91,93,5,46,0,0,
  	92,90,1,0,0,0,93,96,1,0,0,0,94,92,1,0,0,0,94,95,1,0,0,0,95,97,1,0,0,0,
  	96,94,1,0,0,0,97,98,5,32,0,0,98,7,1,0,0,0,99,102,3,18,9,0,100,102,3,10,
  	5,0,101,99,1,0,0,0,101,100,1,0,0,0,102,9,1,0,0,0,103,104,3,20,10,0,104,
  	109,3,12,6,0,105,106,5,19,0,0,106,108,3,12,6,0,107,105,1,0,0,0,108,111,
  	1,0,0,0,109,107,1,0,0,0,109,110,1,0,0,0,110,112,1,0,0,0,111,109,1,0,0,
  	0,112,113,5,18,0,0,113,11,1,0,0,0,114,117,3,14,7,0,115,116,5,21,0,0,116,
  	118,3,40,20,0,117,115,1,0,0,0,117,118,1,0,0,0,118,13,1,0,0,0,119,125,
  	5,46,0,0,120,122,5,14,0,0,121,123,5,47,0,0,122,121,1,0,0,0,122,123,1,
  	0,0,0,123,124,1,0,0,0,124,126,5,15,0,0,125,120,1,0,0,0,125,126,1,0,0,
  	0,126,15,1,0,0,0,127,128,7,0,0,0,128,17,1,0,0,0,129,130,3,24,12,0,130,
  	131,5,46,0,0,131,133,5,12,0,0,132,134,3,26,13,0,133,132,1,0,0,0,133,134,
  	1,0,0,0,134,135,1,0,0,0,135,136,5,13,0,0,136,137,3,30,15,0,137,19,1,0,
  	0,0,138,144,3,16,8,0,139,141,5,46,0,0,140,142,3,22,11,0,141,140,1,0,0,
  	0,141,142,1,0,0,0,142,144,1,0,0,0,143,138,1,0,0,0,143,139,1,0,0,0,144,
  	21,1,0,0,0,145,146,5,31,0,0,146,151,3,20,10,0,147,148,5,19,0,0,148,150,
  	3,20,10,0,149,147,1,0,0,0,150,153,1,0,0,0,151,149,1,0,0,0,151,152,1,0,
  	0,0,152,154,1,0,0,0,153,151,1,0,0,0,154,155,5,32,0,0,155,23,1,0,0,0,156,
  	159,3,20,10,0,157,159,5,6,0,0,158,156,1,0,0,0,158,157,1,0,0,0,159,25,
  	1,0,0,0,160,170,5,6,0,0,161,166,3,28,14,0,162,163,5,19,0,0,163,165,3,
  	28,14,0,164,162,1,0,0,0,165,168,1,0,0,0,166,164,1,0,0,0,166,167,1,0,0,
  	0,167,170,1,0,0,0,168,166,1,0,0,0,169,160,1,0,0,0,169,161,1,0,0,0,170,
  	27,1,0,0,0,171,172,3,20,10,0,172,173,3,14,7,0,173,29,1,0,0,0,174,178,
  	5,16,0,0,175,177,3,32,16,0,176,175,1,0,0,0,177,180,1,0,0,0,178,176,1,
  	0,0,0,178,179,1,0,0,0,179,181,1,0,0,0,180,178,1,0,0,0,181,182,5,17,0,
  	0,182,31,1,0,0,0,183,186,3,10,5,0,184,186,3,34,17,0,185,183,1,0,0,0,185,
  	184,1,0,0,0,186,33,1,0,0,0,187,199,3,30,15,0,188,199,3,36,18,0,189,191,
  	5,9,0,0,190,192,3,38,19,0,191,190,1,0,0,0,191,192,1,0,0,0,192,193,1,0,
  	0,0,193,199,5,18,0,0,194,196,3,38,19,0,195,194,1,0,0,0,195,196,1,0,0,
  	0,196,197,1,0,0,0,197,199,5,18,0,0,198,187,1,0,0,0,198,188,1,0,0,0,198,
  	189,1,0,0,0,198,195,1,0,0,0,199,35,1,0,0,0,200,201,5,7,0,0,201,202,5,
  	12,0,0,202,203,3,38,19,0,203,204,5,13,0,0,204,207,3,34,17,0,205,206,5,
  	8,0,0,206,208,3,34,17,0,207,205,1,0,0,0,207,208,1,0,0,0,208,37,1,0,0,
  	0,209,214,3,40,20,0,210,211,5,19,0,0,211,213,3,40,20,0,212,210,1,0,0,
  	0,213,216,1,0,0,0,214,212,1,0,0,0,214,215,1,0,0,0,215,39,1,0,0,0,216,
  	214,1,0,0,0,217,218,3,48,24,0,218,219,3,42,21,0,219,220,3,40,20,0,220,
  	223,1,0,0,0,221,223,3,44,22,0,222,217,1,0,0,0,222,221,1,0,0,0,223,41,
  	1,0,0,0,224,225,7,1,0,0,225,43,1,0,0,0,226,232,3,46,23,0,227,228,5,44,
  	0,0,228,229,3,38,19,0,229,230,5,45,0,0,230,231,3,44,22,0,231,233,1,0,
  	0,0,232,227,1,0,0,0,232,233,1,0,0,0,233,45,1,0,0,0,234,235,6,23,-1,0,
  	235,236,3,48,24,0,236,257,1,0,0,0,237,238,10,7,0,0,238,239,7,2,0,0,239,
  	256,3,46,23,8,240,241,10,6,0,0,241,242,7,3,0,0,242,256,3,46,23,7,243,
  	244,10,5,0,0,244,245,7,4,0,0,245,256,3,46,23,6,246,247,10,4,0,0,247,248,
  	7,5,0,0,248,256,3,46,23,5,249,250,10,3,0,0,250,251,5,35,0,0,251,256,3,
  	46,23,4,252,253,10,2,0,0,253,254,5,36,0,0,254,256,3,46,23,3,255,237,1,
  	0,0,0,255,240,1,0,0,0,255,243,1,0,0,0,255,246,1,0,0,0,255,249,1,0,0,0,
  	255,252,1,0,0,0,256,259,1,0,0,0,257,255,1,0,0,0,257,258,1,0,0,0,258,47,
  	1,0,0,0,259,257,1,0,0,0,260,261,7,6,0,0,261,276,3,48,24,0,262,263,5,10,
  	0,0,263,264,5,12,0,0,264,265,3,58,29,0,265,266,5,13,0,0,266,276,1,0,0,
  	0,267,268,5,10,0,0,268,276,3,48,24,0,269,270,5,12,0,0,270,271,3,58,29,
  	0,271,272,5,13,0,0,272,273,3,48,24,0,273,276,1,0,0,0,274,276,3,50,25,
  	0,275,260,1,0,0,0,275,262,1,0,0,0,275,267,1,0,0,0,275,269,1,0,0,0,275,
  	274,1,0,0,0,276,49,1,0,0,0,277,281,3,56,28,0,278,280,3,52,26,0,279,278,
  	1,0,0,0,280,283,1,0,0,0,281,279,1,0,0,0,281,282,1,0,0,0,282,51,1,0,0,
  	0,283,281,1,0,0,0,284,285,5,14,0,0,285,286,3,38,19,0,286,287,5,15,0,0,
  	287,298,1,0,0,0,288,289,5,20,0,0,289,298,5,46,0,0,290,292,5,12,0,0,291,
  	293,3,54,27,0,292,291,1,0,0,0,292,293,1,0,0,0,293,294,1,0,0,0,294,298,
  	5,13,0,0,295,298,5,42,0,0,296,298,5,43,0,0,297,284,1,0,0,0,297,288,1,
  	0,0,0,297,290,1,0,0,0,297,295,1,0,0,0,297,296,1,0,0,0,298,53,1,0,0,0,
  	299,304,3,40,20,0,300,301,5,19,0,0,301,303,3,40,20,0,302,300,1,0,0,0,
  	303,306,1,0,0,0,304,302,1,0,0,0,304,305,1,0,0,0,305,55,1,0,0,0,306,304,
  	1,0,0,0,307,315,5,11,0,0,308,315,5,46,0,0,309,315,5,47,0,0,310,311,5,
  	12,0,0,311,312,3,38,19,0,312,313,5,13,0,0,313,315,1,0,0,0,314,307,1,0,
  	0,0,314,308,1,0,0,0,314,309,1,0,0,0,314,310,1,0,0,0,315,57,1,0,0,0,316,
  	317,3,16,8,0,317,59,1,0,0,0,34,63,71,76,82,94,101,109,117,122,125,133,
  	141,143,151,158,166,169,178,185,191,195,198,207,214,222,232,255,257,275,
  	281,292,297,304,314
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
    setState(63);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177790) != 0)) {
      setState(60);
      externalDecl();
      setState(65);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(66);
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
    setState(71);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 1, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(68);
      classDecl();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(69);
      functionDef();
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(70);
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
    setState(73);
    match(KParser::CLASS_KW);
    setState(74);
    match(KParser::Identifier);
    setState(76);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LT) {
      setState(75);
      typeParams();
    }
    setState(78);
    match(KParser::LBRACE);
    setState(82);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(79);
      classMember();
      setState(84);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(85);
    match(KParser::RBRACE);
    setState(86);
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
    setState(88);
    match(KParser::LT);
    setState(89);
    match(KParser::Identifier);
    setState(94);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(90);
      match(KParser::COMMA);
      setState(91);
      match(KParser::Identifier);
      setState(96);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(97);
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
    setState(101);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 5, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(99);
      functionDef();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(100);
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
    setState(103);
    type();
    setState(104);
    initDeclarator();
    setState(109);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(105);
      match(KParser::COMMA);
      setState(106);
      initDeclarator();
      setState(111);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(112);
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

KParser::AssignExprContext* KParser::InitDeclaratorContext::assignExpr() {
  return getRuleContext<KParser::AssignExprContext>(0);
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
    setState(114);
    declarator();
    setState(117);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::ASSIGN) {
      setState(115);
      match(KParser::ASSIGN);
      setState(116);
      assignExpr();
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
  enterRule(_localctx, 14, KParser::RuleDeclarator);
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
    setState(119);
    match(KParser::Identifier);
    setState(125);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::LBRACK) {
      setState(120);
      match(KParser::LBRACK);
      setState(122);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == KParser::IntLiteral) {
        setState(121);
        match(KParser::IntLiteral);
      }
      setState(124);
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
  enterRule(_localctx, 16, KParser::RuleTypeSpec);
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
  enterRule(_localctx, 18, KParser::RuleFunctionDef);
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
    setState(129);
    returnType();
    setState(130);
    match(KParser::Identifier);
    setState(131);
    match(KParser::LPAREN);
    setState(133);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 70368744177788) != 0)) {
      setState(132);
      paramList();
    }
    setState(135);
    match(KParser::RPAREN);
    setState(136);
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
  enterRule(_localctx, 20, KParser::RuleType);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(143);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW: {
        _localctx = _tracker.createInstance<KParser::ScalarTypeContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(138);
        typeSpec();
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::NamedTypeContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(139);
        match(KParser::Identifier);
        setState(141);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == KParser::LT) {
          setState(140);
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
  enterRule(_localctx, 22, KParser::RuleTypeArgs);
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
    setState(145);
    match(KParser::LT);
    setState(146);
    type();
    setState(151);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(147);
      match(KParser::COMMA);
      setState(148);
      type();
      setState(153);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(154);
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
  enterRule(_localctx, 24, KParser::RuleReturnType);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(158);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 1);
        setState(156);
        type();
        break;
      }

      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(157);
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
  enterRule(_localctx, 26, KParser::RuleParamList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(169);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::VOID_KW: {
        enterOuterAlt(_localctx, 1);
        setState(160);
        match(KParser::VOID_KW);
        break;
      }

      case KParser::INT8_KW:
      case KParser::INT16_KW:
      case KParser::INT32_KW:
      case KParser::INT64_KW:
      case KParser::Identifier: {
        enterOuterAlt(_localctx, 2);
        setState(161);
        param();
        setState(166);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == KParser::COMMA) {
          setState(162);
          match(KParser::COMMA);
          setState(163);
          param();
          setState(168);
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
  enterRule(_localctx, 28, KParser::RuleParam);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(171);
    type();
    setState(172);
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
  enterRule(_localctx, 30, KParser::RuleBlock);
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
    setState(174);
    match(KParser::LBRACE);
    setState(178);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 224300699557564) != 0)) {
      setState(175);
      blockItem();
      setState(180);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(181);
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
  enterRule(_localctx, 32, KParser::RuleBlockItem);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(185);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 18, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(183);
      declaration();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(184);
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
  enterRule(_localctx, 34, KParser::RuleStatement);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(198);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::LBRACE: {
        _localctx = _tracker.createInstance<KParser::BlockStatementContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(187);
        block();
        break;
      }

      case KParser::IF_KW: {
        _localctx = _tracker.createInstance<KParser::IfStatementContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(188);
        ifStmt();
        break;
      }

      case KParser::RETURN_KW: {
        _localctx = _tracker.createInstance<KParser::ReturnStatementContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(189);
        match(KParser::RETURN_KW);
        setState(191);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(190);
          expr();
        }
        setState(193);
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
        setState(195);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(194);
          expr();
        }
        setState(197);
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
  enterRule(_localctx, 36, KParser::RuleIfStmt);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(200);
    match(KParser::IF_KW);
    setState(201);
    match(KParser::LPAREN);
    setState(202);
    expr();
    setState(203);
    match(KParser::RPAREN);
    setState(204);
    statement();
    setState(207);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 22, _ctx)) {
    case 1: {
      setState(205);
      match(KParser::ELSE_KW);
      setState(206);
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
  enterRule(_localctx, 38, KParser::RuleExpr);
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
    setState(209);
    assignExpr();
    setState(214);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(210);
      match(KParser::COMMA);
      setState(211);
      assignExpr();
      setState(216);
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
  enterRule(_localctx, 40, KParser::RuleAssignExpr);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(222);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 24, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::AssignContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(217);
      unary();
      setState(218);
      assignOp();
      setState(219);
      assignExpr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::PlainTernaryContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(221);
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
  enterRule(_localctx, 42, KParser::RuleAssignOp);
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
    setState(224);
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
  enterRule(_localctx, 44, KParser::RuleTernary);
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
    setState(226);
    binary(0);
    setState(232);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == KParser::QUESTION) {
      setState(227);
      match(KParser::QUESTION);
      setState(228);
      expr();
      setState(229);
      match(KParser::COLON);
      setState(230);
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
  size_t startState = 46;
  enterRecursionRule(_localctx, 46, KParser::RuleBinary, precedence);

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

    setState(235);
    unary();
    _ctx->stop = _input->LT(-1);
    setState(257);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 27, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty())
          triggerExitRuleEvent();
        previousContext = _localctx;
        setState(255);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 26, _ctx)) {
        case 1: {
          auto newContext = _tracker.createInstance<MulDivModContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(237);

          if (!(precpred(_ctx, 7))) throw FailedPredicateException(this, "precpred(_ctx, 7)");
          setState(238);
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
          setState(239);
          binary(8);
          break;
        }

        case 2: {
          auto newContext = _tracker.createInstance<AddSubContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(240);

          if (!(precpred(_ctx, 6))) throw FailedPredicateException(this, "precpred(_ctx, 6)");
          setState(241);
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
          setState(242);
          binary(7);
          break;
        }

        case 3: {
          auto newContext = _tracker.createInstance<RelationalContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(243);

          if (!(precpred(_ctx, 5))) throw FailedPredicateException(this, "precpred(_ctx, 5)");
          setState(244);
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
          setState(245);
          binary(6);
          break;
        }

        case 4: {
          auto newContext = _tracker.createInstance<EqualityContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(246);

          if (!(precpred(_ctx, 4))) throw FailedPredicateException(this, "precpred(_ctx, 4)");
          setState(247);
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
          setState(248);
          binary(5);
          break;
        }

        case 5: {
          auto newContext = _tracker.createInstance<LogicalAndContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(249);

          if (!(precpred(_ctx, 3))) throw FailedPredicateException(this, "precpred(_ctx, 3)");
          setState(250);
          antlrcpp::downCast<LogicalAndContext *>(_localctx)->op = match(KParser::ANDAND);
          setState(251);
          binary(4);
          break;
        }

        case 6: {
          auto newContext = _tracker.createInstance<LogicalOrContext>(_tracker.createInstance<BinaryContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleBinary);
          setState(252);

          if (!(precpred(_ctx, 2))) throw FailedPredicateException(this, "precpred(_ctx, 2)");
          setState(253);
          antlrcpp::downCast<LogicalOrContext *>(_localctx)->op = match(KParser::OROR);
          setState(254);
          binary(3);
          break;
        }

        default:
          break;
        } 
      }
      setState(259);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 27, _ctx);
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
  enterRule(_localctx, 48, KParser::RuleUnary);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(275);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 28, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<KParser::UnaryOpContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(260);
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
      setState(261);
      unary();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<KParser::SizeofTypeExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(262);
      match(KParser::SIZEOF_KW);
      setState(263);
      match(KParser::LPAREN);
      setState(264);
      typeName();
      setState(265);
      match(KParser::RPAREN);
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<KParser::SizeofExprExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(267);
      match(KParser::SIZEOF_KW);
      setState(268);
      unary();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<KParser::CastExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(269);
      match(KParser::LPAREN);
      setState(270);
      typeName();
      setState(271);
      match(KParser::RPAREN);
      setState(272);
      unary();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<KParser::PostfixUnaryContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(274);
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
  enterRule(_localctx, 50, KParser::RulePostfix);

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
    setState(277);
    primary();
    setState(281);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 29, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(278);
        postfixOp(); 
      }
      setState(283);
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
  enterRule(_localctx, 52, KParser::RulePostfixOp);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(297);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::LBRACK: {
        _localctx = _tracker.createInstance<KParser::IndexOpContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(284);
        match(KParser::LBRACK);
        setState(285);
        expr();
        setState(286);
        match(KParser::RBRACK);
        break;
      }

      case KParser::DOT: {
        _localctx = _tracker.createInstance<KParser::MemberOpContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(288);
        match(KParser::DOT);
        setState(289);
        match(KParser::Identifier);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::CallOpContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(290);
        match(KParser::LPAREN);
        setState(292);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 224300699229184) != 0)) {
          setState(291);
          argList();
        }
        setState(294);
        match(KParser::RPAREN);
        break;
      }

      case KParser::INC: {
        _localctx = _tracker.createInstance<KParser::PostIncOpContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(295);
        match(KParser::INC);
        break;
      }

      case KParser::DEC: {
        _localctx = _tracker.createInstance<KParser::PostDecOpContext>(_localctx);
        enterOuterAlt(_localctx, 5);
        setState(296);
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
  enterRule(_localctx, 54, KParser::RuleArgList);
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
    setState(299);
    assignExpr();
    setState(304);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == KParser::COMMA) {
      setState(300);
      match(KParser::COMMA);
      setState(301);
      assignExpr();
      setState(306);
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
  enterRule(_localctx, 56, KParser::RulePrimary);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(314);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case KParser::THIS_KW: {
        _localctx = _tracker.createInstance<KParser::ThisExprContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(307);
        match(KParser::THIS_KW);
        break;
      }

      case KParser::Identifier: {
        _localctx = _tracker.createInstance<KParser::IdentExprContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(308);
        match(KParser::Identifier);
        break;
      }

      case KParser::IntLiteral: {
        _localctx = _tracker.createInstance<KParser::IntLitExprContext>(_localctx);
        enterOuterAlt(_localctx, 3);
        setState(309);
        match(KParser::IntLiteral);
        break;
      }

      case KParser::LPAREN: {
        _localctx = _tracker.createInstance<KParser::ParenExprContext>(_localctx);
        enterOuterAlt(_localctx, 4);
        setState(310);
        match(KParser::LPAREN);
        setState(311);
        expr();
        setState(312);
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
  enterRule(_localctx, 58, KParser::RuleTypeName);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(316);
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
    case 23: return binarySempred(antlrcpp::downCast<BinaryContext *>(context), predicateIndex);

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
