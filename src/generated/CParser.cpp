
// Generated from /Users/tom/projects/rcc/grammar/c/CParser.g4 by ANTLR 4.13.2


#include "CParserVisitor.h"

#include "CParser.h"


using namespace antlrcpp;

using namespace antlr4;

namespace {

struct CParserStaticData final {
  CParserStaticData(std::vector<std::string> ruleNames,
                        std::vector<std::string> literalNames,
                        std::vector<std::string> symbolicNames)
      : ruleNames(std::move(ruleNames)), literalNames(std::move(literalNames)),
        symbolicNames(std::move(symbolicNames)),
        vocabulary(this->literalNames, this->symbolicNames) {}

  CParserStaticData(const CParserStaticData&) = delete;
  CParserStaticData(CParserStaticData&&) = delete;
  CParserStaticData& operator=(const CParserStaticData&) = delete;
  CParserStaticData& operator=(CParserStaticData&&) = delete;

  std::vector<antlr4::dfa::DFA> decisionToDFA;
  antlr4::atn::PredictionContextCache sharedContextCache;
  const std::vector<std::string> ruleNames;
  const std::vector<std::string> literalNames;
  const std::vector<std::string> symbolicNames;
  const antlr4::dfa::Vocabulary vocabulary;
  antlr4::atn::SerializedATNView serializedATN;
  std::unique_ptr<antlr4::atn::ATN> atn;
};

::antlr4::internal::OnceFlag cparserParserOnceFlag;
#if ANTLR4_USE_THREAD_LOCAL_CACHE
static thread_local
#endif
std::unique_ptr<CParserStaticData> cparserParserStaticData = nullptr;

void cparserParserInitialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  if (cparserParserStaticData != nullptr) {
    return;
  }
#else
  assert(cparserParserStaticData == nullptr);
#endif
  auto staticData = std::make_unique<CParserStaticData>(
    std::vector<std::string>{
      "program", "typeSpec", "baseTypeSpec", "topLevelDecl", "structDecl", 
      "structMember", "funcPtrParamTypeList", "enumDecl", "enumMember", 
      "functionDecl", "returnTypeSpec", "paramList", "param", "globalDecl", 
      "externDeclarator", "globalDeclarator", "arrayInit", "arrayInitElem", 
      "block", "statement", "simpleStmt", "localDeclarator", "staticLocalDeclarator", 
      "switchCase", "assignOp", "expr", "condExpr", "argList"
    },
    std::vector<std::string>{
      "", "'int'", "'char'", "'short'", "'long'", "'float'", "'double'", 
      "'signed'", "'unsigned'", "'void'", "'sizeof'", "'if'", "'else'", 
      "'while'", "'for'", "'switch'", "'case'", "'default'", "'return'", 
      "'break'", "'continue'", "'goto'", "'extern'", "'static'", "'const'", 
      "'register'", "'volatile'", "'struct'", "'enum'", "'('", "')'", "'['", 
      "']'", "'{'", "", "'@'", "';'", "','", "'='", "'*'", "'&'", "'-'", 
      "'!'", "'~'", "'/'", "'%'", "'+'", "'<<'", "'>>'", "'<='", "'>='", 
      "'<'", "'>'", "'=='", "'!='", "'^'", "'|'", "'&&'", "'||'", "'+='", 
      "'-='", "'*='", "'/='", "'%='", "'&='", "'^='", "'|='", "'<<='", "'>>='", 
      "'++'", "'--'", "'\\u003F'", "':'", "'.'", "'->'"
    },
    std::vector<std::string>{
      "", "INT_KW", "CHAR_KW", "SHORT_KW", "LONG_KW", "FLOAT_KW", "DOUBLE_KW", 
      "SIGNED_KW", "UNSIGNED_KW", "VOID_KW", "SIZEOF_KW", "IF_KW", "ELSE_KW", 
      "WHILE_KW", "FOR_KW", "SWITCH_KW", "CASE_KW", "DEFAULT_KW", "RETURN_KW", 
      "BREAK_KW", "CONTINUE_KW", "GOTO_KW", "EXTERN_KW", "STATIC_KW", "CONST_KW", 
      "REGISTER_KW", "VOLATILE_KW", "STRUCT_KW", "ENUM_KW", "LPAREN", "RPAREN", 
      "LBRACK", "RBRACK", "LBRACE", "RBRACE", "AT", "SEMI", "COMMA", "ASSIGN", 
      "STAR", "AMP", "MINUS", "BANG", "TILDE", "SLASH", "PERCENT", "PLUS", 
      "SHL", "SHR", "LE", "GE", "LT", "GT", "EQ", "NE", "CARET", "PIPE", 
      "ANDAND", "OROR", "PLUSEQ", "MINUSEQ", "STAREQ", "SLASHEQ", "PERCENTEQ", 
      "AMPEQ", "CARETEQ", "PIPEEQ", "SHLEQ", "SHREQ", "INC", "DEC", "QUESTION", 
      "COLON", "DOT", "ARROW", "IDENT", "NUMBER", "FLOAT_NUMBER", "CHARLIT", 
      "STRINGLIT", "LINE_COMMENT", "BLOCK_COMMENT", "WS", "ASM_BEGIN", "ASM_TEXT", 
      "ASM_END"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,1,85,802,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,2,16,7,16,2,17,7,17,2,18,7,18,2,19,7,19,2,20,7,20,2,21,7,
  	21,2,22,7,22,2,23,7,23,2,24,7,24,2,25,7,25,2,26,7,26,2,27,7,27,1,0,5,
  	0,58,8,0,10,0,12,0,61,9,0,1,0,1,0,1,1,1,1,5,1,67,8,1,10,1,12,1,70,9,1,
  	1,1,1,1,4,1,74,8,1,11,1,12,1,75,3,1,78,8,1,1,2,3,2,81,8,2,1,2,1,2,3,2,
  	85,8,2,1,2,1,2,3,2,89,8,2,1,2,3,2,92,8,2,1,2,1,2,3,2,96,8,2,1,2,1,2,1,
  	2,3,2,101,8,2,1,2,3,2,104,8,2,1,2,1,2,3,2,108,8,2,1,2,1,2,1,2,1,2,1,2,
  	1,2,1,2,3,2,117,8,2,1,3,1,3,1,3,1,3,3,3,123,8,3,1,4,1,4,1,4,1,4,3,4,129,
  	8,4,1,4,1,4,4,4,133,8,4,11,4,12,4,134,1,4,1,4,1,4,1,5,1,5,1,5,1,5,1,5,
  	3,5,145,8,5,1,5,1,5,1,5,1,5,1,5,1,5,1,5,1,5,1,5,3,5,156,8,5,1,5,1,5,1,
  	5,3,5,161,8,5,1,6,1,6,1,6,5,6,166,8,6,10,6,12,6,169,9,6,1,6,3,6,172,8,
  	6,1,7,1,7,1,7,1,7,1,7,1,7,5,7,180,8,7,10,7,12,7,183,9,7,1,7,3,7,186,8,
  	7,1,7,1,7,1,7,1,8,1,8,1,8,3,8,194,8,8,1,8,3,8,197,8,8,1,9,1,9,1,9,1,9,
  	1,9,3,9,204,8,9,1,9,1,9,1,9,3,9,209,8,9,1,9,1,9,1,9,3,9,214,8,9,1,9,1,
  	9,1,9,1,9,3,9,220,8,9,1,9,1,9,1,9,3,9,225,8,9,1,9,1,9,3,9,229,8,9,1,9,
  	1,9,3,9,233,8,9,3,9,235,8,9,1,10,1,10,3,10,239,8,10,1,11,1,11,1,11,5,
  	11,244,8,11,10,11,12,11,247,9,11,1,11,3,11,250,8,11,1,12,3,12,253,8,12,
  	1,12,3,12,256,8,12,1,12,3,12,259,8,12,1,12,1,12,1,12,1,12,3,12,265,8,
  	12,1,12,3,12,268,8,12,1,12,3,12,271,8,12,1,12,1,12,1,12,1,12,1,12,1,12,
  	1,12,3,12,280,8,12,1,12,1,12,3,12,284,8,12,1,13,1,13,3,13,288,8,13,1,
  	13,3,13,291,8,13,1,13,1,13,1,13,1,13,5,13,297,8,13,10,13,12,13,300,9,
  	13,1,13,1,13,1,13,3,13,305,8,13,1,13,3,13,308,8,13,1,13,3,13,311,8,13,
  	1,13,1,13,1,13,1,13,5,13,317,8,13,10,13,12,13,320,9,13,1,13,1,13,3,13,
  	324,8,13,1,14,1,14,1,14,1,14,4,14,330,8,14,11,14,12,14,331,1,14,3,14,
  	335,8,14,1,15,1,15,1,15,1,15,4,15,341,8,15,11,15,12,15,342,1,15,1,15,
  	3,15,347,8,15,1,15,1,15,3,15,351,8,15,1,15,1,15,1,15,3,15,356,8,15,1,
  	15,1,15,3,15,360,8,15,3,15,362,8,15,1,15,1,15,3,15,366,8,15,3,15,368,
  	8,15,1,16,1,16,1,16,1,16,5,16,374,8,16,10,16,12,16,377,9,16,1,16,1,16,
  	1,17,3,17,382,8,17,1,17,1,17,3,17,386,8,17,1,18,1,18,5,18,390,8,18,10,
  	18,12,18,393,9,18,1,18,1,18,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,3,
  	19,405,8,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,3,19,416,8,19,
  	1,19,1,19,3,19,420,8,19,1,19,1,19,3,19,424,8,19,1,19,1,19,1,19,1,19,1,
  	19,1,19,1,19,1,19,5,19,434,8,19,10,19,12,19,437,9,19,1,19,1,19,1,19,1,
  	19,3,19,443,8,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,19,1,
  	19,1,19,1,19,3,19,458,8,19,1,19,1,19,1,19,1,19,1,19,3,19,465,8,19,1,20,
  	3,20,468,8,20,1,20,3,20,471,8,20,1,20,3,20,474,8,20,1,20,1,20,1,20,1,
  	20,5,20,480,8,20,10,20,12,20,483,9,20,1,20,1,20,3,20,487,8,20,1,20,3,
  	20,490,8,20,1,20,1,20,1,20,1,20,5,20,496,8,20,10,20,12,20,499,9,20,1,
  	20,3,20,502,8,20,1,20,3,20,505,8,20,1,20,3,20,508,8,20,1,20,1,20,1,20,
  	1,20,1,20,1,20,1,20,3,20,517,8,20,1,20,1,20,1,20,3,20,522,8,20,1,20,3,
  	20,525,8,20,1,21,1,21,1,21,1,21,4,21,531,8,21,11,21,12,21,532,1,21,1,
  	21,3,21,537,8,21,1,21,1,21,1,21,3,21,542,8,21,3,21,544,8,21,1,22,1,22,
  	1,22,1,22,4,22,550,8,22,11,22,12,22,551,1,22,1,22,3,22,556,8,22,1,22,
  	1,22,1,22,3,22,561,8,22,1,22,1,22,3,22,565,8,22,3,22,567,8,22,3,22,569,
  	8,22,1,23,1,23,3,23,573,8,23,1,23,1,23,3,23,577,8,23,1,23,1,23,5,23,581,
  	8,23,10,23,12,23,584,9,23,1,23,1,23,1,23,5,23,589,8,23,10,23,12,23,592,
  	9,23,3,23,594,8,23,1,24,1,24,1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,
  	1,25,1,25,4,25,608,8,25,11,25,12,25,609,1,25,1,25,1,25,1,25,1,25,1,25,
  	1,25,1,25,1,25,1,25,1,25,1,25,1,25,1,25,3,25,626,8,25,1,25,1,25,1,25,
  	1,25,1,25,1,25,1,25,1,25,1,25,1,25,3,25,638,8,25,1,25,1,25,1,25,1,25,
  	3,25,644,8,25,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,4,26,654,8,26,11,
  	26,12,26,655,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,3,26,667,8,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,3,26,675,8,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,4,26,684,8,26,11,26,12,26,685,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,4,26,726,8,26,11,26,12,26,727,1,26,1,26,1,26,3,
  	26,733,8,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,
  	26,1,26,1,26,1,26,3,26,778,8,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,3,
  	26,787,8,26,5,26,789,8,26,10,26,12,26,792,9,26,1,27,1,27,1,27,5,27,797,
  	8,27,10,27,12,27,800,9,27,1,27,0,1,52,28,0,2,4,6,8,10,12,14,16,18,20,
  	22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,0,10,1,0,7,8,1,0,76,
  	77,2,0,38,38,59,68,1,0,69,70,1,0,41,43,2,0,39,39,44,45,2,0,41,41,46,46,
  	1,0,47,48,1,0,49,52,1,0,53,54,947,0,59,1,0,0,0,2,77,1,0,0,0,4,116,1,0,
  	0,0,6,122,1,0,0,0,8,124,1,0,0,0,10,160,1,0,0,0,12,171,1,0,0,0,14,173,
  	1,0,0,0,16,190,1,0,0,0,18,234,1,0,0,0,20,238,1,0,0,0,22,249,1,0,0,0,24,
  	283,1,0,0,0,26,323,1,0,0,0,28,334,1,0,0,0,30,367,1,0,0,0,32,369,1,0,0,
  	0,34,385,1,0,0,0,36,387,1,0,0,0,38,464,1,0,0,0,40,524,1,0,0,0,42,543,
  	1,0,0,0,44,568,1,0,0,0,46,593,1,0,0,0,48,595,1,0,0,0,50,643,1,0,0,0,52,
  	732,1,0,0,0,54,793,1,0,0,0,56,58,3,6,3,0,57,56,1,0,0,0,58,61,1,0,0,0,
  	59,57,1,0,0,0,59,60,1,0,0,0,60,62,1,0,0,0,61,59,1,0,0,0,62,63,5,0,0,1,
  	63,1,1,0,0,0,64,68,3,4,2,0,65,67,5,39,0,0,66,65,1,0,0,0,67,70,1,0,0,0,
  	68,66,1,0,0,0,68,69,1,0,0,0,69,78,1,0,0,0,70,68,1,0,0,0,71,73,5,9,0,0,
  	72,74,5,39,0,0,73,72,1,0,0,0,74,75,1,0,0,0,75,73,1,0,0,0,75,76,1,0,0,
  	0,76,78,1,0,0,0,77,64,1,0,0,0,77,71,1,0,0,0,78,3,1,0,0,0,79,81,7,0,0,
  	0,80,79,1,0,0,0,80,81,1,0,0,0,81,82,1,0,0,0,82,117,5,2,0,0,83,85,7,0,
  	0,0,84,83,1,0,0,0,84,85,1,0,0,0,85,86,1,0,0,0,86,88,5,3,0,0,87,89,5,1,
  	0,0,88,87,1,0,0,0,88,89,1,0,0,0,89,117,1,0,0,0,90,92,7,0,0,0,91,90,1,
  	0,0,0,91,92,1,0,0,0,92,93,1,0,0,0,93,117,5,1,0,0,94,96,7,0,0,0,95,94,
  	1,0,0,0,95,96,1,0,0,0,96,97,1,0,0,0,97,98,5,4,0,0,98,100,5,4,0,0,99,101,
  	5,1,0,0,100,99,1,0,0,0,100,101,1,0,0,0,101,117,1,0,0,0,102,104,7,0,0,
  	0,103,102,1,0,0,0,103,104,1,0,0,0,104,105,1,0,0,0,105,107,5,4,0,0,106,
  	108,5,1,0,0,107,106,1,0,0,0,107,108,1,0,0,0,108,117,1,0,0,0,109,117,7,
  	0,0,0,110,117,5,5,0,0,111,117,5,6,0,0,112,113,5,27,0,0,113,117,5,75,0,
  	0,114,115,5,28,0,0,115,117,5,75,0,0,116,80,1,0,0,0,116,84,1,0,0,0,116,
  	91,1,0,0,0,116,95,1,0,0,0,116,103,1,0,0,0,116,109,1,0,0,0,116,110,1,0,
  	0,0,116,111,1,0,0,0,116,112,1,0,0,0,116,114,1,0,0,0,117,5,1,0,0,0,118,
  	123,3,18,9,0,119,123,3,26,13,0,120,123,3,8,4,0,121,123,3,14,7,0,122,118,
  	1,0,0,0,122,119,1,0,0,0,122,120,1,0,0,0,122,121,1,0,0,0,123,7,1,0,0,0,
  	124,125,5,27,0,0,125,128,5,75,0,0,126,127,5,35,0,0,127,129,5,75,0,0,128,
  	126,1,0,0,0,128,129,1,0,0,0,129,130,1,0,0,0,130,132,5,33,0,0,131,133,
  	3,10,5,0,132,131,1,0,0,0,133,134,1,0,0,0,134,132,1,0,0,0,134,135,1,0,
  	0,0,135,136,1,0,0,0,136,137,5,34,0,0,137,138,5,36,0,0,138,9,1,0,0,0,139,
  	140,3,2,1,0,140,144,5,75,0,0,141,142,5,31,0,0,142,143,5,76,0,0,143,145,
  	5,32,0,0,144,141,1,0,0,0,144,145,1,0,0,0,145,146,1,0,0,0,146,147,5,36,
  	0,0,147,161,1,0,0,0,148,149,3,20,10,0,149,150,5,29,0,0,150,151,5,39,0,
  	0,151,152,5,75,0,0,152,153,5,30,0,0,153,155,5,29,0,0,154,156,3,12,6,0,
  	155,154,1,0,0,0,155,156,1,0,0,0,156,157,1,0,0,0,157,158,5,30,0,0,158,
  	159,5,36,0,0,159,161,1,0,0,0,160,139,1,0,0,0,160,148,1,0,0,0,161,11,1,
  	0,0,0,162,167,3,2,1,0,163,164,5,37,0,0,164,166,3,2,1,0,165,163,1,0,0,
  	0,166,169,1,0,0,0,167,165,1,0,0,0,167,168,1,0,0,0,168,172,1,0,0,0,169,
  	167,1,0,0,0,170,172,5,9,0,0,171,162,1,0,0,0,171,170,1,0,0,0,172,13,1,
  	0,0,0,173,174,5,28,0,0,174,175,5,75,0,0,175,176,5,33,0,0,176,181,3,16,
  	8,0,177,178,5,37,0,0,178,180,3,16,8,0,179,177,1,0,0,0,180,183,1,0,0,0,
  	181,179,1,0,0,0,181,182,1,0,0,0,182,185,1,0,0,0,183,181,1,0,0,0,184,186,
  	5,37,0,0,185,184,1,0,0,0,185,186,1,0,0,0,186,187,1,0,0,0,187,188,5,34,
  	0,0,188,189,5,36,0,0,189,15,1,0,0,0,190,196,5,75,0,0,191,193,5,38,0,0,
  	192,194,5,41,0,0,193,192,1,0,0,0,193,194,1,0,0,0,194,195,1,0,0,0,195,
  	197,5,76,0,0,196,191,1,0,0,0,196,197,1,0,0,0,197,17,1,0,0,0,198,199,5,
  	22,0,0,199,200,3,20,10,0,200,201,5,75,0,0,201,203,5,29,0,0,202,204,3,
  	22,11,0,203,202,1,0,0,0,203,204,1,0,0,0,204,205,1,0,0,0,205,208,5,30,
  	0,0,206,207,5,35,0,0,207,209,5,75,0,0,208,206,1,0,0,0,208,209,1,0,0,0,
  	209,210,1,0,0,0,210,211,5,36,0,0,211,235,1,0,0,0,212,214,5,23,0,0,213,
  	212,1,0,0,0,213,214,1,0,0,0,214,215,1,0,0,0,215,216,3,20,10,0,216,217,
  	5,75,0,0,217,219,5,29,0,0,218,220,3,22,11,0,219,218,1,0,0,0,219,220,1,
  	0,0,0,220,221,1,0,0,0,221,224,5,30,0,0,222,223,5,35,0,0,223,225,5,75,
  	0,0,224,222,1,0,0,0,224,225,1,0,0,0,225,228,1,0,0,0,226,227,5,35,0,0,
  	227,229,5,76,0,0,228,226,1,0,0,0,228,229,1,0,0,0,229,232,1,0,0,0,230,
  	233,3,36,18,0,231,233,5,36,0,0,232,230,1,0,0,0,232,231,1,0,0,0,233,235,
  	1,0,0,0,234,198,1,0,0,0,234,213,1,0,0,0,235,19,1,0,0,0,236,239,3,2,1,
  	0,237,239,5,9,0,0,238,236,1,0,0,0,238,237,1,0,0,0,239,21,1,0,0,0,240,
  	245,3,24,12,0,241,242,5,37,0,0,242,244,3,24,12,0,243,241,1,0,0,0,244,
  	247,1,0,0,0,245,243,1,0,0,0,245,246,1,0,0,0,246,250,1,0,0,0,247,245,1,
  	0,0,0,248,250,5,9,0,0,249,240,1,0,0,0,249,248,1,0,0,0,250,23,1,0,0,0,
  	251,253,5,25,0,0,252,251,1,0,0,0,252,253,1,0,0,0,253,255,1,0,0,0,254,
  	256,5,24,0,0,255,254,1,0,0,0,255,256,1,0,0,0,256,258,1,0,0,0,257,259,
  	5,26,0,0,258,257,1,0,0,0,258,259,1,0,0,0,259,260,1,0,0,0,260,261,3,2,
  	1,0,261,262,5,75,0,0,262,284,1,0,0,0,263,265,5,25,0,0,264,263,1,0,0,0,
  	264,265,1,0,0,0,265,267,1,0,0,0,266,268,5,24,0,0,267,266,1,0,0,0,267,
  	268,1,0,0,0,268,270,1,0,0,0,269,271,5,26,0,0,270,269,1,0,0,0,270,271,
  	1,0,0,0,271,272,1,0,0,0,272,273,3,20,10,0,273,274,5,29,0,0,274,275,5,
  	39,0,0,275,276,5,75,0,0,276,277,5,30,0,0,277,279,5,29,0,0,278,280,3,12,
  	6,0,279,278,1,0,0,0,279,280,1,0,0,0,280,281,1,0,0,0,281,282,5,30,0,0,
  	282,284,1,0,0,0,283,252,1,0,0,0,283,264,1,0,0,0,284,25,1,0,0,0,285,287,
  	5,22,0,0,286,288,5,24,0,0,287,286,1,0,0,0,287,288,1,0,0,0,288,290,1,0,
  	0,0,289,291,5,26,0,0,290,289,1,0,0,0,290,291,1,0,0,0,291,292,1,0,0,0,
  	292,293,3,2,1,0,293,298,3,28,14,0,294,295,5,37,0,0,295,297,3,28,14,0,
  	296,294,1,0,0,0,297,300,1,0,0,0,298,296,1,0,0,0,298,299,1,0,0,0,299,301,
  	1,0,0,0,300,298,1,0,0,0,301,302,5,36,0,0,302,324,1,0,0,0,303,305,5,23,
  	0,0,304,303,1,0,0,0,304,305,1,0,0,0,305,307,1,0,0,0,306,308,5,24,0,0,
  	307,306,1,0,0,0,307,308,1,0,0,0,308,310,1,0,0,0,309,311,5,26,0,0,310,
  	309,1,0,0,0,310,311,1,0,0,0,311,312,1,0,0,0,312,313,3,2,1,0,313,318,3,
  	30,15,0,314,315,5,37,0,0,315,317,3,30,15,0,316,314,1,0,0,0,317,320,1,
  	0,0,0,318,316,1,0,0,0,318,319,1,0,0,0,319,321,1,0,0,0,320,318,1,0,0,0,
  	321,322,5,36,0,0,322,324,1,0,0,0,323,285,1,0,0,0,323,304,1,0,0,0,324,
  	27,1,0,0,0,325,329,5,75,0,0,326,327,5,31,0,0,327,328,5,76,0,0,328,330,
  	5,32,0,0,329,326,1,0,0,0,330,331,1,0,0,0,331,329,1,0,0,0,331,332,1,0,
  	0,0,332,335,1,0,0,0,333,335,5,75,0,0,334,325,1,0,0,0,334,333,1,0,0,0,
  	335,29,1,0,0,0,336,340,5,75,0,0,337,338,5,31,0,0,338,339,5,76,0,0,339,
  	341,5,32,0,0,340,337,1,0,0,0,341,342,1,0,0,0,342,340,1,0,0,0,342,343,
  	1,0,0,0,343,346,1,0,0,0,344,345,5,38,0,0,345,347,3,32,16,0,346,344,1,
  	0,0,0,346,347,1,0,0,0,347,350,1,0,0,0,348,349,5,35,0,0,349,351,5,76,0,
  	0,350,348,1,0,0,0,350,351,1,0,0,0,351,368,1,0,0,0,352,361,5,75,0,0,353,
  	359,5,38,0,0,354,356,5,41,0,0,355,354,1,0,0,0,355,356,1,0,0,0,356,357,
  	1,0,0,0,357,360,7,1,0,0,358,360,5,75,0,0,359,355,1,0,0,0,359,358,1,0,
  	0,0,360,362,1,0,0,0,361,353,1,0,0,0,361,362,1,0,0,0,362,365,1,0,0,0,363,
  	364,5,35,0,0,364,366,5,76,0,0,365,363,1,0,0,0,365,366,1,0,0,0,366,368,
  	1,0,0,0,367,336,1,0,0,0,367,352,1,0,0,0,368,31,1,0,0,0,369,370,5,33,0,
  	0,370,375,3,34,17,0,371,372,5,37,0,0,372,374,3,34,17,0,373,371,1,0,0,
  	0,374,377,1,0,0,0,375,373,1,0,0,0,375,376,1,0,0,0,376,378,1,0,0,0,377,
  	375,1,0,0,0,378,379,5,34,0,0,379,33,1,0,0,0,380,382,5,41,0,0,381,380,
  	1,0,0,0,381,382,1,0,0,0,382,383,1,0,0,0,383,386,7,1,0,0,384,386,5,75,
  	0,0,385,381,1,0,0,0,385,384,1,0,0,0,386,35,1,0,0,0,387,391,5,33,0,0,388,
  	390,3,38,19,0,389,388,1,0,0,0,390,393,1,0,0,0,391,389,1,0,0,0,391,392,
  	1,0,0,0,392,394,1,0,0,0,393,391,1,0,0,0,394,395,5,34,0,0,395,37,1,0,0,
  	0,396,465,3,36,18,0,397,398,5,11,0,0,398,399,5,29,0,0,399,400,3,50,25,
  	0,400,401,5,30,0,0,401,404,3,38,19,0,402,403,5,12,0,0,403,405,3,38,19,
  	0,404,402,1,0,0,0,404,405,1,0,0,0,405,465,1,0,0,0,406,407,5,13,0,0,407,
  	408,5,29,0,0,408,409,3,50,25,0,409,410,5,30,0,0,410,411,3,38,19,0,411,
  	465,1,0,0,0,412,413,5,14,0,0,413,415,5,29,0,0,414,416,3,40,20,0,415,414,
  	1,0,0,0,415,416,1,0,0,0,416,417,1,0,0,0,417,419,5,36,0,0,418,420,3,50,
  	25,0,419,418,1,0,0,0,419,420,1,0,0,0,420,421,1,0,0,0,421,423,5,36,0,0,
  	422,424,3,40,20,0,423,422,1,0,0,0,423,424,1,0,0,0,424,425,1,0,0,0,425,
  	426,5,30,0,0,426,465,3,38,19,0,427,428,5,15,0,0,428,429,5,29,0,0,429,
  	430,3,50,25,0,430,431,5,30,0,0,431,435,5,33,0,0,432,434,3,46,23,0,433,
  	432,1,0,0,0,434,437,1,0,0,0,435,433,1,0,0,0,435,436,1,0,0,0,436,438,1,
  	0,0,0,437,435,1,0,0,0,438,439,5,34,0,0,439,465,1,0,0,0,440,442,5,18,0,
  	0,441,443,3,50,25,0,442,441,1,0,0,0,442,443,1,0,0,0,443,444,1,0,0,0,444,
  	465,5,36,0,0,445,446,5,19,0,0,446,465,5,36,0,0,447,448,5,20,0,0,448,465,
  	5,36,0,0,449,450,5,21,0,0,450,451,5,75,0,0,451,465,5,36,0,0,452,453,5,
  	75,0,0,453,454,5,72,0,0,454,465,3,38,19,0,455,457,5,83,0,0,456,458,5,
  	84,0,0,457,456,1,0,0,0,457,458,1,0,0,0,458,459,1,0,0,0,459,465,5,85,0,
  	0,460,461,3,40,20,0,461,462,5,36,0,0,462,465,1,0,0,0,463,465,5,36,0,0,
  	464,396,1,0,0,0,464,397,1,0,0,0,464,406,1,0,0,0,464,412,1,0,0,0,464,427,
  	1,0,0,0,464,440,1,0,0,0,464,445,1,0,0,0,464,447,1,0,0,0,464,449,1,0,0,
  	0,464,452,1,0,0,0,464,455,1,0,0,0,464,460,1,0,0,0,464,463,1,0,0,0,465,
  	39,1,0,0,0,466,468,5,25,0,0,467,466,1,0,0,0,467,468,1,0,0,0,468,470,1,
  	0,0,0,469,471,5,24,0,0,470,469,1,0,0,0,470,471,1,0,0,0,471,473,1,0,0,
  	0,472,474,5,26,0,0,473,472,1,0,0,0,473,474,1,0,0,0,474,475,1,0,0,0,475,
  	476,3,2,1,0,476,481,3,42,21,0,477,478,5,37,0,0,478,480,3,42,21,0,479,
  	477,1,0,0,0,480,483,1,0,0,0,481,479,1,0,0,0,481,482,1,0,0,0,482,525,1,
  	0,0,0,483,481,1,0,0,0,484,486,5,23,0,0,485,487,5,24,0,0,486,485,1,0,0,
  	0,486,487,1,0,0,0,487,489,1,0,0,0,488,490,5,26,0,0,489,488,1,0,0,0,489,
  	490,1,0,0,0,490,491,1,0,0,0,491,492,3,2,1,0,492,497,3,44,22,0,493,494,
  	5,37,0,0,494,496,3,44,22,0,495,493,1,0,0,0,496,499,1,0,0,0,497,495,1,
  	0,0,0,497,498,1,0,0,0,498,525,1,0,0,0,499,497,1,0,0,0,500,502,5,25,0,
  	0,501,500,1,0,0,0,501,502,1,0,0,0,502,504,1,0,0,0,503,505,5,24,0,0,504,
  	503,1,0,0,0,504,505,1,0,0,0,505,507,1,0,0,0,506,508,5,26,0,0,507,506,
  	1,0,0,0,507,508,1,0,0,0,508,509,1,0,0,0,509,510,3,20,10,0,510,511,5,29,
  	0,0,511,512,5,39,0,0,512,513,5,75,0,0,513,514,5,30,0,0,514,516,5,29,0,
  	0,515,517,3,12,6,0,516,515,1,0,0,0,516,517,1,0,0,0,517,518,1,0,0,0,518,
  	521,5,30,0,0,519,520,5,38,0,0,520,522,3,50,25,0,521,519,1,0,0,0,521,522,
  	1,0,0,0,522,525,1,0,0,0,523,525,3,50,25,0,524,467,1,0,0,0,524,484,1,0,
  	0,0,524,501,1,0,0,0,524,523,1,0,0,0,525,41,1,0,0,0,526,530,5,75,0,0,527,
  	528,5,31,0,0,528,529,5,76,0,0,529,531,5,32,0,0,530,527,1,0,0,0,531,532,
  	1,0,0,0,532,530,1,0,0,0,532,533,1,0,0,0,533,536,1,0,0,0,534,535,5,38,
  	0,0,535,537,3,32,16,0,536,534,1,0,0,0,536,537,1,0,0,0,537,544,1,0,0,0,
  	538,541,5,75,0,0,539,540,5,38,0,0,540,542,3,50,25,0,541,539,1,0,0,0,541,
  	542,1,0,0,0,542,544,1,0,0,0,543,526,1,0,0,0,543,538,1,0,0,0,544,43,1,
  	0,0,0,545,549,5,75,0,0,546,547,5,31,0,0,547,548,5,76,0,0,548,550,5,32,
  	0,0,549,546,1,0,0,0,550,551,1,0,0,0,551,549,1,0,0,0,551,552,1,0,0,0,552,
  	555,1,0,0,0,553,554,5,38,0,0,554,556,3,32,16,0,555,553,1,0,0,0,555,556,
  	1,0,0,0,556,569,1,0,0,0,557,566,5,75,0,0,558,564,5,38,0,0,559,561,5,41,
  	0,0,560,559,1,0,0,0,560,561,1,0,0,0,561,562,1,0,0,0,562,565,5,76,0,0,
  	563,565,5,75,0,0,564,560,1,0,0,0,564,563,1,0,0,0,565,567,1,0,0,0,566,
  	558,1,0,0,0,566,567,1,0,0,0,567,569,1,0,0,0,568,545,1,0,0,0,568,557,1,
  	0,0,0,569,45,1,0,0,0,570,576,5,16,0,0,571,573,5,41,0,0,572,571,1,0,0,
  	0,572,573,1,0,0,0,573,574,1,0,0,0,574,577,5,76,0,0,575,577,5,75,0,0,576,
  	572,1,0,0,0,576,575,1,0,0,0,577,578,1,0,0,0,578,582,5,72,0,0,579,581,
  	3,38,19,0,580,579,1,0,0,0,581,584,1,0,0,0,582,580,1,0,0,0,582,583,1,0,
  	0,0,583,594,1,0,0,0,584,582,1,0,0,0,585,586,5,17,0,0,586,590,5,72,0,0,
  	587,589,3,38,19,0,588,587,1,0,0,0,589,592,1,0,0,0,590,588,1,0,0,0,590,
  	591,1,0,0,0,591,594,1,0,0,0,592,590,1,0,0,0,593,570,1,0,0,0,593,585,1,
  	0,0,0,594,47,1,0,0,0,595,596,7,2,0,0,596,49,1,0,0,0,597,598,5,39,0,0,
  	598,599,3,52,26,0,599,600,3,48,24,0,600,601,3,50,25,0,601,644,1,0,0,0,
  	602,607,5,75,0,0,603,604,5,31,0,0,604,605,3,50,25,0,605,606,5,32,0,0,
  	606,608,1,0,0,0,607,603,1,0,0,0,608,609,1,0,0,0,609,607,1,0,0,0,609,610,
  	1,0,0,0,610,611,1,0,0,0,611,612,3,48,24,0,612,613,3,50,25,0,613,644,1,
  	0,0,0,614,615,5,75,0,0,615,616,3,48,24,0,616,617,3,50,25,0,617,644,1,
  	0,0,0,618,619,3,52,26,0,619,620,5,73,0,0,620,625,5,75,0,0,621,622,5,31,
  	0,0,622,623,3,50,25,0,623,624,5,32,0,0,624,626,1,0,0,0,625,621,1,0,0,
  	0,625,626,1,0,0,0,626,627,1,0,0,0,627,628,3,48,24,0,628,629,3,50,25,0,
  	629,644,1,0,0,0,630,631,3,52,26,0,631,632,5,74,0,0,632,637,5,75,0,0,633,
  	634,5,31,0,0,634,635,3,50,25,0,635,636,5,32,0,0,636,638,1,0,0,0,637,633,
  	1,0,0,0,637,638,1,0,0,0,638,639,1,0,0,0,639,640,3,48,24,0,640,641,3,50,
  	25,0,641,644,1,0,0,0,642,644,3,52,26,0,643,597,1,0,0,0,643,602,1,0,0,
  	0,643,614,1,0,0,0,643,618,1,0,0,0,643,630,1,0,0,0,643,642,1,0,0,0,644,
  	51,1,0,0,0,645,646,6,26,-1,0,646,647,5,75,0,0,647,733,7,3,0,0,648,653,
  	5,75,0,0,649,650,5,31,0,0,650,651,3,50,25,0,651,652,5,32,0,0,652,654,
  	1,0,0,0,653,649,1,0,0,0,654,655,1,0,0,0,655,653,1,0,0,0,655,656,1,0,0,
  	0,656,657,1,0,0,0,657,658,7,3,0,0,658,733,1,0,0,0,659,660,5,39,0,0,660,
  	661,3,52,26,0,661,662,7,3,0,0,662,733,1,0,0,0,663,664,5,75,0,0,664,666,
  	5,29,0,0,665,667,3,54,27,0,666,665,1,0,0,0,666,667,1,0,0,0,667,668,1,
  	0,0,0,668,733,5,30,0,0,669,670,5,29,0,0,670,671,3,50,25,0,671,672,5,30,
  	0,0,672,674,5,29,0,0,673,675,3,54,27,0,674,673,1,0,0,0,674,675,1,0,0,
  	0,675,676,1,0,0,0,676,677,5,30,0,0,677,733,1,0,0,0,678,683,5,75,0,0,679,
  	680,5,31,0,0,680,681,3,50,25,0,681,682,5,32,0,0,682,684,1,0,0,0,683,679,
  	1,0,0,0,684,685,1,0,0,0,685,683,1,0,0,0,685,686,1,0,0,0,686,733,1,0,0,
  	0,687,733,5,75,0,0,688,733,5,76,0,0,689,733,5,77,0,0,690,733,5,78,0,0,
  	691,733,5,79,0,0,692,693,5,29,0,0,693,694,3,50,25,0,694,695,5,30,0,0,
  	695,733,1,0,0,0,696,697,5,29,0,0,697,698,3,2,1,0,698,699,5,30,0,0,699,
  	700,3,52,26,22,700,733,1,0,0,0,701,702,5,10,0,0,702,703,5,29,0,0,703,
  	704,3,2,1,0,704,705,5,30,0,0,705,733,1,0,0,0,706,707,5,10,0,0,707,708,
  	5,29,0,0,708,709,3,50,25,0,709,710,5,30,0,0,710,733,1,0,0,0,711,712,5,
  	39,0,0,712,733,3,52,26,19,713,714,5,40,0,0,714,733,3,52,26,18,715,716,
  	7,4,0,0,716,733,3,52,26,15,717,718,7,3,0,0,718,733,5,75,0,0,719,720,7,
  	3,0,0,720,725,5,75,0,0,721,722,5,31,0,0,722,723,3,50,25,0,723,724,5,32,
  	0,0,724,726,1,0,0,0,725,721,1,0,0,0,726,727,1,0,0,0,727,725,1,0,0,0,727,
  	728,1,0,0,0,728,733,1,0,0,0,729,730,7,3,0,0,730,731,5,39,0,0,731,733,
  	3,52,26,12,732,645,1,0,0,0,732,648,1,0,0,0,732,659,1,0,0,0,732,663,1,
  	0,0,0,732,669,1,0,0,0,732,678,1,0,0,0,732,687,1,0,0,0,732,688,1,0,0,0,
  	732,689,1,0,0,0,732,690,1,0,0,0,732,691,1,0,0,0,732,692,1,0,0,0,732,696,
  	1,0,0,0,732,701,1,0,0,0,732,706,1,0,0,0,732,711,1,0,0,0,732,713,1,0,0,
  	0,732,715,1,0,0,0,732,717,1,0,0,0,732,719,1,0,0,0,732,729,1,0,0,0,733,
  	790,1,0,0,0,734,735,10,11,0,0,735,736,7,5,0,0,736,789,3,52,26,12,737,
  	738,10,10,0,0,738,739,7,6,0,0,739,789,3,52,26,11,740,741,10,9,0,0,741,
  	742,7,7,0,0,742,789,3,52,26,10,743,744,10,8,0,0,744,745,7,8,0,0,745,789,
  	3,52,26,9,746,747,10,7,0,0,747,748,7,9,0,0,748,789,3,52,26,8,749,750,
  	10,6,0,0,750,751,5,40,0,0,751,789,3,52,26,7,752,753,10,5,0,0,753,754,
  	5,55,0,0,754,789,3,52,26,6,755,756,10,4,0,0,756,757,5,56,0,0,757,789,
  	3,52,26,5,758,759,10,3,0,0,759,760,5,57,0,0,760,789,3,52,26,4,761,762,
  	10,2,0,0,762,763,5,58,0,0,763,789,3,52,26,3,764,765,10,1,0,0,765,766,
  	5,71,0,0,766,767,3,50,25,0,767,768,5,72,0,0,768,769,3,52,26,1,769,789,
  	1,0,0,0,770,771,10,17,0,0,771,772,5,73,0,0,772,777,5,75,0,0,773,774,5,
  	31,0,0,774,775,3,50,25,0,775,776,5,32,0,0,776,778,1,0,0,0,777,773,1,0,
  	0,0,777,778,1,0,0,0,778,789,1,0,0,0,779,780,10,16,0,0,780,781,5,74,0,
  	0,781,786,5,75,0,0,782,783,5,31,0,0,783,784,3,50,25,0,784,785,5,32,0,
  	0,785,787,1,0,0,0,786,782,1,0,0,0,786,787,1,0,0,0,787,789,1,0,0,0,788,
  	734,1,0,0,0,788,737,1,0,0,0,788,740,1,0,0,0,788,743,1,0,0,0,788,746,1,
  	0,0,0,788,749,1,0,0,0,788,752,1,0,0,0,788,755,1,0,0,0,788,758,1,0,0,0,
  	788,761,1,0,0,0,788,764,1,0,0,0,788,770,1,0,0,0,788,779,1,0,0,0,789,792,
  	1,0,0,0,790,788,1,0,0,0,790,791,1,0,0,0,791,53,1,0,0,0,792,790,1,0,0,
  	0,793,798,3,50,25,0,794,795,5,37,0,0,795,797,3,50,25,0,796,794,1,0,0,
  	0,797,800,1,0,0,0,798,796,1,0,0,0,798,799,1,0,0,0,799,55,1,0,0,0,800,
  	798,1,0,0,0,117,59,68,75,77,80,84,88,91,95,100,103,107,116,122,128,134,
  	144,155,160,167,171,181,185,193,196,203,208,213,219,224,228,232,234,238,
  	245,249,252,255,258,264,267,270,279,283,287,290,298,304,307,310,318,323,
  	331,334,342,346,350,355,359,361,365,367,375,381,385,391,404,415,419,423,
  	435,442,457,464,467,470,473,481,486,489,497,501,504,507,516,521,524,532,
  	536,541,543,551,555,560,564,566,568,572,576,582,590,593,609,625,637,643,
  	655,666,674,685,727,732,777,786,788,790,798
  };
  staticData->serializedATN = antlr4::atn::SerializedATNView(serializedATNSegment, sizeof(serializedATNSegment) / sizeof(serializedATNSegment[0]));

  antlr4::atn::ATNDeserializer deserializer;
  staticData->atn = deserializer.deserialize(staticData->serializedATN);

  const size_t count = staticData->atn->getNumberOfDecisions();
  staticData->decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) { 
    staticData->decisionToDFA.emplace_back(staticData->atn->getDecisionState(i), i);
  }
  cparserParserStaticData = std::move(staticData);
}

}

CParser::CParser(TokenStream *input) : CParser(input, antlr4::atn::ParserATNSimulatorOptions()) {}

CParser::CParser(TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options) : Parser(input) {
  CParser::initialize();
  _interpreter = new atn::ParserATNSimulator(this, *cparserParserStaticData->atn, cparserParserStaticData->decisionToDFA, cparserParserStaticData->sharedContextCache, options);
}

CParser::~CParser() {
  delete _interpreter;
}

const atn::ATN& CParser::getATN() const {
  return *cparserParserStaticData->atn;
}

std::string CParser::getGrammarFileName() const {
  return "CParser.g4";
}

const std::vector<std::string>& CParser::getRuleNames() const {
  return cparserParserStaticData->ruleNames;
}

const dfa::Vocabulary& CParser::getVocabulary() const {
  return cparserParserStaticData->vocabulary;
}

antlr4::atn::SerializedATNView CParser::getSerializedATN() const {
  return cparserParserStaticData->serializedATN;
}


//----------------- ProgramContext ------------------------------------------------------------------

CParser::ProgramContext::ProgramContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::ProgramContext::EOF() {
  return getToken(CParser::EOF, 0);
}

std::vector<CParser::TopLevelDeclContext *> CParser::ProgramContext::topLevelDecl() {
  return getRuleContexts<CParser::TopLevelDeclContext>();
}

CParser::TopLevelDeclContext* CParser::ProgramContext::topLevelDecl(size_t i) {
  return getRuleContext<CParser::TopLevelDeclContext>(i);
}


size_t CParser::ProgramContext::getRuleIndex() const {
  return CParser::RuleProgram;
}


std::any CParser::ProgramContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitProgram(this);
  else
    return visitor->visitChildren(this);
}

CParser::ProgramContext* CParser::program() {
  ProgramContext *_localctx = _tracker.createInstance<ProgramContext>(_ctx, getState());
  enterRule(_localctx, 0, CParser::RuleProgram);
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
    setState(59);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 499123198) != 0)) {
      setState(56);
      topLevelDecl();
      setState(61);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(62);
    match(CParser::EOF);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeSpecContext ------------------------------------------------------------------

CParser::TypeSpecContext::TypeSpecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

CParser::BaseTypeSpecContext* CParser::TypeSpecContext::baseTypeSpec() {
  return getRuleContext<CParser::BaseTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::TypeSpecContext::STAR() {
  return getTokens(CParser::STAR);
}

tree::TerminalNode* CParser::TypeSpecContext::STAR(size_t i) {
  return getToken(CParser::STAR, i);
}

tree::TerminalNode* CParser::TypeSpecContext::VOID_KW() {
  return getToken(CParser::VOID_KW, 0);
}


size_t CParser::TypeSpecContext::getRuleIndex() const {
  return CParser::RuleTypeSpec;
}


std::any CParser::TypeSpecContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitTypeSpec(this);
  else
    return visitor->visitChildren(this);
}

CParser::TypeSpecContext* CParser::typeSpec() {
  TypeSpecContext *_localctx = _tracker.createInstance<TypeSpecContext>(_ctx, getState());
  enterRule(_localctx, 2, CParser::RuleTypeSpec);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(77);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::INT_KW:
      case CParser::CHAR_KW:
      case CParser::SHORT_KW:
      case CParser::LONG_KW:
      case CParser::FLOAT_KW:
      case CParser::DOUBLE_KW:
      case CParser::SIGNED_KW:
      case CParser::UNSIGNED_KW:
      case CParser::STRUCT_KW:
      case CParser::ENUM_KW: {
        enterOuterAlt(_localctx, 1);
        setState(64);
        baseTypeSpec();
        setState(68);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::STAR) {
          setState(65);
          match(CParser::STAR);
          setState(70);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        break;
      }

      case CParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(71);
        match(CParser::VOID_KW);
        setState(73); 
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(72);
          match(CParser::STAR);
          setState(75); 
          _errHandler->sync(this);
          _la = _input->LA(1);
        } while (_la == CParser::STAR);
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

//----------------- BaseTypeSpecContext ------------------------------------------------------------------

CParser::BaseTypeSpecContext::BaseTypeSpecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::BaseTypeSpecContext::getRuleIndex() const {
  return CParser::RuleBaseTypeSpec;
}

void CParser::BaseTypeSpecContext::copyFrom(BaseTypeSpecContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- CharTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::CharTypeContext::CHAR_KW() {
  return getToken(CParser::CHAR_KW, 0);
}

tree::TerminalNode* CParser::CharTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::CharTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::CharTypeContext::CharTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::CharTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCharType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- DoubleTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::DoubleTypeContext::DOUBLE_KW() {
  return getToken(CParser::DOUBLE_KW, 0);
}

CParser::DoubleTypeContext::DoubleTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::DoubleTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitDoubleType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- FloatTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::FloatTypeContext::FLOAT_KW() {
  return getToken(CParser::FLOAT_KW, 0);
}

CParser::FloatTypeContext::FloatTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::FloatTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitFloatType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- SignedOrUnsignedTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::SignedOrUnsignedTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::SignedOrUnsignedTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::SignedOrUnsignedTypeContext::SignedOrUnsignedTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::SignedOrUnsignedTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSignedOrUnsignedType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- StructTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::StructTypeContext::STRUCT_KW() {
  return getToken(CParser::STRUCT_KW, 0);
}

tree::TerminalNode* CParser::StructTypeContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::StructTypeContext::StructTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::StructTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStructType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IntTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::IntTypeContext::INT_KW() {
  return getToken(CParser::INT_KW, 0);
}

tree::TerminalNode* CParser::IntTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::IntTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::IntTypeContext::IntTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::IntTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitIntType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ShortTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ShortTypeContext::SHORT_KW() {
  return getToken(CParser::SHORT_KW, 0);
}

tree::TerminalNode* CParser::ShortTypeContext::INT_KW() {
  return getToken(CParser::INT_KW, 0);
}

tree::TerminalNode* CParser::ShortTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::ShortTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::ShortTypeContext::ShortTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::ShortTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitShortType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- EnumTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::EnumTypeContext::ENUM_KW() {
  return getToken(CParser::ENUM_KW, 0);
}

tree::TerminalNode* CParser::EnumTypeContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::EnumTypeContext::EnumTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::EnumTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitEnumType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LongLongTypeContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> CParser::LongLongTypeContext::LONG_KW() {
  return getTokens(CParser::LONG_KW);
}

tree::TerminalNode* CParser::LongLongTypeContext::LONG_KW(size_t i) {
  return getToken(CParser::LONG_KW, i);
}

tree::TerminalNode* CParser::LongLongTypeContext::INT_KW() {
  return getToken(CParser::INT_KW, 0);
}

tree::TerminalNode* CParser::LongLongTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::LongLongTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::LongLongTypeContext::LongLongTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::LongLongTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLongLongType(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LongTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::LongTypeContext::LONG_KW() {
  return getToken(CParser::LONG_KW, 0);
}

tree::TerminalNode* CParser::LongTypeContext::INT_KW() {
  return getToken(CParser::INT_KW, 0);
}

tree::TerminalNode* CParser::LongTypeContext::SIGNED_KW() {
  return getToken(CParser::SIGNED_KW, 0);
}

tree::TerminalNode* CParser::LongTypeContext::UNSIGNED_KW() {
  return getToken(CParser::UNSIGNED_KW, 0);
}

CParser::LongTypeContext::LongTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::LongTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLongType(this);
  else
    return visitor->visitChildren(this);
}
CParser::BaseTypeSpecContext* CParser::baseTypeSpec() {
  BaseTypeSpecContext *_localctx = _tracker.createInstance<BaseTypeSpecContext>(_ctx, getState());
  enterRule(_localctx, 4, CParser::RuleBaseTypeSpec);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(116);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 12, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::CharTypeContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(80);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(79);
        _la = _input->LA(1);
        if (!(_la == CParser::SIGNED_KW

        || _la == CParser::UNSIGNED_KW)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
      }
      setState(82);
      match(CParser::CHAR_KW);
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::ShortTypeContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(84);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(83);
        _la = _input->LA(1);
        if (!(_la == CParser::SIGNED_KW

        || _la == CParser::UNSIGNED_KW)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
      }
      setState(86);
      match(CParser::SHORT_KW);
      setState(88);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(87);
        match(CParser::INT_KW);
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::IntTypeContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(91);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(90);
        _la = _input->LA(1);
        if (!(_la == CParser::SIGNED_KW

        || _la == CParser::UNSIGNED_KW)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
      }
      setState(93);
      match(CParser::INT_KW);
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::LongLongTypeContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(95);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(94);
        _la = _input->LA(1);
        if (!(_la == CParser::SIGNED_KW

        || _la == CParser::UNSIGNED_KW)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
      }
      setState(97);
      match(CParser::LONG_KW);
      setState(98);
      match(CParser::LONG_KW);
      setState(100);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(99);
        match(CParser::INT_KW);
      }
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::LongTypeContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(103);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(102);
        _la = _input->LA(1);
        if (!(_la == CParser::SIGNED_KW

        || _la == CParser::UNSIGNED_KW)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
      }
      setState(105);
      match(CParser::LONG_KW);
      setState(107);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(106);
        match(CParser::INT_KW);
      }
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::SignedOrUnsignedTypeContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(109);
      _la = _input->LA(1);
      if (!(_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW)) {
      _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<CParser::FloatTypeContext>(_localctx);
      enterOuterAlt(_localctx, 7);
      setState(110);
      match(CParser::FLOAT_KW);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<CParser::DoubleTypeContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(111);
      match(CParser::DOUBLE_KW);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<CParser::StructTypeContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(112);
      match(CParser::STRUCT_KW);
      setState(113);
      match(CParser::IDENT);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CParser::EnumTypeContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(114);
      match(CParser::ENUM_KW);
      setState(115);
      match(CParser::IDENT);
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

//----------------- TopLevelDeclContext ------------------------------------------------------------------

CParser::TopLevelDeclContext::TopLevelDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

CParser::FunctionDeclContext* CParser::TopLevelDeclContext::functionDecl() {
  return getRuleContext<CParser::FunctionDeclContext>(0);
}

CParser::GlobalDeclContext* CParser::TopLevelDeclContext::globalDecl() {
  return getRuleContext<CParser::GlobalDeclContext>(0);
}

CParser::StructDeclContext* CParser::TopLevelDeclContext::structDecl() {
  return getRuleContext<CParser::StructDeclContext>(0);
}

CParser::EnumDeclContext* CParser::TopLevelDeclContext::enumDecl() {
  return getRuleContext<CParser::EnumDeclContext>(0);
}


size_t CParser::TopLevelDeclContext::getRuleIndex() const {
  return CParser::RuleTopLevelDecl;
}


std::any CParser::TopLevelDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitTopLevelDecl(this);
  else
    return visitor->visitChildren(this);
}

CParser::TopLevelDeclContext* CParser::topLevelDecl() {
  TopLevelDeclContext *_localctx = _tracker.createInstance<TopLevelDeclContext>(_ctx, getState());
  enterRule(_localctx, 6, CParser::RuleTopLevelDecl);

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
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 13, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(118);
      functionDecl();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(119);
      globalDecl();
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(120);
      structDecl();
      break;
    }

    case 4: {
      enterOuterAlt(_localctx, 4);
      setState(121);
      enumDecl();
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

//----------------- StructDeclContext ------------------------------------------------------------------

CParser::StructDeclContext::StructDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::StructDeclContext::STRUCT_KW() {
  return getToken(CParser::STRUCT_KW, 0);
}

std::vector<tree::TerminalNode *> CParser::StructDeclContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::StructDeclContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::StructDeclContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

tree::TerminalNode* CParser::StructDeclContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

tree::TerminalNode* CParser::StructDeclContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

tree::TerminalNode* CParser::StructDeclContext::AT() {
  return getToken(CParser::AT, 0);
}

std::vector<CParser::StructMemberContext *> CParser::StructDeclContext::structMember() {
  return getRuleContexts<CParser::StructMemberContext>();
}

CParser::StructMemberContext* CParser::StructDeclContext::structMember(size_t i) {
  return getRuleContext<CParser::StructMemberContext>(i);
}


size_t CParser::StructDeclContext::getRuleIndex() const {
  return CParser::RuleStructDecl;
}


std::any CParser::StructDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStructDecl(this);
  else
    return visitor->visitChildren(this);
}

CParser::StructDeclContext* CParser::structDecl() {
  StructDeclContext *_localctx = _tracker.createInstance<StructDeclContext>(_ctx, getState());
  enterRule(_localctx, 8, CParser::RuleStructDecl);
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
    setState(124);
    match(CParser::STRUCT_KW);
    setState(125);
    match(CParser::IDENT);
    setState(128);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::AT) {
      setState(126);
      match(CParser::AT);
      setState(127);
      antlrcpp::downCast<StructDeclContext *>(_localctx)->packedTag = match(CParser::IDENT);
    }
    setState(130);
    match(CParser::LBRACE);
    setState(132); 
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(131);
      structMember();
      setState(134); 
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 402654206) != 0));
    setState(136);
    match(CParser::RBRACE);
    setState(137);
    match(CParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StructMemberContext ------------------------------------------------------------------

CParser::StructMemberContext::StructMemberContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

CParser::TypeSpecContext* CParser::StructMemberContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::StructMemberContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::StructMemberContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

tree::TerminalNode* CParser::StructMemberContext::LBRACK() {
  return getToken(CParser::LBRACK, 0);
}

tree::TerminalNode* CParser::StructMemberContext::RBRACK() {
  return getToken(CParser::RBRACK, 0);
}

tree::TerminalNode* CParser::StructMemberContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

CParser::ReturnTypeSpecContext* CParser::StructMemberContext::returnTypeSpec() {
  return getRuleContext<CParser::ReturnTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::StructMemberContext::LPAREN() {
  return getTokens(CParser::LPAREN);
}

tree::TerminalNode* CParser::StructMemberContext::LPAREN(size_t i) {
  return getToken(CParser::LPAREN, i);
}

tree::TerminalNode* CParser::StructMemberContext::STAR() {
  return getToken(CParser::STAR, 0);
}

std::vector<tree::TerminalNode *> CParser::StructMemberContext::RPAREN() {
  return getTokens(CParser::RPAREN);
}

tree::TerminalNode* CParser::StructMemberContext::RPAREN(size_t i) {
  return getToken(CParser::RPAREN, i);
}

CParser::FuncPtrParamTypeListContext* CParser::StructMemberContext::funcPtrParamTypeList() {
  return getRuleContext<CParser::FuncPtrParamTypeListContext>(0);
}


size_t CParser::StructMemberContext::getRuleIndex() const {
  return CParser::RuleStructMember;
}


std::any CParser::StructMemberContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStructMember(this);
  else
    return visitor->visitChildren(this);
}

CParser::StructMemberContext* CParser::structMember() {
  StructMemberContext *_localctx = _tracker.createInstance<StructMemberContext>(_ctx, getState());
  enterRule(_localctx, 10, CParser::RuleStructMember);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(160);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 18, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(139);
      typeSpec();
      setState(140);
      match(CParser::IDENT);
      setState(144);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(141);
        match(CParser::LBRACK);
        setState(142);
        antlrcpp::downCast<StructMemberContext *>(_localctx)->size = match(CParser::NUMBER);
        setState(143);
        match(CParser::RBRACK);
      }
      setState(146);
      match(CParser::SEMI);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(148);
      returnTypeSpec();
      setState(149);
      match(CParser::LPAREN);
      setState(150);
      match(CParser::STAR);
      setState(151);
      match(CParser::IDENT);
      setState(152);
      match(CParser::RPAREN);
      setState(153);
      match(CParser::LPAREN);
      setState(155);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 402654206) != 0)) {
        setState(154);
        funcPtrParamTypeList();
      }
      setState(157);
      match(CParser::RPAREN);
      setState(158);
      match(CParser::SEMI);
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

//----------------- FuncPtrParamTypeListContext ------------------------------------------------------------------

CParser::FuncPtrParamTypeListContext::FuncPtrParamTypeListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<CParser::TypeSpecContext *> CParser::FuncPtrParamTypeListContext::typeSpec() {
  return getRuleContexts<CParser::TypeSpecContext>();
}

CParser::TypeSpecContext* CParser::FuncPtrParamTypeListContext::typeSpec(size_t i) {
  return getRuleContext<CParser::TypeSpecContext>(i);
}

std::vector<tree::TerminalNode *> CParser::FuncPtrParamTypeListContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::FuncPtrParamTypeListContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::FuncPtrParamTypeListContext::VOID_KW() {
  return getToken(CParser::VOID_KW, 0);
}


size_t CParser::FuncPtrParamTypeListContext::getRuleIndex() const {
  return CParser::RuleFuncPtrParamTypeList;
}


std::any CParser::FuncPtrParamTypeListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitFuncPtrParamTypeList(this);
  else
    return visitor->visitChildren(this);
}

CParser::FuncPtrParamTypeListContext* CParser::funcPtrParamTypeList() {
  FuncPtrParamTypeListContext *_localctx = _tracker.createInstance<FuncPtrParamTypeListContext>(_ctx, getState());
  enterRule(_localctx, 12, CParser::RuleFuncPtrParamTypeList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(171);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 20, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(162);
      typeSpec();
      setState(167);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(163);
        match(CParser::COMMA);
        setState(164);
        typeSpec();
        setState(169);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(170);
      match(CParser::VOID_KW);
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

//----------------- EnumDeclContext ------------------------------------------------------------------

CParser::EnumDeclContext::EnumDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::EnumDeclContext::ENUM_KW() {
  return getToken(CParser::ENUM_KW, 0);
}

tree::TerminalNode* CParser::EnumDeclContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::EnumDeclContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

std::vector<CParser::EnumMemberContext *> CParser::EnumDeclContext::enumMember() {
  return getRuleContexts<CParser::EnumMemberContext>();
}

CParser::EnumMemberContext* CParser::EnumDeclContext::enumMember(size_t i) {
  return getRuleContext<CParser::EnumMemberContext>(i);
}

tree::TerminalNode* CParser::EnumDeclContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

tree::TerminalNode* CParser::EnumDeclContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

std::vector<tree::TerminalNode *> CParser::EnumDeclContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::EnumDeclContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}


size_t CParser::EnumDeclContext::getRuleIndex() const {
  return CParser::RuleEnumDecl;
}


std::any CParser::EnumDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitEnumDecl(this);
  else
    return visitor->visitChildren(this);
}

CParser::EnumDeclContext* CParser::enumDecl() {
  EnumDeclContext *_localctx = _tracker.createInstance<EnumDeclContext>(_ctx, getState());
  enterRule(_localctx, 14, CParser::RuleEnumDecl);
  size_t _la = 0;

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
    setState(173);
    match(CParser::ENUM_KW);
    setState(174);
    match(CParser::IDENT);
    setState(175);
    match(CParser::LBRACE);
    setState(176);
    enumMember();
    setState(181);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(177);
        match(CParser::COMMA);
        setState(178);
        enumMember(); 
      }
      setState(183);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21, _ctx);
    }
    setState(185);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::COMMA) {
      setState(184);
      match(CParser::COMMA);
    }
    setState(187);
    match(CParser::RBRACE);
    setState(188);
    match(CParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- EnumMemberContext ------------------------------------------------------------------

CParser::EnumMemberContext::EnumMemberContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::EnumMemberContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::EnumMemberContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

tree::TerminalNode* CParser::EnumMemberContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

tree::TerminalNode* CParser::EnumMemberContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}


size_t CParser::EnumMemberContext::getRuleIndex() const {
  return CParser::RuleEnumMember;
}


std::any CParser::EnumMemberContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitEnumMember(this);
  else
    return visitor->visitChildren(this);
}

CParser::EnumMemberContext* CParser::enumMember() {
  EnumMemberContext *_localctx = _tracker.createInstance<EnumMemberContext>(_ctx, getState());
  enterRule(_localctx, 16, CParser::RuleEnumMember);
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
    setState(190);
    match(CParser::IDENT);
    setState(196);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::ASSIGN) {
      setState(191);
      match(CParser::ASSIGN);
      setState(193);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::MINUS) {
        setState(192);
        antlrcpp::downCast<EnumMemberContext *>(_localctx)->sign = match(CParser::MINUS);
      }
      setState(195);
      antlrcpp::downCast<EnumMemberContext *>(_localctx)->val = match(CParser::NUMBER);
    }
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FunctionDeclContext ------------------------------------------------------------------

CParser::FunctionDeclContext::FunctionDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::FunctionDeclContext::getRuleIndex() const {
  return CParser::RuleFunctionDecl;
}

void CParser::FunctionDeclContext::copyFrom(FunctionDeclContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- ExternFunctionDeclContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ExternFunctionDeclContext::EXTERN_KW() {
  return getToken(CParser::EXTERN_KW, 0);
}

CParser::ReturnTypeSpecContext* CParser::ExternFunctionDeclContext::returnTypeSpec() {
  return getRuleContext<CParser::ReturnTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::ExternFunctionDeclContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::ExternFunctionDeclContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::ExternFunctionDeclContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

tree::TerminalNode* CParser::ExternFunctionDeclContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

tree::TerminalNode* CParser::ExternFunctionDeclContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::ParamListContext* CParser::ExternFunctionDeclContext::paramList() {
  return getRuleContext<CParser::ParamListContext>(0);
}

tree::TerminalNode* CParser::ExternFunctionDeclContext::AT() {
  return getToken(CParser::AT, 0);
}

CParser::ExternFunctionDeclContext::ExternFunctionDeclContext(FunctionDeclContext *ctx) { copyFrom(ctx); }


std::any CParser::ExternFunctionDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExternFunctionDecl(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LocalFunctionDeclContext ------------------------------------------------------------------

CParser::ReturnTypeSpecContext* CParser::LocalFunctionDeclContext::returnTypeSpec() {
  return getRuleContext<CParser::ReturnTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::LocalFunctionDeclContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::BlockContext* CParser::LocalFunctionDeclContext::block() {
  return getRuleContext<CParser::BlockContext>(0);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::ParamListContext* CParser::LocalFunctionDeclContext::paramList() {
  return getRuleContext<CParser::ParamListContext>(0);
}

std::vector<tree::TerminalNode *> CParser::LocalFunctionDeclContext::AT() {
  return getTokens(CParser::AT);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::AT(size_t i) {
  return getToken(CParser::AT, i);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::STATIC_KW() {
  return getToken(CParser::STATIC_KW, 0);
}

tree::TerminalNode* CParser::LocalFunctionDeclContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

CParser::LocalFunctionDeclContext::LocalFunctionDeclContext(FunctionDeclContext *ctx) { copyFrom(ctx); }


std::any CParser::LocalFunctionDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLocalFunctionDecl(this);
  else
    return visitor->visitChildren(this);
}
CParser::FunctionDeclContext* CParser::functionDecl() {
  FunctionDeclContext *_localctx = _tracker.createInstance<FunctionDeclContext>(_ctx, getState());
  enterRule(_localctx, 18, CParser::RuleFunctionDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(234);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::EXTERN_KW: {
        _localctx = _tracker.createInstance<CParser::ExternFunctionDeclContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(198);
        match(CParser::EXTERN_KW);
        setState(199);
        returnTypeSpec();
        setState(200);
        match(CParser::IDENT);
        setState(201);
        match(CParser::LPAREN);
        setState(203);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 520094718) != 0)) {
          setState(202);
          paramList();
        }
        setState(205);
        match(CParser::RPAREN);
        setState(208);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::AT) {
          setState(206);
          match(CParser::AT);
          setState(207);
          antlrcpp::downCast<ExternFunctionDeclContext *>(_localctx)->tag = match(CParser::IDENT);
        }
        setState(210);
        match(CParser::SEMI);
        break;
      }

      case CParser::INT_KW:
      case CParser::CHAR_KW:
      case CParser::SHORT_KW:
      case CParser::LONG_KW:
      case CParser::FLOAT_KW:
      case CParser::DOUBLE_KW:
      case CParser::SIGNED_KW:
      case CParser::UNSIGNED_KW:
      case CParser::VOID_KW:
      case CParser::STATIC_KW:
      case CParser::STRUCT_KW:
      case CParser::ENUM_KW: {
        _localctx = _tracker.createInstance<CParser::LocalFunctionDeclContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(213);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::STATIC_KW) {
          setState(212);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->stat = match(CParser::STATIC_KW);
        }
        setState(215);
        returnTypeSpec();
        setState(216);
        match(CParser::IDENT);
        setState(217);
        match(CParser::LPAREN);
        setState(219);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 520094718) != 0)) {
          setState(218);
          paramList();
        }
        setState(221);
        match(CParser::RPAREN);
        setState(224);
        _errHandler->sync(this);

        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 29, _ctx)) {
        case 1: {
          setState(222);
          match(CParser::AT);
          setState(223);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->tag = match(CParser::IDENT);
          break;
        }

        default:
          break;
        }
        setState(228);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::AT) {
          setState(226);
          match(CParser::AT);
          setState(227);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->addr = match(CParser::NUMBER);
        }
        setState(232);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::LBRACE: {
            setState(230);
            block();
            break;
          }

          case CParser::SEMI: {
            setState(231);
            match(CParser::SEMI);
            break;
          }

        default:
          throw NoViableAltException(this);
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

//----------------- ReturnTypeSpecContext ------------------------------------------------------------------

CParser::ReturnTypeSpecContext::ReturnTypeSpecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

CParser::TypeSpecContext* CParser::ReturnTypeSpecContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::ReturnTypeSpecContext::VOID_KW() {
  return getToken(CParser::VOID_KW, 0);
}


size_t CParser::ReturnTypeSpecContext::getRuleIndex() const {
  return CParser::RuleReturnTypeSpec;
}


std::any CParser::ReturnTypeSpecContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitReturnTypeSpec(this);
  else
    return visitor->visitChildren(this);
}

CParser::ReturnTypeSpecContext* CParser::returnTypeSpec() {
  ReturnTypeSpecContext *_localctx = _tracker.createInstance<ReturnTypeSpecContext>(_ctx, getState());
  enterRule(_localctx, 20, CParser::RuleReturnTypeSpec);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(238);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 33, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(236);
      typeSpec();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(237);
      match(CParser::VOID_KW);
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

CParser::ParamListContext::ParamListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<CParser::ParamContext *> CParser::ParamListContext::param() {
  return getRuleContexts<CParser::ParamContext>();
}

CParser::ParamContext* CParser::ParamListContext::param(size_t i) {
  return getRuleContext<CParser::ParamContext>(i);
}

std::vector<tree::TerminalNode *> CParser::ParamListContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::ParamListContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::ParamListContext::VOID_KW() {
  return getToken(CParser::VOID_KW, 0);
}


size_t CParser::ParamListContext::getRuleIndex() const {
  return CParser::RuleParamList;
}


std::any CParser::ParamListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitParamList(this);
  else
    return visitor->visitChildren(this);
}

CParser::ParamListContext* CParser::paramList() {
  ParamListContext *_localctx = _tracker.createInstance<ParamListContext>(_ctx, getState());
  enterRule(_localctx, 22, CParser::RuleParamList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(249);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 35, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(240);
      param();
      setState(245);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(241);
        match(CParser::COMMA);
        setState(242);
        param();
        setState(247);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(248);
      match(CParser::VOID_KW);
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

//----------------- ParamContext ------------------------------------------------------------------

CParser::ParamContext::ParamContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

CParser::TypeSpecContext* CParser::ParamContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::ParamContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::ParamContext::REGISTER_KW() {
  return getToken(CParser::REGISTER_KW, 0);
}

tree::TerminalNode* CParser::ParamContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::ParamContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::ReturnTypeSpecContext* CParser::ParamContext::returnTypeSpec() {
  return getRuleContext<CParser::ReturnTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::ParamContext::LPAREN() {
  return getTokens(CParser::LPAREN);
}

tree::TerminalNode* CParser::ParamContext::LPAREN(size_t i) {
  return getToken(CParser::LPAREN, i);
}

tree::TerminalNode* CParser::ParamContext::STAR() {
  return getToken(CParser::STAR, 0);
}

std::vector<tree::TerminalNode *> CParser::ParamContext::RPAREN() {
  return getTokens(CParser::RPAREN);
}

tree::TerminalNode* CParser::ParamContext::RPAREN(size_t i) {
  return getToken(CParser::RPAREN, i);
}

CParser::FuncPtrParamTypeListContext* CParser::ParamContext::funcPtrParamTypeList() {
  return getRuleContext<CParser::FuncPtrParamTypeListContext>(0);
}


size_t CParser::ParamContext::getRuleIndex() const {
  return CParser::RuleParam;
}


std::any CParser::ParamContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitParam(this);
  else
    return visitor->visitChildren(this);
}

CParser::ParamContext* CParser::param() {
  ParamContext *_localctx = _tracker.createInstance<ParamContext>(_ctx, getState());
  enterRule(_localctx, 24, CParser::RuleParam);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(283);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 43, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(252);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(251);
        antlrcpp::downCast<ParamContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(255);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(254);
        antlrcpp::downCast<ParamContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(258);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(257);
        antlrcpp::downCast<ParamContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(260);
      typeSpec();
      setState(261);
      match(CParser::IDENT);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(264);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(263);
        antlrcpp::downCast<ParamContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(267);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(266);
        antlrcpp::downCast<ParamContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(270);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(269);
        antlrcpp::downCast<ParamContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(272);
      returnTypeSpec();
      setState(273);
      match(CParser::LPAREN);
      setState(274);
      match(CParser::STAR);
      setState(275);
      match(CParser::IDENT);
      setState(276);
      match(CParser::RPAREN);
      setState(277);
      match(CParser::LPAREN);
      setState(279);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 402654206) != 0)) {
        setState(278);
        funcPtrParamTypeList();
      }
      setState(281);
      match(CParser::RPAREN);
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

//----------------- GlobalDeclContext ------------------------------------------------------------------

CParser::GlobalDeclContext::GlobalDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::GlobalDeclContext::getRuleIndex() const {
  return CParser::RuleGlobalDecl;
}

void CParser::GlobalDeclContext::copyFrom(GlobalDeclContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- GlobalDeclGroupContext ------------------------------------------------------------------

CParser::TypeSpecContext* CParser::GlobalDeclGroupContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::GlobalDeclGroupContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

std::vector<CParser::GlobalDeclaratorContext *> CParser::GlobalDeclGroupContext::globalDeclarator() {
  return getRuleContexts<CParser::GlobalDeclaratorContext>();
}

CParser::GlobalDeclaratorContext* CParser::GlobalDeclGroupContext::globalDeclarator(size_t i) {
  return getRuleContext<CParser::GlobalDeclaratorContext>(i);
}

std::vector<tree::TerminalNode *> CParser::GlobalDeclGroupContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::GlobalDeclGroupContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::GlobalDeclGroupContext::STATIC_KW() {
  return getToken(CParser::STATIC_KW, 0);
}

tree::TerminalNode* CParser::GlobalDeclGroupContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::GlobalDeclGroupContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::GlobalDeclGroupContext::GlobalDeclGroupContext(GlobalDeclContext *ctx) { copyFrom(ctx); }


std::any CParser::GlobalDeclGroupContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitGlobalDeclGroup(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExternDeclGroupContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ExternDeclGroupContext::EXTERN_KW() {
  return getToken(CParser::EXTERN_KW, 0);
}

CParser::TypeSpecContext* CParser::ExternDeclGroupContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::ExternDeclGroupContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

std::vector<CParser::ExternDeclaratorContext *> CParser::ExternDeclGroupContext::externDeclarator() {
  return getRuleContexts<CParser::ExternDeclaratorContext>();
}

CParser::ExternDeclaratorContext* CParser::ExternDeclGroupContext::externDeclarator(size_t i) {
  return getRuleContext<CParser::ExternDeclaratorContext>(i);
}

std::vector<tree::TerminalNode *> CParser::ExternDeclGroupContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::ExternDeclGroupContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::ExternDeclGroupContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::ExternDeclGroupContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::ExternDeclGroupContext::ExternDeclGroupContext(GlobalDeclContext *ctx) { copyFrom(ctx); }


std::any CParser::ExternDeclGroupContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExternDeclGroup(this);
  else
    return visitor->visitChildren(this);
}
CParser::GlobalDeclContext* CParser::globalDecl() {
  GlobalDeclContext *_localctx = _tracker.createInstance<GlobalDeclContext>(_ctx, getState());
  enterRule(_localctx, 26, CParser::RuleGlobalDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(323);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::EXTERN_KW: {
        _localctx = _tracker.createInstance<CParser::ExternDeclGroupContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(285);
        match(CParser::EXTERN_KW);
        setState(287);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::CONST_KW) {
          setState(286);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
        }
        setState(290);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::VOLATILE_KW) {
          setState(289);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
        }
        setState(292);
        typeSpec();
        setState(293);
        antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext = externDeclarator();
        antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext);
        setState(298);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::COMMA) {
          setState(294);
          match(CParser::COMMA);
          setState(295);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext = externDeclarator();
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext);
          setState(300);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(301);
        match(CParser::SEMI);
        break;
      }

      case CParser::INT_KW:
      case CParser::CHAR_KW:
      case CParser::SHORT_KW:
      case CParser::LONG_KW:
      case CParser::FLOAT_KW:
      case CParser::DOUBLE_KW:
      case CParser::SIGNED_KW:
      case CParser::UNSIGNED_KW:
      case CParser::VOID_KW:
      case CParser::STATIC_KW:
      case CParser::CONST_KW:
      case CParser::VOLATILE_KW:
      case CParser::STRUCT_KW:
      case CParser::ENUM_KW: {
        _localctx = _tracker.createInstance<CParser::GlobalDeclGroupContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(304);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::STATIC_KW) {
          setState(303);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->stat = match(CParser::STATIC_KW);
        }
        setState(307);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::CONST_KW) {
          setState(306);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
        }
        setState(310);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::VOLATILE_KW) {
          setState(309);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
        }
        setState(312);
        typeSpec();
        setState(313);
        antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext = globalDeclarator();
        antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext);
        setState(318);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::COMMA) {
          setState(314);
          match(CParser::COMMA);
          setState(315);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext = globalDeclarator();
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext);
          setState(320);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(321);
        match(CParser::SEMI);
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

//----------------- ExternDeclaratorContext ------------------------------------------------------------------

CParser::ExternDeclaratorContext::ExternDeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::ExternDeclaratorContext::getRuleIndex() const {
  return CParser::RuleExternDeclarator;
}

void CParser::ExternDeclaratorContext::copyFrom(ExternDeclaratorContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- ExternScalarDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ExternScalarDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::ExternScalarDeclaratorContext::ExternScalarDeclaratorContext(ExternDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::ExternScalarDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExternScalarDeclarator(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExternArrayDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ExternArrayDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::ExternArrayDeclaratorContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::ExternArrayDeclaratorContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::ExternArrayDeclaratorContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::ExternArrayDeclaratorContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::ExternArrayDeclaratorContext::NUMBER() {
  return getTokens(CParser::NUMBER);
}

tree::TerminalNode* CParser::ExternArrayDeclaratorContext::NUMBER(size_t i) {
  return getToken(CParser::NUMBER, i);
}

CParser::ExternArrayDeclaratorContext::ExternArrayDeclaratorContext(ExternDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::ExternArrayDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExternArrayDeclarator(this);
  else
    return visitor->visitChildren(this);
}
CParser::ExternDeclaratorContext* CParser::externDeclarator() {
  ExternDeclaratorContext *_localctx = _tracker.createInstance<ExternDeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 28, CParser::RuleExternDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(334);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 53, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::ExternArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(325);
      match(CParser::IDENT);
      setState(329); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(326);
        match(CParser::LBRACK);
        setState(327);
        antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(328);
        match(CParser::RBRACK);
        setState(331); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::ExternScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(333);
      match(CParser::IDENT);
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

//----------------- GlobalDeclaratorContext ------------------------------------------------------------------

CParser::GlobalDeclaratorContext::GlobalDeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::GlobalDeclaratorContext::getRuleIndex() const {
  return CParser::RuleGlobalDeclarator;
}

void CParser::GlobalDeclaratorContext::copyFrom(GlobalDeclaratorContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- GlobalScalarDeclaratorContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> CParser::GlobalScalarDeclaratorContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::AT() {
  return getToken(CParser::AT, 0);
}

std::vector<tree::TerminalNode *> CParser::GlobalScalarDeclaratorContext::NUMBER() {
  return getTokens(CParser::NUMBER);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::NUMBER(size_t i) {
  return getToken(CParser::NUMBER, i);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::FLOAT_NUMBER() {
  return getToken(CParser::FLOAT_NUMBER, 0);
}

tree::TerminalNode* CParser::GlobalScalarDeclaratorContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

CParser::GlobalScalarDeclaratorContext::GlobalScalarDeclaratorContext(GlobalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::GlobalScalarDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitGlobalScalarDeclarator(this);
  else
    return visitor->visitChildren(this);
}
//----------------- GlobalArrayDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::GlobalArrayDeclaratorContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::GlobalArrayDeclaratorContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

CParser::ArrayInitContext* CParser::GlobalArrayDeclaratorContext::arrayInit() {
  return getRuleContext<CParser::ArrayInitContext>(0);
}

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::AT() {
  return getToken(CParser::AT, 0);
}

std::vector<tree::TerminalNode *> CParser::GlobalArrayDeclaratorContext::NUMBER() {
  return getTokens(CParser::NUMBER);
}

tree::TerminalNode* CParser::GlobalArrayDeclaratorContext::NUMBER(size_t i) {
  return getToken(CParser::NUMBER, i);
}

CParser::GlobalArrayDeclaratorContext::GlobalArrayDeclaratorContext(GlobalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::GlobalArrayDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitGlobalArrayDeclarator(this);
  else
    return visitor->visitChildren(this);
}
CParser::GlobalDeclaratorContext* CParser::globalDeclarator() {
  GlobalDeclaratorContext *_localctx = _tracker.createInstance<GlobalDeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 30, CParser::RuleGlobalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(367);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 61, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::GlobalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(336);
      match(CParser::IDENT);
      setState(340); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(337);
        match(CParser::LBRACK);
        setState(338);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(339);
        match(CParser::RBRACK);
        setState(342); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(346);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(344);
        match(CParser::ASSIGN);
        setState(345);
        arrayInit();
      }
      setState(350);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::AT) {
        setState(348);
        match(CParser::AT);
        setState(349);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->addr = match(CParser::NUMBER);
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::GlobalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(352);
      match(CParser::IDENT);
      setState(361);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(353);
        match(CParser::ASSIGN);
        setState(359);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER:
          case CParser::FLOAT_NUMBER: {
            setState(355);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(354);
              antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(357);
            antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->val = _input->LT(1);
            _la = _input->LA(1);
            if (!(_la == CParser::NUMBER

            || _la == CParser::FLOAT_NUMBER)) {
              antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->val = _errHandler->recoverInline(this);
            }
            else {
              _errHandler->reportMatch(this);
              consume();
            }
            break;
          }

          case CParser::IDENT: {
            setState(358);
            antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->identVal = match(CParser::IDENT);
            break;
          }

        default:
          throw NoViableAltException(this);
        }
      }
      setState(365);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::AT) {
        setState(363);
        match(CParser::AT);
        setState(364);
        antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->addr = match(CParser::NUMBER);
      }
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

//----------------- ArrayInitContext ------------------------------------------------------------------

CParser::ArrayInitContext::ArrayInitContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::ArrayInitContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

tree::TerminalNode* CParser::ArrayInitContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

std::vector<CParser::ArrayInitElemContext *> CParser::ArrayInitContext::arrayInitElem() {
  return getRuleContexts<CParser::ArrayInitElemContext>();
}

CParser::ArrayInitElemContext* CParser::ArrayInitContext::arrayInitElem(size_t i) {
  return getRuleContext<CParser::ArrayInitElemContext>(i);
}

std::vector<tree::TerminalNode *> CParser::ArrayInitContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::ArrayInitContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}


size_t CParser::ArrayInitContext::getRuleIndex() const {
  return CParser::RuleArrayInit;
}


std::any CParser::ArrayInitContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitArrayInit(this);
  else
    return visitor->visitChildren(this);
}

CParser::ArrayInitContext* CParser::arrayInit() {
  ArrayInitContext *_localctx = _tracker.createInstance<ArrayInitContext>(_ctx, getState());
  enterRule(_localctx, 32, CParser::RuleArrayInit);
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
    setState(369);
    match(CParser::LBRACE);
    setState(370);
    antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext = arrayInitElem();
    antlrcpp::downCast<ArrayInitContext *>(_localctx)->elem.push_back(antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext);
    setState(375);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CParser::COMMA) {
      setState(371);
      match(CParser::COMMA);
      setState(372);
      antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext = arrayInitElem();
      antlrcpp::downCast<ArrayInitContext *>(_localctx)->elem.push_back(antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext);
      setState(377);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(378);
    match(CParser::RBRACE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ArrayInitElemContext ------------------------------------------------------------------

CParser::ArrayInitElemContext::ArrayInitElemContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::ArrayInitElemContext::getRuleIndex() const {
  return CParser::RuleArrayInitElem;
}

void CParser::ArrayInitElemContext::copyFrom(ArrayInitElemContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- SymArrayElemContext ------------------------------------------------------------------

tree::TerminalNode* CParser::SymArrayElemContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::SymArrayElemContext::SymArrayElemContext(ArrayInitElemContext *ctx) { copyFrom(ctx); }


std::any CParser::SymArrayElemContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSymArrayElem(this);
  else
    return visitor->visitChildren(this);
}
//----------------- NumArrayElemContext ------------------------------------------------------------------

tree::TerminalNode* CParser::NumArrayElemContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

tree::TerminalNode* CParser::NumArrayElemContext::FLOAT_NUMBER() {
  return getToken(CParser::FLOAT_NUMBER, 0);
}

tree::TerminalNode* CParser::NumArrayElemContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

CParser::NumArrayElemContext::NumArrayElemContext(ArrayInitElemContext *ctx) { copyFrom(ctx); }


std::any CParser::NumArrayElemContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitNumArrayElem(this);
  else
    return visitor->visitChildren(this);
}
CParser::ArrayInitElemContext* CParser::arrayInitElem() {
  ArrayInitElemContext *_localctx = _tracker.createInstance<ArrayInitElemContext>(_ctx, getState());
  enterRule(_localctx, 34, CParser::RuleArrayInitElem);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(385);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::MINUS:
      case CParser::NUMBER:
      case CParser::FLOAT_NUMBER: {
        _localctx = _tracker.createInstance<CParser::NumArrayElemContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(381);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::MINUS) {
          setState(380);
          antlrcpp::downCast<NumArrayElemContext *>(_localctx)->sign = match(CParser::MINUS);
        }
        setState(383);
        _la = _input->LA(1);
        if (!(_la == CParser::NUMBER

        || _la == CParser::FLOAT_NUMBER)) {
        _errHandler->recoverInline(this);
        }
        else {
          _errHandler->reportMatch(this);
          consume();
        }
        break;
      }

      case CParser::IDENT: {
        _localctx = _tracker.createInstance<CParser::SymArrayElemContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(384);
        match(CParser::IDENT);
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

//----------------- BlockContext ------------------------------------------------------------------

CParser::BlockContext::BlockContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::BlockContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

tree::TerminalNode* CParser::BlockContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

std::vector<CParser::StatementContext *> CParser::BlockContext::statement() {
  return getRuleContexts<CParser::StatementContext>();
}

CParser::StatementContext* CParser::BlockContext::statement(size_t i) {
  return getRuleContext<CParser::StatementContext>(i);
}


size_t CParser::BlockContext::getRuleIndex() const {
  return CParser::RuleBlock;
}


std::any CParser::BlockContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBlock(this);
  else
    return visitor->visitChildren(this);
}

CParser::BlockContext* CParser::block() {
  BlockContext *_localctx = _tracker.createInstance<BlockContext>(_ctx, getState());
  enterRule(_localctx, 36, CParser::RuleBlock);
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
    setState(387);
    match(CParser::LBRACE);
    setState(391);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 17120808988670) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 69)) & 18371) != 0)) {
      setState(388);
      statement();
      setState(393);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(394);
    match(CParser::RBRACE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StatementContext ------------------------------------------------------------------

CParser::StatementContext::StatementContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::StatementContext::getRuleIndex() const {
  return CParser::RuleStatement;
}

void CParser::StatementContext::copyFrom(StatementContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- ForStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ForStmtContext::FOR_KW() {
  return getToken(CParser::FOR_KW, 0);
}

tree::TerminalNode* CParser::ForStmtContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

std::vector<tree::TerminalNode *> CParser::ForStmtContext::SEMI() {
  return getTokens(CParser::SEMI);
}

tree::TerminalNode* CParser::ForStmtContext::SEMI(size_t i) {
  return getToken(CParser::SEMI, i);
}

tree::TerminalNode* CParser::ForStmtContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::StatementContext* CParser::ForStmtContext::statement() {
  return getRuleContext<CParser::StatementContext>(0);
}

std::vector<CParser::SimpleStmtContext *> CParser::ForStmtContext::simpleStmt() {
  return getRuleContexts<CParser::SimpleStmtContext>();
}

CParser::SimpleStmtContext* CParser::ForStmtContext::simpleStmt(size_t i) {
  return getRuleContext<CParser::SimpleStmtContext>(i);
}

CParser::ExprContext* CParser::ForStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::ForStmtContext::ForStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::ForStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitForStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AsmStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AsmStmtContext::ASM_BEGIN() {
  return getToken(CParser::ASM_BEGIN, 0);
}

tree::TerminalNode* CParser::AsmStmtContext::ASM_END() {
  return getToken(CParser::ASM_END, 0);
}

tree::TerminalNode* CParser::AsmStmtContext::ASM_TEXT() {
  return getToken(CParser::ASM_TEXT, 0);
}

CParser::AsmStmtContext::AsmStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::AsmStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAsmStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- WhileStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::WhileStmtContext::WHILE_KW() {
  return getToken(CParser::WHILE_KW, 0);
}

tree::TerminalNode* CParser::WhileStmtContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::ExprContext* CParser::WhileStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::WhileStmtContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::StatementContext* CParser::WhileStmtContext::statement() {
  return getRuleContext<CParser::StatementContext>(0);
}

CParser::WhileStmtContext::WhileStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::WhileStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitWhileStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- SimpleStmtWrapperContext ------------------------------------------------------------------

CParser::SimpleStmtContext* CParser::SimpleStmtWrapperContext::simpleStmt() {
  return getRuleContext<CParser::SimpleStmtContext>(0);
}

tree::TerminalNode* CParser::SimpleStmtWrapperContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::SimpleStmtWrapperContext::SimpleStmtWrapperContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::SimpleStmtWrapperContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSimpleStmtWrapper(this);
  else
    return visitor->visitChildren(this);
}
//----------------- GotoStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::GotoStmtContext::GOTO_KW() {
  return getToken(CParser::GOTO_KW, 0);
}

tree::TerminalNode* CParser::GotoStmtContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::GotoStmtContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::GotoStmtContext::GotoStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::GotoStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitGotoStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- EmptyStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::EmptyStmtContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::EmptyStmtContext::EmptyStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::EmptyStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitEmptyStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ReturnStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ReturnStmtContext::RETURN_KW() {
  return getToken(CParser::RETURN_KW, 0);
}

tree::TerminalNode* CParser::ReturnStmtContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::ExprContext* CParser::ReturnStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::ReturnStmtContext::ReturnStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::ReturnStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitReturnStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- SwitchStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::SwitchStmtContext::SWITCH_KW() {
  return getToken(CParser::SWITCH_KW, 0);
}

tree::TerminalNode* CParser::SwitchStmtContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::ExprContext* CParser::SwitchStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::SwitchStmtContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

tree::TerminalNode* CParser::SwitchStmtContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

tree::TerminalNode* CParser::SwitchStmtContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

std::vector<CParser::SwitchCaseContext *> CParser::SwitchStmtContext::switchCase() {
  return getRuleContexts<CParser::SwitchCaseContext>();
}

CParser::SwitchCaseContext* CParser::SwitchStmtContext::switchCase(size_t i) {
  return getRuleContext<CParser::SwitchCaseContext>(i);
}

CParser::SwitchStmtContext::SwitchStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::SwitchStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSwitchStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IfStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::IfStmtContext::IF_KW() {
  return getToken(CParser::IF_KW, 0);
}

tree::TerminalNode* CParser::IfStmtContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::ExprContext* CParser::IfStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::IfStmtContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

std::vector<CParser::StatementContext *> CParser::IfStmtContext::statement() {
  return getRuleContexts<CParser::StatementContext>();
}

CParser::StatementContext* CParser::IfStmtContext::statement(size_t i) {
  return getRuleContext<CParser::StatementContext>(i);
}

tree::TerminalNode* CParser::IfStmtContext::ELSE_KW() {
  return getToken(CParser::ELSE_KW, 0);
}

CParser::IfStmtContext::IfStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::IfStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitIfStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BlockStmtContext ------------------------------------------------------------------

CParser::BlockContext* CParser::BlockStmtContext::block() {
  return getRuleContext<CParser::BlockContext>(0);
}

CParser::BlockStmtContext::BlockStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::BlockStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBlockStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BreakStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::BreakStmtContext::BREAK_KW() {
  return getToken(CParser::BREAK_KW, 0);
}

tree::TerminalNode* CParser::BreakStmtContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::BreakStmtContext::BreakStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::BreakStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBreakStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LabelStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::LabelStmtContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::LabelStmtContext::COLON() {
  return getToken(CParser::COLON, 0);
}

CParser::StatementContext* CParser::LabelStmtContext::statement() {
  return getRuleContext<CParser::StatementContext>(0);
}

CParser::LabelStmtContext::LabelStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::LabelStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLabelStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ContinueStmtContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ContinueStmtContext::CONTINUE_KW() {
  return getToken(CParser::CONTINUE_KW, 0);
}

tree::TerminalNode* CParser::ContinueStmtContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

CParser::ContinueStmtContext::ContinueStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any CParser::ContinueStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitContinueStmt(this);
  else
    return visitor->visitChildren(this);
}
CParser::StatementContext* CParser::statement() {
  StatementContext *_localctx = _tracker.createInstance<StatementContext>(_ctx, getState());
  enterRule(_localctx, 38, CParser::RuleStatement);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(464);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 73, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::BlockStmtContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(396);
      block();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::IfStmtContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(397);
      match(CParser::IF_KW);
      setState(398);
      match(CParser::LPAREN);
      setState(399);
      expr();
      setState(400);
      match(CParser::RPAREN);
      setState(401);
      antlrcpp::downCast<IfStmtContext *>(_localctx)->thenS = statement();
      setState(404);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 66, _ctx)) {
      case 1: {
        setState(402);
        match(CParser::ELSE_KW);
        setState(403);
        antlrcpp::downCast<IfStmtContext *>(_localctx)->elseS = statement();
        break;
      }

      default:
        break;
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::WhileStmtContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(406);
      match(CParser::WHILE_KW);
      setState(407);
      match(CParser::LPAREN);
      setState(408);
      expr();
      setState(409);
      match(CParser::RPAREN);
      setState(410);
      statement();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::ForStmtContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(412);
      match(CParser::FOR_KW);
      setState(413);
      match(CParser::LPAREN);
      setState(415);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17043495585790) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(414);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->init = simpleStmt();
      }
      setState(417);
      match(CParser::SEMI);
      setState(419);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17042967102464) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(418);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->cond = expr();
      }
      setState(421);
      match(CParser::SEMI);
      setState(423);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17043495585790) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(422);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->post = simpleStmt();
      }
      setState(425);
      match(CParser::RPAREN);
      setState(426);
      statement();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::SwitchStmtContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(427);
      match(CParser::SWITCH_KW);
      setState(428);
      match(CParser::LPAREN);
      setState(429);
      expr();
      setState(430);
      match(CParser::RPAREN);
      setState(431);
      match(CParser::LBRACE);
      setState(435);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::CASE_KW

      || _la == CParser::DEFAULT_KW) {
        setState(432);
        switchCase();
        setState(437);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      setState(438);
      match(CParser::RBRACE);
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::ReturnStmtContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(440);
      match(CParser::RETURN_KW);
      setState(442);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17042967102464) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(441);
        expr();
      }
      setState(444);
      match(CParser::SEMI);
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<CParser::BreakStmtContext>(_localctx);
      enterOuterAlt(_localctx, 7);
      setState(445);
      match(CParser::BREAK_KW);
      setState(446);
      match(CParser::SEMI);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<CParser::ContinueStmtContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(447);
      match(CParser::CONTINUE_KW);
      setState(448);
      match(CParser::SEMI);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<CParser::GotoStmtContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(449);
      match(CParser::GOTO_KW);
      setState(450);
      match(CParser::IDENT);
      setState(451);
      match(CParser::SEMI);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CParser::LabelStmtContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(452);
      match(CParser::IDENT);
      setState(453);
      match(CParser::COLON);
      setState(454);
      statement();
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<CParser::AsmStmtContext>(_localctx);
      enterOuterAlt(_localctx, 11);
      setState(455);
      match(CParser::ASM_BEGIN);
      setState(457);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASM_TEXT) {
        setState(456);
        antlrcpp::downCast<AsmStmtContext *>(_localctx)->text = match(CParser::ASM_TEXT);
      }
      setState(459);
      match(CParser::ASM_END);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<CParser::SimpleStmtWrapperContext>(_localctx);
      enterOuterAlt(_localctx, 12);
      setState(460);
      simpleStmt();
      setState(461);
      match(CParser::SEMI);
      break;
    }

    case 13: {
      _localctx = _tracker.createInstance<CParser::EmptyStmtContext>(_localctx);
      enterOuterAlt(_localctx, 13);
      setState(463);
      match(CParser::SEMI);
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

//----------------- SimpleStmtContext ------------------------------------------------------------------

CParser::SimpleStmtContext::SimpleStmtContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::SimpleStmtContext::getRuleIndex() const {
  return CParser::RuleSimpleStmt;
}

void CParser::SimpleStmtContext::copyFrom(SimpleStmtContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- StaticLocalDeclGroupContext ------------------------------------------------------------------

tree::TerminalNode* CParser::StaticLocalDeclGroupContext::STATIC_KW() {
  return getToken(CParser::STATIC_KW, 0);
}

CParser::TypeSpecContext* CParser::StaticLocalDeclGroupContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

std::vector<CParser::StaticLocalDeclaratorContext *> CParser::StaticLocalDeclGroupContext::staticLocalDeclarator() {
  return getRuleContexts<CParser::StaticLocalDeclaratorContext>();
}

CParser::StaticLocalDeclaratorContext* CParser::StaticLocalDeclGroupContext::staticLocalDeclarator(size_t i) {
  return getRuleContext<CParser::StaticLocalDeclaratorContext>(i);
}

std::vector<tree::TerminalNode *> CParser::StaticLocalDeclGroupContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::StaticLocalDeclGroupContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::StaticLocalDeclGroupContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::StaticLocalDeclGroupContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::StaticLocalDeclGroupContext::StaticLocalDeclGroupContext(SimpleStmtContext *ctx) { copyFrom(ctx); }


std::any CParser::StaticLocalDeclGroupContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStaticLocalDeclGroup(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExprStmtContext ------------------------------------------------------------------

CParser::ExprContext* CParser::ExprStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::ExprStmtContext::ExprStmtContext(SimpleStmtContext *ctx) { copyFrom(ctx); }


std::any CParser::ExprStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExprStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LocalDeclGroupContext ------------------------------------------------------------------

CParser::TypeSpecContext* CParser::LocalDeclGroupContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

std::vector<CParser::LocalDeclaratorContext *> CParser::LocalDeclGroupContext::localDeclarator() {
  return getRuleContexts<CParser::LocalDeclaratorContext>();
}

CParser::LocalDeclaratorContext* CParser::LocalDeclGroupContext::localDeclarator(size_t i) {
  return getRuleContext<CParser::LocalDeclaratorContext>(i);
}

std::vector<tree::TerminalNode *> CParser::LocalDeclGroupContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::LocalDeclGroupContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}

tree::TerminalNode* CParser::LocalDeclGroupContext::REGISTER_KW() {
  return getToken(CParser::REGISTER_KW, 0);
}

tree::TerminalNode* CParser::LocalDeclGroupContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::LocalDeclGroupContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::LocalDeclGroupContext::LocalDeclGroupContext(SimpleStmtContext *ctx) { copyFrom(ctx); }


std::any CParser::LocalDeclGroupContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLocalDeclGroup(this);
  else
    return visitor->visitChildren(this);
}
//----------------- FuncPtrLocalDeclStmtContext ------------------------------------------------------------------

CParser::ReturnTypeSpecContext* CParser::FuncPtrLocalDeclStmtContext::returnTypeSpec() {
  return getRuleContext<CParser::ReturnTypeSpecContext>(0);
}

std::vector<tree::TerminalNode *> CParser::FuncPtrLocalDeclStmtContext::LPAREN() {
  return getTokens(CParser::LPAREN);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::LPAREN(size_t i) {
  return getToken(CParser::LPAREN, i);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::STAR() {
  return getToken(CParser::STAR, 0);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::FuncPtrLocalDeclStmtContext::RPAREN() {
  return getTokens(CParser::RPAREN);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::RPAREN(size_t i) {
  return getToken(CParser::RPAREN, i);
}

CParser::FuncPtrParamTypeListContext* CParser::FuncPtrLocalDeclStmtContext::funcPtrParamTypeList() {
  return getRuleContext<CParser::FuncPtrParamTypeListContext>(0);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

CParser::ExprContext* CParser::FuncPtrLocalDeclStmtContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::REGISTER_KW() {
  return getToken(CParser::REGISTER_KW, 0);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::CONST_KW() {
  return getToken(CParser::CONST_KW, 0);
}

tree::TerminalNode* CParser::FuncPtrLocalDeclStmtContext::VOLATILE_KW() {
  return getToken(CParser::VOLATILE_KW, 0);
}

CParser::FuncPtrLocalDeclStmtContext::FuncPtrLocalDeclStmtContext(SimpleStmtContext *ctx) { copyFrom(ctx); }


std::any CParser::FuncPtrLocalDeclStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitFuncPtrLocalDeclStmt(this);
  else
    return visitor->visitChildren(this);
}
CParser::SimpleStmtContext* CParser::simpleStmt() {
  SimpleStmtContext *_localctx = _tracker.createInstance<SimpleStmtContext>(_ctx, getState());
  enterRule(_localctx, 40, CParser::RuleSimpleStmt);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(524);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 86, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::LocalDeclGroupContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(467);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(466);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(470);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(469);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(473);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(472);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(475);
      typeSpec();
      setState(476);
      antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext = localDeclarator();
      antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext);
      setState(481);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(477);
        match(CParser::COMMA);
        setState(478);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext = localDeclarator();
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext);
        setState(483);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::StaticLocalDeclGroupContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(484);
      match(CParser::STATIC_KW);
      setState(486);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(485);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(489);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(488);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(491);
      typeSpec();
      setState(492);
      antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext = staticLocalDeclarator();
      antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext);
      setState(497);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(493);
        match(CParser::COMMA);
        setState(494);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext = staticLocalDeclarator();
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext);
        setState(499);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::FuncPtrLocalDeclStmtContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(501);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(500);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(504);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(503);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(507);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(506);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(509);
      returnTypeSpec();
      setState(510);
      match(CParser::LPAREN);
      setState(511);
      match(CParser::STAR);
      setState(512);
      match(CParser::IDENT);
      setState(513);
      match(CParser::RPAREN);
      setState(514);
      match(CParser::LPAREN);
      setState(516);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 402654206) != 0)) {
        setState(515);
        funcPtrParamTypeList();
      }
      setState(518);
      match(CParser::RPAREN);
      setState(521);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(519);
        match(CParser::ASSIGN);
        setState(520);
        expr();
      }
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::ExprStmtContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(523);
      expr();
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

//----------------- LocalDeclaratorContext ------------------------------------------------------------------

CParser::LocalDeclaratorContext::LocalDeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::LocalDeclaratorContext::getRuleIndex() const {
  return CParser::RuleLocalDeclarator;
}

void CParser::LocalDeclaratorContext::copyFrom(LocalDeclaratorContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- LocalArrayDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::LocalArrayDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::LocalArrayDeclaratorContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::LocalArrayDeclaratorContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::LocalArrayDeclaratorContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::LocalArrayDeclaratorContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

tree::TerminalNode* CParser::LocalArrayDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

CParser::ArrayInitContext* CParser::LocalArrayDeclaratorContext::arrayInit() {
  return getRuleContext<CParser::ArrayInitContext>(0);
}

std::vector<tree::TerminalNode *> CParser::LocalArrayDeclaratorContext::NUMBER() {
  return getTokens(CParser::NUMBER);
}

tree::TerminalNode* CParser::LocalArrayDeclaratorContext::NUMBER(size_t i) {
  return getToken(CParser::NUMBER, i);
}

CParser::LocalArrayDeclaratorContext::LocalArrayDeclaratorContext(LocalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::LocalArrayDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLocalArrayDeclarator(this);
  else
    return visitor->visitChildren(this);
}
//----------------- LocalScalarDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::LocalScalarDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::LocalScalarDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

CParser::ExprContext* CParser::LocalScalarDeclaratorContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::LocalScalarDeclaratorContext::LocalScalarDeclaratorContext(LocalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::LocalScalarDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitLocalScalarDeclarator(this);
  else
    return visitor->visitChildren(this);
}
CParser::LocalDeclaratorContext* CParser::localDeclarator() {
  LocalDeclaratorContext *_localctx = _tracker.createInstance<LocalDeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 42, CParser::RuleLocalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(543);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 90, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::LocalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(526);
      match(CParser::IDENT);
      setState(530); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(527);
        match(CParser::LBRACK);
        setState(528);
        antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(529);
        match(CParser::RBRACK);
        setState(532); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(536);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(534);
        match(CParser::ASSIGN);
        setState(535);
        arrayInit();
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::LocalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(538);
      match(CParser::IDENT);
      setState(541);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(539);
        match(CParser::ASSIGN);
        setState(540);
        expr();
      }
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

//----------------- StaticLocalDeclaratorContext ------------------------------------------------------------------

CParser::StaticLocalDeclaratorContext::StaticLocalDeclaratorContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::StaticLocalDeclaratorContext::getRuleIndex() const {
  return CParser::RuleStaticLocalDeclarator;
}

void CParser::StaticLocalDeclaratorContext::copyFrom(StaticLocalDeclaratorContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- StaticLocalArrayDeclaratorContext ------------------------------------------------------------------

tree::TerminalNode* CParser::StaticLocalArrayDeclaratorContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::StaticLocalArrayDeclaratorContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::StaticLocalArrayDeclaratorContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::StaticLocalArrayDeclaratorContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::StaticLocalArrayDeclaratorContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

tree::TerminalNode* CParser::StaticLocalArrayDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

CParser::ArrayInitContext* CParser::StaticLocalArrayDeclaratorContext::arrayInit() {
  return getRuleContext<CParser::ArrayInitContext>(0);
}

std::vector<tree::TerminalNode *> CParser::StaticLocalArrayDeclaratorContext::NUMBER() {
  return getTokens(CParser::NUMBER);
}

tree::TerminalNode* CParser::StaticLocalArrayDeclaratorContext::NUMBER(size_t i) {
  return getToken(CParser::NUMBER, i);
}

CParser::StaticLocalArrayDeclaratorContext::StaticLocalArrayDeclaratorContext(StaticLocalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::StaticLocalArrayDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStaticLocalArrayDeclarator(this);
  else
    return visitor->visitChildren(this);
}
//----------------- StaticLocalScalarDeclaratorContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> CParser::StaticLocalScalarDeclaratorContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::StaticLocalScalarDeclaratorContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::StaticLocalScalarDeclaratorContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

tree::TerminalNode* CParser::StaticLocalScalarDeclaratorContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

tree::TerminalNode* CParser::StaticLocalScalarDeclaratorContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

CParser::StaticLocalScalarDeclaratorContext::StaticLocalScalarDeclaratorContext(StaticLocalDeclaratorContext *ctx) { copyFrom(ctx); }


std::any CParser::StaticLocalScalarDeclaratorContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStaticLocalScalarDeclarator(this);
  else
    return visitor->visitChildren(this);
}
CParser::StaticLocalDeclaratorContext* CParser::staticLocalDeclarator() {
  StaticLocalDeclaratorContext *_localctx = _tracker.createInstance<StaticLocalDeclaratorContext>(_ctx, getState());
  enterRule(_localctx, 44, CParser::RuleStaticLocalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(568);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 96, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::StaticLocalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(545);
      match(CParser::IDENT);
      setState(549); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(546);
        match(CParser::LBRACK);
        setState(547);
        antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(548);
        match(CParser::RBRACK);
        setState(551); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(555);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(553);
        match(CParser::ASSIGN);
        setState(554);
        arrayInit();
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::StaticLocalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(557);
      match(CParser::IDENT);
      setState(566);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(558);
        match(CParser::ASSIGN);
        setState(564);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER: {
            setState(560);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(559);
              antlrcpp::downCast<StaticLocalScalarDeclaratorContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(562);
            antlrcpp::downCast<StaticLocalScalarDeclaratorContext *>(_localctx)->val = match(CParser::NUMBER);
            break;
          }

          case CParser::IDENT: {
            setState(563);
            antlrcpp::downCast<StaticLocalScalarDeclaratorContext *>(_localctx)->identVal = match(CParser::IDENT);
            break;
          }

        default:
          throw NoViableAltException(this);
        }
      }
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

//----------------- SwitchCaseContext ------------------------------------------------------------------

CParser::SwitchCaseContext::SwitchCaseContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::SwitchCaseContext::getRuleIndex() const {
  return CParser::RuleSwitchCase;
}

void CParser::SwitchCaseContext::copyFrom(SwitchCaseContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- DefaultLabelContext ------------------------------------------------------------------

tree::TerminalNode* CParser::DefaultLabelContext::DEFAULT_KW() {
  return getToken(CParser::DEFAULT_KW, 0);
}

tree::TerminalNode* CParser::DefaultLabelContext::COLON() {
  return getToken(CParser::COLON, 0);
}

std::vector<CParser::StatementContext *> CParser::DefaultLabelContext::statement() {
  return getRuleContexts<CParser::StatementContext>();
}

CParser::StatementContext* CParser::DefaultLabelContext::statement(size_t i) {
  return getRuleContext<CParser::StatementContext>(i);
}

CParser::DefaultLabelContext::DefaultLabelContext(SwitchCaseContext *ctx) { copyFrom(ctx); }


std::any CParser::DefaultLabelContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitDefaultLabel(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CaseLabelContext ------------------------------------------------------------------

tree::TerminalNode* CParser::CaseLabelContext::CASE_KW() {
  return getToken(CParser::CASE_KW, 0);
}

tree::TerminalNode* CParser::CaseLabelContext::COLON() {
  return getToken(CParser::COLON, 0);
}

tree::TerminalNode* CParser::CaseLabelContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

tree::TerminalNode* CParser::CaseLabelContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<CParser::StatementContext *> CParser::CaseLabelContext::statement() {
  return getRuleContexts<CParser::StatementContext>();
}

CParser::StatementContext* CParser::CaseLabelContext::statement(size_t i) {
  return getRuleContext<CParser::StatementContext>(i);
}

tree::TerminalNode* CParser::CaseLabelContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

CParser::CaseLabelContext::CaseLabelContext(SwitchCaseContext *ctx) { copyFrom(ctx); }


std::any CParser::CaseLabelContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCaseLabel(this);
  else
    return visitor->visitChildren(this);
}
CParser::SwitchCaseContext* CParser::switchCase() {
  SwitchCaseContext *_localctx = _tracker.createInstance<SwitchCaseContext>(_ctx, getState());
  enterRule(_localctx, 46, CParser::RuleSwitchCase);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(593);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::CASE_KW: {
        _localctx = _tracker.createInstance<CParser::CaseLabelContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(570);
        match(CParser::CASE_KW);
        setState(576);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER: {
            setState(572);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(571);
              antlrcpp::downCast<CaseLabelContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(574);
            antlrcpp::downCast<CaseLabelContext *>(_localctx)->val = match(CParser::NUMBER);
            break;
          }

          case CParser::IDENT: {
            setState(575);
            antlrcpp::downCast<CaseLabelContext *>(_localctx)->identVal = match(CParser::IDENT);
            break;
          }

        default:
          throw NoViableAltException(this);
        }
        setState(578);
        match(CParser::COLON);
        setState(582);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 17120808988670) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
          ((1ULL << (_la - 69)) & 18371) != 0)) {
          setState(579);
          statement();
          setState(584);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        break;
      }

      case CParser::DEFAULT_KW: {
        _localctx = _tracker.createInstance<CParser::DefaultLabelContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(585);
        match(CParser::DEFAULT_KW);
        setState(586);
        match(CParser::COLON);
        setState(590);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 17120808988670) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
          ((1ULL << (_la - 69)) & 18371) != 0)) {
          setState(587);
          statement();
          setState(592);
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

//----------------- AssignOpContext ------------------------------------------------------------------

CParser::AssignOpContext::AssignOpContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::AssignOpContext::ASSIGN() {
  return getToken(CParser::ASSIGN, 0);
}

tree::TerminalNode* CParser::AssignOpContext::PLUSEQ() {
  return getToken(CParser::PLUSEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::MINUSEQ() {
  return getToken(CParser::MINUSEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::STAREQ() {
  return getToken(CParser::STAREQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::SLASHEQ() {
  return getToken(CParser::SLASHEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::PERCENTEQ() {
  return getToken(CParser::PERCENTEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::AMPEQ() {
  return getToken(CParser::AMPEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::CARETEQ() {
  return getToken(CParser::CARETEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::PIPEEQ() {
  return getToken(CParser::PIPEEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::SHLEQ() {
  return getToken(CParser::SHLEQ, 0);
}

tree::TerminalNode* CParser::AssignOpContext::SHREQ() {
  return getToken(CParser::SHREQ, 0);
}


size_t CParser::AssignOpContext::getRuleIndex() const {
  return CParser::RuleAssignOp;
}


std::any CParser::AssignOpContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignOp(this);
  else
    return visitor->visitChildren(this);
}

CParser::AssignOpContext* CParser::assignOp() {
  AssignOpContext *_localctx = _tracker.createInstance<AssignOpContext>(_ctx, getState());
  enterRule(_localctx, 48, CParser::RuleAssignOp);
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
    setState(595);
    _la = _input->LA(1);
    if (!(((((_la - 38) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 38)) & 2145386497) != 0))) {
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

CParser::ExprContext::ExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::ExprContext::getRuleIndex() const {
  return CParser::RuleExpr;
}

void CParser::ExprContext::copyFrom(ExprContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- AssignMemberExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AssignMemberExprContext::DOT() {
  return getToken(CParser::DOT, 0);
}

CParser::CondExprContext* CParser::AssignMemberExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::AssignMemberExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::AssignOpContext* CParser::AssignMemberExprContext::assignOp() {
  return getRuleContext<CParser::AssignOpContext>(0);
}

std::vector<CParser::ExprContext *> CParser::AssignMemberExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::AssignMemberExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

tree::TerminalNode* CParser::AssignMemberExprContext::LBRACK() {
  return getToken(CParser::LBRACK, 0);
}

tree::TerminalNode* CParser::AssignMemberExprContext::RBRACK() {
  return getToken(CParser::RBRACK, 0);
}

CParser::AssignMemberExprContext::AssignMemberExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AssignMemberExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignMemberExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ExprCondContext ------------------------------------------------------------------

CParser::CondExprContext* CParser::ExprCondContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

CParser::ExprCondContext::ExprCondContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::ExprCondContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitExprCond(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignIndexExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AssignIndexExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::AssignOpContext* CParser::AssignIndexExprContext::assignOp() {
  return getRuleContext<CParser::AssignOpContext>(0);
}

std::vector<CParser::ExprContext *> CParser::AssignIndexExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::AssignIndexExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

std::vector<tree::TerminalNode *> CParser::AssignIndexExprContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::AssignIndexExprContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::AssignIndexExprContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::AssignIndexExprContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

CParser::AssignIndexExprContext::AssignIndexExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AssignIndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignMemberPtrExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AssignMemberPtrExprContext::ARROW() {
  return getToken(CParser::ARROW, 0);
}

CParser::CondExprContext* CParser::AssignMemberPtrExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::AssignMemberPtrExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::AssignOpContext* CParser::AssignMemberPtrExprContext::assignOp() {
  return getRuleContext<CParser::AssignOpContext>(0);
}

std::vector<CParser::ExprContext *> CParser::AssignMemberPtrExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::AssignMemberPtrExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

tree::TerminalNode* CParser::AssignMemberPtrExprContext::LBRACK() {
  return getToken(CParser::LBRACK, 0);
}

tree::TerminalNode* CParser::AssignMemberPtrExprContext::RBRACK() {
  return getToken(CParser::RBRACK, 0);
}

CParser::AssignMemberPtrExprContext::AssignMemberPtrExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AssignMemberPtrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignMemberPtrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignDerefExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AssignDerefExprContext::STAR() {
  return getToken(CParser::STAR, 0);
}

CParser::CondExprContext* CParser::AssignDerefExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

CParser::AssignOpContext* CParser::AssignDerefExprContext::assignOp() {
  return getRuleContext<CParser::AssignOpContext>(0);
}

CParser::ExprContext* CParser::AssignDerefExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::AssignDerefExprContext::AssignDerefExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AssignDerefExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignDerefExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AssignExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::AssignOpContext* CParser::AssignExprContext::assignOp() {
  return getRuleContext<CParser::AssignOpContext>(0);
}

CParser::ExprContext* CParser::AssignExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::AssignExprContext::AssignExprContext(ExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AssignExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAssignExpr(this);
  else
    return visitor->visitChildren(this);
}
CParser::ExprContext* CParser::expr() {
  ExprContext *_localctx = _tracker.createInstance<ExprContext>(_ctx, getState());
  enterRule(_localctx, 50, CParser::RuleExpr);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(643);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 105, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::AssignDerefExprContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(597);
      match(CParser::STAR);
      setState(598);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->ptr = condExpr(0);
      setState(599);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->op = assignOp();
      setState(600);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->val = expr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::AssignIndexExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(602);
      match(CParser::IDENT);
      setState(607); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(603);
        match(CParser::LBRACK);
        setState(604);
        antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->exprContext = expr();
        antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->exprContext);
        setState(605);
        match(CParser::RBRACK);
        setState(609); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(611);
      antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->op = assignOp();
      setState(612);
      antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->val = expr();
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::AssignExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(614);
      match(CParser::IDENT);
      setState(615);
      antlrcpp::downCast<AssignExprContext *>(_localctx)->op = assignOp();
      setState(616);
      antlrcpp::downCast<AssignExprContext *>(_localctx)->val = expr();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::AssignMemberExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(618);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->base = condExpr(0);
      setState(619);
      match(CParser::DOT);
      setState(620);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->name = match(CParser::IDENT);
      setState(625);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(621);
        match(CParser::LBRACK);
        setState(622);
        antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->idx = expr();
        setState(623);
        match(CParser::RBRACK);
      }
      setState(627);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->op = assignOp();
      setState(628);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->val = expr();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::AssignMemberPtrExprContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(630);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->base = condExpr(0);
      setState(631);
      match(CParser::ARROW);
      setState(632);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->name = match(CParser::IDENT);
      setState(637);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(633);
        match(CParser::LBRACK);
        setState(634);
        antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->idx = expr();
        setState(635);
        match(CParser::RBRACK);
      }
      setState(639);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->op = assignOp();
      setState(640);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->val = expr();
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::ExprCondContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(642);
      condExpr(0);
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

//----------------- CondExprContext ------------------------------------------------------------------

CParser::CondExprContext::CondExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t CParser::CondExprContext::getRuleIndex() const {
  return CParser::RuleCondExpr;
}

void CParser::CondExprContext::copyFrom(CondExprContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- SizeofExprExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::SizeofExprExprContext::SIZEOF_KW() {
  return getToken(CParser::SIZEOF_KW, 0);
}

tree::TerminalNode* CParser::SizeofExprExprContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::ExprContext* CParser::SizeofExprExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::SizeofExprExprContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::SizeofExprExprContext::SizeofExprExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::SizeofExprExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSizeofExprExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PreIncDecDerefExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PreIncDecDerefExprContext::STAR() {
  return getToken(CParser::STAR, 0);
}

CParser::CondExprContext* CParser::PreIncDecDerefExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::PreIncDecDerefExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PreIncDecDerefExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

CParser::PreIncDecDerefExprContext::PreIncDecDerefExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PreIncDecDerefExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPreIncDecDerefExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CastExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::CastExprContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::TypeSpecContext* CParser::CastExprContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::CastExprContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::CondExprContext* CParser::CastExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

CParser::CastExprContext::CastExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::CastExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCastExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostIncDecVarExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PostIncDecVarExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::PostIncDecVarExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PostIncDecVarExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

CParser::PostIncDecVarExprContext::PostIncDecVarExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PostIncDecVarExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPostIncDecVarExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- StringLitExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::StringLitExprContext::STRINGLIT() {
  return getToken(CParser::STRINGLIT, 0);
}

CParser::StringLitExprContext::StringLitExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::StringLitExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitStringLitExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PreIncDecIndexExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PreIncDecIndexExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::PreIncDecIndexExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PreIncDecIndexExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

std::vector<tree::TerminalNode *> CParser::PreIncDecIndexExprContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::PreIncDecIndexExprContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::PreIncDecIndexExprContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::PreIncDecIndexExprContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

std::vector<CParser::ExprContext *> CParser::PreIncDecIndexExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::PreIncDecIndexExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

CParser::PreIncDecIndexExprContext::PreIncDecIndexExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PreIncDecIndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPreIncDecIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ParenExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::ParenExprContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::ExprContext* CParser::ParenExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

tree::TerminalNode* CParser::ParenExprContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::ParenExprContext::ParenExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::ParenExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitParenExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BitXorExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::BitXorExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::BitXorExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::BitXorExprContext::CARET() {
  return getToken(CParser::CARET, 0);
}

CParser::BitXorExprContext::BitXorExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::BitXorExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBitXorExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostIncDecDerefExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PostIncDecDerefExprContext::STAR() {
  return getToken(CParser::STAR, 0);
}

CParser::CondExprContext* CParser::PostIncDecDerefExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::PostIncDecDerefExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PostIncDecDerefExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

CParser::PostIncDecDerefExprContext::PostIncDecDerefExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PostIncDecDerefExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPostIncDecDerefExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- UnaryExprContext ------------------------------------------------------------------

CParser::CondExprContext* CParser::UnaryExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::UnaryExprContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

tree::TerminalNode* CParser::UnaryExprContext::BANG() {
  return getToken(CParser::BANG, 0);
}

tree::TerminalNode* CParser::UnaryExprContext::TILDE() {
  return getToken(CParser::TILDE, 0);
}

CParser::UnaryExprContext::UnaryExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::UnaryExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitUnaryExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PostIncDecIndexExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PostIncDecIndexExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::PostIncDecIndexExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PostIncDecIndexExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

std::vector<tree::TerminalNode *> CParser::PostIncDecIndexExprContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::PostIncDecIndexExprContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::PostIncDecIndexExprContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::PostIncDecIndexExprContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

std::vector<CParser::ExprContext *> CParser::PostIncDecIndexExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::PostIncDecIndexExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

CParser::PostIncDecIndexExprContext::PostIncDecIndexExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PostIncDecIndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPostIncDecIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- TernaryExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::TernaryExprContext::QUESTION() {
  return getToken(CParser::QUESTION, 0);
}

tree::TerminalNode* CParser::TernaryExprContext::COLON() {
  return getToken(CParser::COLON, 0);
}

std::vector<CParser::CondExprContext *> CParser::TernaryExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::TernaryExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

CParser::ExprContext* CParser::TernaryExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::TernaryExprContext::TernaryExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::TernaryExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitTernaryExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- MulExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::MulExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::MulExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::MulExprContext::STAR() {
  return getToken(CParser::STAR, 0);
}

tree::TerminalNode* CParser::MulExprContext::SLASH() {
  return getToken(CParser::SLASH, 0);
}

tree::TerminalNode* CParser::MulExprContext::PERCENT() {
  return getToken(CParser::PERCENT, 0);
}

CParser::MulExprContext::MulExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::MulExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitMulExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- MemberAccessExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::MemberAccessExprContext::DOT() {
  return getToken(CParser::DOT, 0);
}

CParser::CondExprContext* CParser::MemberAccessExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::MemberAccessExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::MemberAccessExprContext::LBRACK() {
  return getToken(CParser::LBRACK, 0);
}

tree::TerminalNode* CParser::MemberAccessExprContext::RBRACK() {
  return getToken(CParser::RBRACK, 0);
}

CParser::ExprContext* CParser::MemberAccessExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::MemberAccessExprContext::MemberAccessExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::MemberAccessExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitMemberAccessExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CallExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::CallExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::CallExprContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

tree::TerminalNode* CParser::CallExprContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::ArgListContext* CParser::CallExprContext::argList() {
  return getRuleContext<CParser::ArgListContext>(0);
}

CParser::CallExprContext::CallExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::CallExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCallExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- RelExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::RelExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::RelExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::RelExprContext::LT() {
  return getToken(CParser::LT, 0);
}

tree::TerminalNode* CParser::RelExprContext::LE() {
  return getToken(CParser::LE, 0);
}

tree::TerminalNode* CParser::RelExprContext::GT() {
  return getToken(CParser::GT, 0);
}

tree::TerminalNode* CParser::RelExprContext::GE() {
  return getToken(CParser::GE, 0);
}

CParser::RelExprContext::RelExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::RelExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitRelExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BitAndExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::BitAndExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::BitAndExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::BitAndExprContext::AMP() {
  return getToken(CParser::AMP, 0);
}

CParser::BitAndExprContext::BitAndExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::BitAndExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBitAndExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- FloatNumExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::FloatNumExprContext::FLOAT_NUMBER() {
  return getToken(CParser::FLOAT_NUMBER, 0);
}

CParser::FloatNumExprContext::FloatNumExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::FloatNumExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitFloatNumExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CharExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::CharExprContext::CHARLIT() {
  return getToken(CParser::CHARLIT, 0);
}

CParser::CharExprContext::CharExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::CharExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCharExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- SizeofTypeExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::SizeofTypeExprContext::SIZEOF_KW() {
  return getToken(CParser::SIZEOF_KW, 0);
}

tree::TerminalNode* CParser::SizeofTypeExprContext::LPAREN() {
  return getToken(CParser::LPAREN, 0);
}

CParser::TypeSpecContext* CParser::SizeofTypeExprContext::typeSpec() {
  return getRuleContext<CParser::TypeSpecContext>(0);
}

tree::TerminalNode* CParser::SizeofTypeExprContext::RPAREN() {
  return getToken(CParser::RPAREN, 0);
}

CParser::SizeofTypeExprContext::SizeofTypeExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::SizeofTypeExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitSizeofTypeExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AddrOfExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::AddrOfExprContext::AMP() {
  return getToken(CParser::AMP, 0);
}

CParser::CondExprContext* CParser::AddrOfExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

CParser::AddrOfExprContext::AddrOfExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AddrOfExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAddrOfExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- OrExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::OrExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::OrExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::OrExprContext::OROR() {
  return getToken(CParser::OROR, 0);
}

CParser::OrExprContext::OrExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::OrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitOrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- MemberAccessPtrExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::MemberAccessPtrExprContext::ARROW() {
  return getToken(CParser::ARROW, 0);
}

CParser::CondExprContext* CParser::MemberAccessPtrExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

tree::TerminalNode* CParser::MemberAccessPtrExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::MemberAccessPtrExprContext::LBRACK() {
  return getToken(CParser::LBRACK, 0);
}

tree::TerminalNode* CParser::MemberAccessPtrExprContext::RBRACK() {
  return getToken(CParser::RBRACK, 0);
}

CParser::ExprContext* CParser::MemberAccessPtrExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

CParser::MemberAccessPtrExprContext::MemberAccessPtrExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::MemberAccessPtrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitMemberAccessPtrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- CallPtrExprContext ------------------------------------------------------------------

std::vector<tree::TerminalNode *> CParser::CallPtrExprContext::LPAREN() {
  return getTokens(CParser::LPAREN);
}

tree::TerminalNode* CParser::CallPtrExprContext::LPAREN(size_t i) {
  return getToken(CParser::LPAREN, i);
}

CParser::ExprContext* CParser::CallPtrExprContext::expr() {
  return getRuleContext<CParser::ExprContext>(0);
}

std::vector<tree::TerminalNode *> CParser::CallPtrExprContext::RPAREN() {
  return getTokens(CParser::RPAREN);
}

tree::TerminalNode* CParser::CallPtrExprContext::RPAREN(size_t i) {
  return getToken(CParser::RPAREN, i);
}

CParser::ArgListContext* CParser::CallPtrExprContext::argList() {
  return getRuleContext<CParser::ArgListContext>(0);
}

CParser::CallPtrExprContext::CallPtrExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::CallPtrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitCallPtrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- NumExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::NumExprContext::NUMBER() {
  return getToken(CParser::NUMBER, 0);
}

CParser::NumExprContext::NumExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::NumExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitNumExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- ShiftExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::ShiftExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::ShiftExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::ShiftExprContext::SHL() {
  return getToken(CParser::SHL, 0);
}

tree::TerminalNode* CParser::ShiftExprContext::SHR() {
  return getToken(CParser::SHR, 0);
}

CParser::ShiftExprContext::ShiftExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::ShiftExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitShiftExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- IndexExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::IndexExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

std::vector<tree::TerminalNode *> CParser::IndexExprContext::LBRACK() {
  return getTokens(CParser::LBRACK);
}

tree::TerminalNode* CParser::IndexExprContext::LBRACK(size_t i) {
  return getToken(CParser::LBRACK, i);
}

std::vector<tree::TerminalNode *> CParser::IndexExprContext::RBRACK() {
  return getTokens(CParser::RBRACK);
}

tree::TerminalNode* CParser::IndexExprContext::RBRACK(size_t i) {
  return getToken(CParser::RBRACK, i);
}

std::vector<CParser::ExprContext *> CParser::IndexExprContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::IndexExprContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

CParser::IndexExprContext::IndexExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::IndexExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitIndexExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- PreIncDecVarExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::PreIncDecVarExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

tree::TerminalNode* CParser::PreIncDecVarExprContext::INC() {
  return getToken(CParser::INC, 0);
}

tree::TerminalNode* CParser::PreIncDecVarExprContext::DEC() {
  return getToken(CParser::DEC, 0);
}

CParser::PreIncDecVarExprContext::PreIncDecVarExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::PreIncDecVarExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitPreIncDecVarExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- VarExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::VarExprContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::VarExprContext::VarExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::VarExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitVarExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- EqExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::EqExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::EqExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::EqExprContext::EQ() {
  return getToken(CParser::EQ, 0);
}

tree::TerminalNode* CParser::EqExprContext::NE() {
  return getToken(CParser::NE, 0);
}

CParser::EqExprContext::EqExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::EqExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitEqExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- BitOrExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::BitOrExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::BitOrExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::BitOrExprContext::PIPE() {
  return getToken(CParser::PIPE, 0);
}

CParser::BitOrExprContext::BitOrExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::BitOrExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitBitOrExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AddExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::AddExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::AddExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::AddExprContext::PLUS() {
  return getToken(CParser::PLUS, 0);
}

tree::TerminalNode* CParser::AddExprContext::MINUS() {
  return getToken(CParser::MINUS, 0);
}

CParser::AddExprContext::AddExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AddExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAddExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- DerefExprContext ------------------------------------------------------------------

tree::TerminalNode* CParser::DerefExprContext::STAR() {
  return getToken(CParser::STAR, 0);
}

CParser::CondExprContext* CParser::DerefExprContext::condExpr() {
  return getRuleContext<CParser::CondExprContext>(0);
}

CParser::DerefExprContext::DerefExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::DerefExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitDerefExpr(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AndExprContext ------------------------------------------------------------------

std::vector<CParser::CondExprContext *> CParser::AndExprContext::condExpr() {
  return getRuleContexts<CParser::CondExprContext>();
}

CParser::CondExprContext* CParser::AndExprContext::condExpr(size_t i) {
  return getRuleContext<CParser::CondExprContext>(i);
}

tree::TerminalNode* CParser::AndExprContext::ANDAND() {
  return getToken(CParser::ANDAND, 0);
}

CParser::AndExprContext::AndExprContext(CondExprContext *ctx) { copyFrom(ctx); }


std::any CParser::AndExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitAndExpr(this);
  else
    return visitor->visitChildren(this);
}

CParser::CondExprContext* CParser::condExpr() {
   return condExpr(0);
}

CParser::CondExprContext* CParser::condExpr(int precedence) {
  ParserRuleContext *parentContext = _ctx;
  size_t parentState = getState();
  CParser::CondExprContext *_localctx = _tracker.createInstance<CondExprContext>(_ctx, parentState);
  CParser::CondExprContext *previousContext = _localctx;
  (void)previousContext; // Silence compiler, in case the context is not used by generated code.
  size_t startState = 52;
  enterRecursionRule(_localctx, 52, CParser::RuleCondExpr, precedence);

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
    setState(732);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 111, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<PostIncDecVarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;

      setState(646);
      match(CParser::IDENT);
      setState(647);
      antlrcpp::downCast<PostIncDecVarExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PostIncDecVarExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<PostIncDecIndexExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(648);
      match(CParser::IDENT);
      setState(653); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(649);
        match(CParser::LBRACK);
        setState(650);
        antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->exprContext = expr();
        antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->exprContext);
        setState(651);
        match(CParser::RBRACK);
        setState(655); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(657);
      antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<PostIncDecDerefExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(659);
      match(CParser::STAR);
      setState(660);
      antlrcpp::downCast<PostIncDecDerefExprContext *>(_localctx)->ptr = condExpr(0);
      setState(661);
      antlrcpp::downCast<PostIncDecDerefExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PostIncDecDerefExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CallExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(663);
      match(CParser::IDENT);
      setState(664);
      match(CParser::LPAREN);
      setState(666);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17042967102464) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(665);
        argList();
      }
      setState(668);
      match(CParser::RPAREN);
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CallPtrExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(669);
      match(CParser::LPAREN);
      setState(670);
      expr();
      setState(671);
      match(CParser::RPAREN);
      setState(672);
      match(CParser::LPAREN);
      setState(674);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 17042967102464) != 0) || ((((_la - 69) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 69)) & 1987) != 0)) {
        setState(673);
        argList();
      }
      setState(676);
      match(CParser::RPAREN);
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<IndexExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(678);
      match(CParser::IDENT);
      setState(683); 
      _errHandler->sync(this);
      alt = 1;
      do {
        switch (alt) {
          case 1: {
                setState(679);
                match(CParser::LBRACK);
                setState(680);
                antlrcpp::downCast<IndexExprContext *>(_localctx)->exprContext = expr();
                antlrcpp::downCast<IndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<IndexExprContext *>(_localctx)->exprContext);
                setState(681);
                match(CParser::RBRACK);
                break;
              }

        default:
          throw NoViableAltException(this);
        }
        setState(685); 
        _errHandler->sync(this);
        alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 109, _ctx);
      } while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<VarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(687);
      match(CParser::IDENT);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<NumExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(688);
      match(CParser::NUMBER);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<FloatNumExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(689);
      match(CParser::FLOAT_NUMBER);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CharExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(690);
      match(CParser::CHARLIT);
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<StringLitExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(691);
      match(CParser::STRINGLIT);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<ParenExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(692);
      match(CParser::LPAREN);
      setState(693);
      expr();
      setState(694);
      match(CParser::RPAREN);
      break;
    }

    case 13: {
      _localctx = _tracker.createInstance<CastExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(696);
      match(CParser::LPAREN);
      setState(697);
      typeSpec();
      setState(698);
      match(CParser::RPAREN);
      setState(699);
      condExpr(22);
      break;
    }

    case 14: {
      _localctx = _tracker.createInstance<SizeofTypeExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(701);
      match(CParser::SIZEOF_KW);
      setState(702);
      match(CParser::LPAREN);
      setState(703);
      typeSpec();
      setState(704);
      match(CParser::RPAREN);
      break;
    }

    case 15: {
      _localctx = _tracker.createInstance<SizeofExprExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(706);
      match(CParser::SIZEOF_KW);
      setState(707);
      match(CParser::LPAREN);
      setState(708);
      expr();
      setState(709);
      match(CParser::RPAREN);
      break;
    }

    case 16: {
      _localctx = _tracker.createInstance<DerefExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(711);
      match(CParser::STAR);
      setState(712);
      condExpr(19);
      break;
    }

    case 17: {
      _localctx = _tracker.createInstance<AddrOfExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(713);
      match(CParser::AMP);
      setState(714);
      condExpr(18);
      break;
    }

    case 18: {
      _localctx = _tracker.createInstance<UnaryExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(715);
      antlrcpp::downCast<UnaryExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 15393162788864) != 0))) {
        antlrcpp::downCast<UnaryExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(716);
      condExpr(15);
      break;
    }

    case 19: {
      _localctx = _tracker.createInstance<PreIncDecVarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(717);
      antlrcpp::downCast<PreIncDecVarExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PreIncDecVarExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(718);
      match(CParser::IDENT);
      break;
    }

    case 20: {
      _localctx = _tracker.createInstance<PreIncDecIndexExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(719);
      antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(720);
      match(CParser::IDENT);
      setState(725); 
      _errHandler->sync(this);
      alt = 1;
      do {
        switch (alt) {
          case 1: {
                setState(721);
                match(CParser::LBRACK);
                setState(722);
                antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->exprContext = expr();
                antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->exprContext);
                setState(723);
                match(CParser::RBRACK);
                break;
              }

        default:
          throw NoViableAltException(this);
        }
        setState(727); 
        _errHandler->sync(this);
        alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 110, _ctx);
      } while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
      break;
    }

    case 21: {
      _localctx = _tracker.createInstance<PreIncDecDerefExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(729);
      antlrcpp::downCast<PreIncDecDerefExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == CParser::INC

      || _la == CParser::DEC)) {
        antlrcpp::downCast<PreIncDecDerefExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(730);
      match(CParser::STAR);
      setState(731);
      antlrcpp::downCast<PreIncDecDerefExprContext *>(_localctx)->ptr = condExpr(12);
      break;
    }

    default:
      break;
    }
    _ctx->stop = _input->LT(-1);
    setState(790);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 115, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty())
          triggerExitRuleEvent();
        previousContext = _localctx;
        setState(788);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 114, _ctx)) {
        case 1: {
          auto newContext = _tracker.createInstance<MulExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(734);

          if (!(precpred(_ctx, 11))) throw FailedPredicateException(this, "precpred(_ctx, 11)");
          setState(735);
          antlrcpp::downCast<MulExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 53326313947136) != 0))) {
            antlrcpp::downCast<MulExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(736);
          condExpr(12);
          break;
        }

        case 2: {
          auto newContext = _tracker.createInstance<AddExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(737);

          if (!(precpred(_ctx, 10))) throw FailedPredicateException(this, "precpred(_ctx, 10)");
          setState(738);
          antlrcpp::downCast<AddExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!(_la == CParser::MINUS

          || _la == CParser::PLUS)) {
            antlrcpp::downCast<AddExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(739);
          condExpr(11);
          break;
        }

        case 3: {
          auto newContext = _tracker.createInstance<ShiftExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(740);

          if (!(precpred(_ctx, 9))) throw FailedPredicateException(this, "precpred(_ctx, 9)");
          setState(741);
          antlrcpp::downCast<ShiftExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!(_la == CParser::SHL

          || _la == CParser::SHR)) {
            antlrcpp::downCast<ShiftExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(742);
          condExpr(10);
          break;
        }

        case 4: {
          auto newContext = _tracker.createInstance<RelExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(743);

          if (!(precpred(_ctx, 8))) throw FailedPredicateException(this, "precpred(_ctx, 8)");
          setState(744);
          antlrcpp::downCast<RelExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 8444249301319680) != 0))) {
            antlrcpp::downCast<RelExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(745);
          condExpr(9);
          break;
        }

        case 5: {
          auto newContext = _tracker.createInstance<EqExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(746);

          if (!(precpred(_ctx, 7))) throw FailedPredicateException(this, "precpred(_ctx, 7)");
          setState(747);
          antlrcpp::downCast<EqExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!(_la == CParser::EQ

          || _la == CParser::NE)) {
            antlrcpp::downCast<EqExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(748);
          condExpr(8);
          break;
        }

        case 6: {
          auto newContext = _tracker.createInstance<BitAndExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(749);

          if (!(precpred(_ctx, 6))) throw FailedPredicateException(this, "precpred(_ctx, 6)");
          setState(750);
          match(CParser::AMP);
          setState(751);
          condExpr(7);
          break;
        }

        case 7: {
          auto newContext = _tracker.createInstance<BitXorExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(752);

          if (!(precpred(_ctx, 5))) throw FailedPredicateException(this, "precpred(_ctx, 5)");
          setState(753);
          match(CParser::CARET);
          setState(754);
          condExpr(6);
          break;
        }

        case 8: {
          auto newContext = _tracker.createInstance<BitOrExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(755);

          if (!(precpred(_ctx, 4))) throw FailedPredicateException(this, "precpred(_ctx, 4)");
          setState(756);
          match(CParser::PIPE);
          setState(757);
          condExpr(5);
          break;
        }

        case 9: {
          auto newContext = _tracker.createInstance<AndExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(758);

          if (!(precpred(_ctx, 3))) throw FailedPredicateException(this, "precpred(_ctx, 3)");
          setState(759);
          match(CParser::ANDAND);
          setState(760);
          condExpr(4);
          break;
        }

        case 10: {
          auto newContext = _tracker.createInstance<OrExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(761);

          if (!(precpred(_ctx, 2))) throw FailedPredicateException(this, "precpred(_ctx, 2)");
          setState(762);
          match(CParser::OROR);
          setState(763);
          condExpr(3);
          break;
        }

        case 11: {
          auto newContext = _tracker.createInstance<TernaryExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          newContext->cond = previousContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(764);

          if (!(precpred(_ctx, 1))) throw FailedPredicateException(this, "precpred(_ctx, 1)");
          setState(765);
          match(CParser::QUESTION);
          setState(766);
          antlrcpp::downCast<TernaryExprContext *>(_localctx)->then = expr();
          setState(767);
          match(CParser::COLON);
          setState(768);
          antlrcpp::downCast<TernaryExprContext *>(_localctx)->els = condExpr(1);
          break;
        }

        case 12: {
          auto newContext = _tracker.createInstance<MemberAccessExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          newContext->base = previousContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(770);

          if (!(precpred(_ctx, 17))) throw FailedPredicateException(this, "precpred(_ctx, 17)");
          setState(771);
          match(CParser::DOT);
          setState(772);
          antlrcpp::downCast<MemberAccessExprContext *>(_localctx)->name = match(CParser::IDENT);
          setState(777);
          _errHandler->sync(this);

          switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 112, _ctx)) {
          case 1: {
            setState(773);
            match(CParser::LBRACK);
            setState(774);
            antlrcpp::downCast<MemberAccessExprContext *>(_localctx)->idx = expr();
            setState(775);
            match(CParser::RBRACK);
            break;
          }

          default:
            break;
          }
          break;
        }

        case 13: {
          auto newContext = _tracker.createInstance<MemberAccessPtrExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          newContext->base = previousContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(779);

          if (!(precpred(_ctx, 16))) throw FailedPredicateException(this, "precpred(_ctx, 16)");
          setState(780);
          match(CParser::ARROW);
          setState(781);
          antlrcpp::downCast<MemberAccessPtrExprContext *>(_localctx)->name = match(CParser::IDENT);
          setState(786);
          _errHandler->sync(this);

          switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 113, _ctx)) {
          case 1: {
            setState(782);
            match(CParser::LBRACK);
            setState(783);
            antlrcpp::downCast<MemberAccessPtrExprContext *>(_localctx)->idx = expr();
            setState(784);
            match(CParser::RBRACK);
            break;
          }

          default:
            break;
          }
          break;
        }

        default:
          break;
        } 
      }
      setState(792);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 115, _ctx);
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

CParser::ArgListContext::ArgListContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<CParser::ExprContext *> CParser::ArgListContext::expr() {
  return getRuleContexts<CParser::ExprContext>();
}

CParser::ExprContext* CParser::ArgListContext::expr(size_t i) {
  return getRuleContext<CParser::ExprContext>(i);
}

std::vector<tree::TerminalNode *> CParser::ArgListContext::COMMA() {
  return getTokens(CParser::COMMA);
}

tree::TerminalNode* CParser::ArgListContext::COMMA(size_t i) {
  return getToken(CParser::COMMA, i);
}


size_t CParser::ArgListContext::getRuleIndex() const {
  return CParser::RuleArgList;
}


std::any CParser::ArgListContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitArgList(this);
  else
    return visitor->visitChildren(this);
}

CParser::ArgListContext* CParser::argList() {
  ArgListContext *_localctx = _tracker.createInstance<ArgListContext>(_ctx, getState());
  enterRule(_localctx, 54, CParser::RuleArgList);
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
    setState(793);
    expr();
    setState(798);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CParser::COMMA) {
      setState(794);
      match(CParser::COMMA);
      setState(795);
      expr();
      setState(800);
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

bool CParser::sempred(RuleContext *context, size_t ruleIndex, size_t predicateIndex) {
  switch (ruleIndex) {
    case 26: return condExprSempred(antlrcpp::downCast<CondExprContext *>(context), predicateIndex);

  default:
    break;
  }
  return true;
}

bool CParser::condExprSempred(CondExprContext *_localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 0: return precpred(_ctx, 11);
    case 1: return precpred(_ctx, 10);
    case 2: return precpred(_ctx, 9);
    case 3: return precpred(_ctx, 8);
    case 4: return precpred(_ctx, 7);
    case 5: return precpred(_ctx, 6);
    case 6: return precpred(_ctx, 5);
    case 7: return precpred(_ctx, 4);
    case 8: return precpred(_ctx, 3);
    case 9: return precpred(_ctx, 2);
    case 10: return precpred(_ctx, 1);
    case 11: return precpred(_ctx, 17);
    case 12: return precpred(_ctx, 16);

  default:
    break;
  }
  return true;
}

void CParser::initialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  cparserParserInitialize();
#else
  ::antlr4::internal::call_once(cparserParserOnceFlag, cparserParserInitialize);
#endif
}
