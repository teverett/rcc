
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
      "unionDecl", "structMember", "funcPtrParamTypeList", "enumDecl", "enumMember", 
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
      "'register'", "'volatile'", "'struct'", "'union'", "'enum'", "'('", 
      "')'", "'['", "']'", "'{'", "", "'@'", "';'", "','", "'='", "'*'", 
      "'&'", "'-'", "'!'", "'~'", "'/'", "'%'", "'+'", "'<<'", "'>>'", "'<='", 
      "'>='", "'<'", "'>'", "'=='", "'!='", "'^'", "'|'", "'&&'", "'||'", 
      "'+='", "'-='", "'*='", "'/='", "'%='", "'&='", "'^='", "'|='", "'<<='", 
      "'>>='", "'++'", "'--'", "'\\u003F'", "':'", "'.'", "'->'"
    },
    std::vector<std::string>{
      "", "INT_KW", "CHAR_KW", "SHORT_KW", "LONG_KW", "FLOAT_KW", "DOUBLE_KW", 
      "SIGNED_KW", "UNSIGNED_KW", "VOID_KW", "SIZEOF_KW", "IF_KW", "ELSE_KW", 
      "WHILE_KW", "FOR_KW", "SWITCH_KW", "CASE_KW", "DEFAULT_KW", "RETURN_KW", 
      "BREAK_KW", "CONTINUE_KW", "GOTO_KW", "EXTERN_KW", "STATIC_KW", "CONST_KW", 
      "REGISTER_KW", "VOLATILE_KW", "STRUCT_KW", "UNION_KW", "ENUM_KW", 
      "LPAREN", "RPAREN", "LBRACK", "RBRACK", "LBRACE", "RBRACE", "AT", 
      "SEMI", "COMMA", "ASSIGN", "STAR", "AMP", "MINUS", "BANG", "TILDE", 
      "SLASH", "PERCENT", "PLUS", "SHL", "SHR", "LE", "GE", "LT", "GT", 
      "EQ", "NE", "CARET", "PIPE", "ANDAND", "OROR", "PLUSEQ", "MINUSEQ", 
      "STAREQ", "SLASHEQ", "PERCENTEQ", "AMPEQ", "CARETEQ", "PIPEEQ", "SHLEQ", 
      "SHREQ", "INC", "DEC", "QUESTION", "COLON", "DOT", "ARROW", "IDENT", 
      "NUMBER", "FLOAT_NUMBER", "CHARLIT", "STRINGLIT", "LINE_COMMENT", 
      "BLOCK_COMMENT", "WS", "ASM_BEGIN", "ASM_TEXT", "ASM_END"
    }
  );
  static const int32_t serializedATNSegment[] = {
  	4,1,86,822,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,2,14,7,
  	14,2,15,7,15,2,16,7,16,2,17,7,17,2,18,7,18,2,19,7,19,2,20,7,20,2,21,7,
  	21,2,22,7,22,2,23,7,23,2,24,7,24,2,25,7,25,2,26,7,26,2,27,7,27,2,28,7,
  	28,1,0,5,0,60,8,0,10,0,12,0,63,9,0,1,0,1,0,1,1,1,1,5,1,69,8,1,10,1,12,
  	1,72,9,1,1,1,1,1,4,1,76,8,1,11,1,12,1,77,3,1,80,8,1,1,2,3,2,83,8,2,1,
  	2,1,2,3,2,87,8,2,1,2,1,2,3,2,91,8,2,1,2,3,2,94,8,2,1,2,1,2,3,2,98,8,2,
  	1,2,1,2,1,2,3,2,103,8,2,1,2,3,2,106,8,2,1,2,1,2,3,2,110,8,2,1,2,1,2,1,
  	2,1,2,1,2,1,2,1,2,1,2,1,2,3,2,121,8,2,1,3,1,3,1,3,1,3,1,3,3,3,128,8,3,
  	1,4,1,4,1,4,1,4,3,4,134,8,4,1,4,1,4,4,4,138,8,4,11,4,12,4,139,1,4,1,4,
  	1,4,1,5,1,5,1,5,1,5,3,5,149,8,5,1,5,1,5,4,5,153,8,5,11,5,12,5,154,1,5,
  	1,5,1,5,1,6,1,6,1,6,1,6,1,6,3,6,165,8,6,1,6,1,6,1,6,1,6,1,6,1,6,1,6,1,
  	6,1,6,3,6,176,8,6,1,6,1,6,1,6,3,6,181,8,6,1,7,1,7,1,7,5,7,186,8,7,10,
  	7,12,7,189,9,7,1,7,3,7,192,8,7,1,8,1,8,1,8,1,8,1,8,1,8,5,8,200,8,8,10,
  	8,12,8,203,9,8,1,8,3,8,206,8,8,1,8,1,8,1,8,1,9,1,9,1,9,3,9,214,8,9,1,
  	9,3,9,217,8,9,1,10,1,10,1,10,1,10,1,10,3,10,224,8,10,1,10,1,10,1,10,3,
  	10,229,8,10,1,10,1,10,1,10,3,10,234,8,10,1,10,1,10,1,10,1,10,3,10,240,
  	8,10,1,10,1,10,1,10,3,10,245,8,10,1,10,1,10,3,10,249,8,10,1,10,1,10,3,
  	10,253,8,10,3,10,255,8,10,1,11,1,11,3,11,259,8,11,1,12,1,12,1,12,5,12,
  	264,8,12,10,12,12,12,267,9,12,1,12,3,12,270,8,12,1,13,3,13,273,8,13,1,
  	13,3,13,276,8,13,1,13,3,13,279,8,13,1,13,1,13,1,13,1,13,3,13,285,8,13,
  	1,13,3,13,288,8,13,1,13,3,13,291,8,13,1,13,1,13,1,13,1,13,1,13,1,13,1,
  	13,3,13,300,8,13,1,13,1,13,3,13,304,8,13,1,14,1,14,3,14,308,8,14,1,14,
  	3,14,311,8,14,1,14,1,14,1,14,1,14,5,14,317,8,14,10,14,12,14,320,9,14,
  	1,14,1,14,1,14,3,14,325,8,14,1,14,3,14,328,8,14,1,14,3,14,331,8,14,1,
  	14,1,14,1,14,1,14,5,14,337,8,14,10,14,12,14,340,9,14,1,14,1,14,3,14,344,
  	8,14,1,15,1,15,1,15,1,15,4,15,350,8,15,11,15,12,15,351,1,15,3,15,355,
  	8,15,1,16,1,16,1,16,1,16,4,16,361,8,16,11,16,12,16,362,1,16,1,16,3,16,
  	367,8,16,1,16,1,16,3,16,371,8,16,1,16,1,16,1,16,3,16,376,8,16,1,16,1,
  	16,3,16,380,8,16,3,16,382,8,16,1,16,1,16,3,16,386,8,16,3,16,388,8,16,
  	1,17,1,17,1,17,1,17,5,17,394,8,17,10,17,12,17,397,9,17,1,17,1,17,1,18,
  	3,18,402,8,18,1,18,1,18,3,18,406,8,18,1,19,1,19,5,19,410,8,19,10,19,12,
  	19,413,9,19,1,19,1,19,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,3,20,425,
  	8,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,3,20,436,8,20,1,20,
  	1,20,3,20,440,8,20,1,20,1,20,3,20,444,8,20,1,20,1,20,1,20,1,20,1,20,1,
  	20,1,20,1,20,5,20,454,8,20,10,20,12,20,457,9,20,1,20,1,20,1,20,1,20,3,
  	20,463,8,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,20,1,
  	20,1,20,3,20,478,8,20,1,20,1,20,1,20,1,20,1,20,3,20,485,8,20,1,21,3,21,
  	488,8,21,1,21,3,21,491,8,21,1,21,3,21,494,8,21,1,21,1,21,1,21,1,21,5,
  	21,500,8,21,10,21,12,21,503,9,21,1,21,1,21,3,21,507,8,21,1,21,3,21,510,
  	8,21,1,21,1,21,1,21,1,21,5,21,516,8,21,10,21,12,21,519,9,21,1,21,3,21,
  	522,8,21,1,21,3,21,525,8,21,1,21,3,21,528,8,21,1,21,1,21,1,21,1,21,1,
  	21,1,21,1,21,3,21,537,8,21,1,21,1,21,1,21,3,21,542,8,21,1,21,3,21,545,
  	8,21,1,22,1,22,1,22,1,22,4,22,551,8,22,11,22,12,22,552,1,22,1,22,3,22,
  	557,8,22,1,22,1,22,1,22,3,22,562,8,22,3,22,564,8,22,1,23,1,23,1,23,1,
  	23,4,23,570,8,23,11,23,12,23,571,1,23,1,23,3,23,576,8,23,1,23,1,23,1,
  	23,3,23,581,8,23,1,23,1,23,3,23,585,8,23,3,23,587,8,23,3,23,589,8,23,
  	1,24,1,24,3,24,593,8,24,1,24,1,24,3,24,597,8,24,1,24,1,24,5,24,601,8,
  	24,10,24,12,24,604,9,24,1,24,1,24,1,24,5,24,609,8,24,10,24,12,24,612,
  	9,24,3,24,614,8,24,1,25,1,25,1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,
  	1,26,1,26,4,26,628,8,26,11,26,12,26,629,1,26,1,26,1,26,1,26,1,26,1,26,
  	1,26,1,26,1,26,1,26,1,26,1,26,1,26,1,26,3,26,646,8,26,1,26,1,26,1,26,
  	1,26,1,26,1,26,1,26,1,26,1,26,1,26,3,26,658,8,26,1,26,1,26,1,26,1,26,
  	3,26,664,8,26,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,4,27,674,8,27,11,
  	27,12,27,675,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,3,27,687,8,
  	27,1,27,1,27,1,27,1,27,1,27,1,27,3,27,695,8,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,4,27,704,8,27,11,27,12,27,705,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,1,27,4,27,746,8,27,11,27,12,27,747,1,27,1,27,1,27,3,
  	27,753,8,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,1,
  	27,1,27,1,27,1,27,3,27,798,8,27,1,27,1,27,1,27,1,27,1,27,1,27,1,27,3,
  	27,807,8,27,5,27,809,8,27,10,27,12,27,812,9,27,1,28,1,28,1,28,5,28,817,
  	8,28,10,28,12,28,820,9,28,1,28,0,1,54,29,0,2,4,6,8,10,12,14,16,18,20,
  	22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,0,10,1,0,7,8,1,
  	0,77,78,2,0,39,39,60,69,1,0,70,71,1,0,42,44,2,0,40,40,45,46,2,0,42,42,
  	47,47,1,0,48,49,1,0,50,53,1,0,54,55,970,0,61,1,0,0,0,2,79,1,0,0,0,4,120,
  	1,0,0,0,6,127,1,0,0,0,8,129,1,0,0,0,10,144,1,0,0,0,12,180,1,0,0,0,14,
  	191,1,0,0,0,16,193,1,0,0,0,18,210,1,0,0,0,20,254,1,0,0,0,22,258,1,0,0,
  	0,24,269,1,0,0,0,26,303,1,0,0,0,28,343,1,0,0,0,30,354,1,0,0,0,32,387,
  	1,0,0,0,34,389,1,0,0,0,36,405,1,0,0,0,38,407,1,0,0,0,40,484,1,0,0,0,42,
  	544,1,0,0,0,44,563,1,0,0,0,46,588,1,0,0,0,48,613,1,0,0,0,50,615,1,0,0,
  	0,52,663,1,0,0,0,54,752,1,0,0,0,56,813,1,0,0,0,58,60,3,6,3,0,59,58,1,
  	0,0,0,60,63,1,0,0,0,61,59,1,0,0,0,61,62,1,0,0,0,62,64,1,0,0,0,63,61,1,
  	0,0,0,64,65,5,0,0,1,65,1,1,0,0,0,66,70,3,4,2,0,67,69,5,40,0,0,68,67,1,
  	0,0,0,69,72,1,0,0,0,70,68,1,0,0,0,70,71,1,0,0,0,71,80,1,0,0,0,72,70,1,
  	0,0,0,73,75,5,9,0,0,74,76,5,40,0,0,75,74,1,0,0,0,76,77,1,0,0,0,77,75,
  	1,0,0,0,77,78,1,0,0,0,78,80,1,0,0,0,79,66,1,0,0,0,79,73,1,0,0,0,80,3,
  	1,0,0,0,81,83,7,0,0,0,82,81,1,0,0,0,82,83,1,0,0,0,83,84,1,0,0,0,84,121,
  	5,2,0,0,85,87,7,0,0,0,86,85,1,0,0,0,86,87,1,0,0,0,87,88,1,0,0,0,88,90,
  	5,3,0,0,89,91,5,1,0,0,90,89,1,0,0,0,90,91,1,0,0,0,91,121,1,0,0,0,92,94,
  	7,0,0,0,93,92,1,0,0,0,93,94,1,0,0,0,94,95,1,0,0,0,95,121,5,1,0,0,96,98,
  	7,0,0,0,97,96,1,0,0,0,97,98,1,0,0,0,98,99,1,0,0,0,99,100,5,4,0,0,100,
  	102,5,4,0,0,101,103,5,1,0,0,102,101,1,0,0,0,102,103,1,0,0,0,103,121,1,
  	0,0,0,104,106,7,0,0,0,105,104,1,0,0,0,105,106,1,0,0,0,106,107,1,0,0,0,
  	107,109,5,4,0,0,108,110,5,1,0,0,109,108,1,0,0,0,109,110,1,0,0,0,110,121,
  	1,0,0,0,111,121,7,0,0,0,112,121,5,5,0,0,113,121,5,6,0,0,114,115,5,27,
  	0,0,115,121,5,76,0,0,116,117,5,28,0,0,117,121,5,76,0,0,118,119,5,29,0,
  	0,119,121,5,76,0,0,120,82,1,0,0,0,120,86,1,0,0,0,120,93,1,0,0,0,120,97,
  	1,0,0,0,120,105,1,0,0,0,120,111,1,0,0,0,120,112,1,0,0,0,120,113,1,0,0,
  	0,120,114,1,0,0,0,120,116,1,0,0,0,120,118,1,0,0,0,121,5,1,0,0,0,122,128,
  	3,20,10,0,123,128,3,28,14,0,124,128,3,8,4,0,125,128,3,10,5,0,126,128,
  	3,16,8,0,127,122,1,0,0,0,127,123,1,0,0,0,127,124,1,0,0,0,127,125,1,0,
  	0,0,127,126,1,0,0,0,128,7,1,0,0,0,129,130,5,27,0,0,130,133,5,76,0,0,131,
  	132,5,36,0,0,132,134,5,76,0,0,133,131,1,0,0,0,133,134,1,0,0,0,134,135,
  	1,0,0,0,135,137,5,34,0,0,136,138,3,12,6,0,137,136,1,0,0,0,138,139,1,0,
  	0,0,139,137,1,0,0,0,139,140,1,0,0,0,140,141,1,0,0,0,141,142,5,35,0,0,
  	142,143,5,37,0,0,143,9,1,0,0,0,144,145,5,28,0,0,145,148,5,76,0,0,146,
  	147,5,36,0,0,147,149,5,76,0,0,148,146,1,0,0,0,148,149,1,0,0,0,149,150,
  	1,0,0,0,150,152,5,34,0,0,151,153,3,12,6,0,152,151,1,0,0,0,153,154,1,0,
  	0,0,154,152,1,0,0,0,154,155,1,0,0,0,155,156,1,0,0,0,156,157,5,35,0,0,
  	157,158,5,37,0,0,158,11,1,0,0,0,159,160,3,2,1,0,160,164,5,76,0,0,161,
  	162,5,32,0,0,162,163,5,77,0,0,163,165,5,33,0,0,164,161,1,0,0,0,164,165,
  	1,0,0,0,165,166,1,0,0,0,166,167,5,37,0,0,167,181,1,0,0,0,168,169,3,22,
  	11,0,169,170,5,30,0,0,170,171,5,40,0,0,171,172,5,76,0,0,172,173,5,31,
  	0,0,173,175,5,30,0,0,174,176,3,14,7,0,175,174,1,0,0,0,175,176,1,0,0,0,
  	176,177,1,0,0,0,177,178,5,31,0,0,178,179,5,37,0,0,179,181,1,0,0,0,180,
  	159,1,0,0,0,180,168,1,0,0,0,181,13,1,0,0,0,182,187,3,2,1,0,183,184,5,
  	38,0,0,184,186,3,2,1,0,185,183,1,0,0,0,186,189,1,0,0,0,187,185,1,0,0,
  	0,187,188,1,0,0,0,188,192,1,0,0,0,189,187,1,0,0,0,190,192,5,9,0,0,191,
  	182,1,0,0,0,191,190,1,0,0,0,192,15,1,0,0,0,193,194,5,29,0,0,194,195,5,
  	76,0,0,195,196,5,34,0,0,196,201,3,18,9,0,197,198,5,38,0,0,198,200,3,18,
  	9,0,199,197,1,0,0,0,200,203,1,0,0,0,201,199,1,0,0,0,201,202,1,0,0,0,202,
  	205,1,0,0,0,203,201,1,0,0,0,204,206,5,38,0,0,205,204,1,0,0,0,205,206,
  	1,0,0,0,206,207,1,0,0,0,207,208,5,35,0,0,208,209,5,37,0,0,209,17,1,0,
  	0,0,210,216,5,76,0,0,211,213,5,39,0,0,212,214,5,42,0,0,213,212,1,0,0,
  	0,213,214,1,0,0,0,214,215,1,0,0,0,215,217,5,77,0,0,216,211,1,0,0,0,216,
  	217,1,0,0,0,217,19,1,0,0,0,218,219,5,22,0,0,219,220,3,22,11,0,220,221,
  	5,76,0,0,221,223,5,30,0,0,222,224,3,24,12,0,223,222,1,0,0,0,223,224,1,
  	0,0,0,224,225,1,0,0,0,225,228,5,31,0,0,226,227,5,36,0,0,227,229,5,76,
  	0,0,228,226,1,0,0,0,228,229,1,0,0,0,229,230,1,0,0,0,230,231,5,37,0,0,
  	231,255,1,0,0,0,232,234,5,23,0,0,233,232,1,0,0,0,233,234,1,0,0,0,234,
  	235,1,0,0,0,235,236,3,22,11,0,236,237,5,76,0,0,237,239,5,30,0,0,238,240,
  	3,24,12,0,239,238,1,0,0,0,239,240,1,0,0,0,240,241,1,0,0,0,241,244,5,31,
  	0,0,242,243,5,36,0,0,243,245,5,76,0,0,244,242,1,0,0,0,244,245,1,0,0,0,
  	245,248,1,0,0,0,246,247,5,36,0,0,247,249,5,77,0,0,248,246,1,0,0,0,248,
  	249,1,0,0,0,249,252,1,0,0,0,250,253,3,38,19,0,251,253,5,37,0,0,252,250,
  	1,0,0,0,252,251,1,0,0,0,253,255,1,0,0,0,254,218,1,0,0,0,254,233,1,0,0,
  	0,255,21,1,0,0,0,256,259,3,2,1,0,257,259,5,9,0,0,258,256,1,0,0,0,258,
  	257,1,0,0,0,259,23,1,0,0,0,260,265,3,26,13,0,261,262,5,38,0,0,262,264,
  	3,26,13,0,263,261,1,0,0,0,264,267,1,0,0,0,265,263,1,0,0,0,265,266,1,0,
  	0,0,266,270,1,0,0,0,267,265,1,0,0,0,268,270,5,9,0,0,269,260,1,0,0,0,269,
  	268,1,0,0,0,270,25,1,0,0,0,271,273,5,25,0,0,272,271,1,0,0,0,272,273,1,
  	0,0,0,273,275,1,0,0,0,274,276,5,24,0,0,275,274,1,0,0,0,275,276,1,0,0,
  	0,276,278,1,0,0,0,277,279,5,26,0,0,278,277,1,0,0,0,278,279,1,0,0,0,279,
  	280,1,0,0,0,280,281,3,2,1,0,281,282,5,76,0,0,282,304,1,0,0,0,283,285,
  	5,25,0,0,284,283,1,0,0,0,284,285,1,0,0,0,285,287,1,0,0,0,286,288,5,24,
  	0,0,287,286,1,0,0,0,287,288,1,0,0,0,288,290,1,0,0,0,289,291,5,26,0,0,
  	290,289,1,0,0,0,290,291,1,0,0,0,291,292,1,0,0,0,292,293,3,22,11,0,293,
  	294,5,30,0,0,294,295,5,40,0,0,295,296,5,76,0,0,296,297,5,31,0,0,297,299,
  	5,30,0,0,298,300,3,14,7,0,299,298,1,0,0,0,299,300,1,0,0,0,300,301,1,0,
  	0,0,301,302,5,31,0,0,302,304,1,0,0,0,303,272,1,0,0,0,303,284,1,0,0,0,
  	304,27,1,0,0,0,305,307,5,22,0,0,306,308,5,24,0,0,307,306,1,0,0,0,307,
  	308,1,0,0,0,308,310,1,0,0,0,309,311,5,26,0,0,310,309,1,0,0,0,310,311,
  	1,0,0,0,311,312,1,0,0,0,312,313,3,2,1,0,313,318,3,30,15,0,314,315,5,38,
  	0,0,315,317,3,30,15,0,316,314,1,0,0,0,317,320,1,0,0,0,318,316,1,0,0,0,
  	318,319,1,0,0,0,319,321,1,0,0,0,320,318,1,0,0,0,321,322,5,37,0,0,322,
  	344,1,0,0,0,323,325,5,23,0,0,324,323,1,0,0,0,324,325,1,0,0,0,325,327,
  	1,0,0,0,326,328,5,24,0,0,327,326,1,0,0,0,327,328,1,0,0,0,328,330,1,0,
  	0,0,329,331,5,26,0,0,330,329,1,0,0,0,330,331,1,0,0,0,331,332,1,0,0,0,
  	332,333,3,2,1,0,333,338,3,32,16,0,334,335,5,38,0,0,335,337,3,32,16,0,
  	336,334,1,0,0,0,337,340,1,0,0,0,338,336,1,0,0,0,338,339,1,0,0,0,339,341,
  	1,0,0,0,340,338,1,0,0,0,341,342,5,37,0,0,342,344,1,0,0,0,343,305,1,0,
  	0,0,343,324,1,0,0,0,344,29,1,0,0,0,345,349,5,76,0,0,346,347,5,32,0,0,
  	347,348,5,77,0,0,348,350,5,33,0,0,349,346,1,0,0,0,350,351,1,0,0,0,351,
  	349,1,0,0,0,351,352,1,0,0,0,352,355,1,0,0,0,353,355,5,76,0,0,354,345,
  	1,0,0,0,354,353,1,0,0,0,355,31,1,0,0,0,356,360,5,76,0,0,357,358,5,32,
  	0,0,358,359,5,77,0,0,359,361,5,33,0,0,360,357,1,0,0,0,361,362,1,0,0,0,
  	362,360,1,0,0,0,362,363,1,0,0,0,363,366,1,0,0,0,364,365,5,39,0,0,365,
  	367,3,34,17,0,366,364,1,0,0,0,366,367,1,0,0,0,367,370,1,0,0,0,368,369,
  	5,36,0,0,369,371,5,77,0,0,370,368,1,0,0,0,370,371,1,0,0,0,371,388,1,0,
  	0,0,372,381,5,76,0,0,373,379,5,39,0,0,374,376,5,42,0,0,375,374,1,0,0,
  	0,375,376,1,0,0,0,376,377,1,0,0,0,377,380,7,1,0,0,378,380,5,76,0,0,379,
  	375,1,0,0,0,379,378,1,0,0,0,380,382,1,0,0,0,381,373,1,0,0,0,381,382,1,
  	0,0,0,382,385,1,0,0,0,383,384,5,36,0,0,384,386,5,77,0,0,385,383,1,0,0,
  	0,385,386,1,0,0,0,386,388,1,0,0,0,387,356,1,0,0,0,387,372,1,0,0,0,388,
  	33,1,0,0,0,389,390,5,34,0,0,390,395,3,36,18,0,391,392,5,38,0,0,392,394,
  	3,36,18,0,393,391,1,0,0,0,394,397,1,0,0,0,395,393,1,0,0,0,395,396,1,0,
  	0,0,396,398,1,0,0,0,397,395,1,0,0,0,398,399,5,35,0,0,399,35,1,0,0,0,400,
  	402,5,42,0,0,401,400,1,0,0,0,401,402,1,0,0,0,402,403,1,0,0,0,403,406,
  	7,1,0,0,404,406,5,76,0,0,405,401,1,0,0,0,405,404,1,0,0,0,406,37,1,0,0,
  	0,407,411,5,34,0,0,408,410,3,40,20,0,409,408,1,0,0,0,410,413,1,0,0,0,
  	411,409,1,0,0,0,411,412,1,0,0,0,412,414,1,0,0,0,413,411,1,0,0,0,414,415,
  	5,35,0,0,415,39,1,0,0,0,416,485,3,38,19,0,417,418,5,11,0,0,418,419,5,
  	30,0,0,419,420,3,52,26,0,420,421,5,31,0,0,421,424,3,40,20,0,422,423,5,
  	12,0,0,423,425,3,40,20,0,424,422,1,0,0,0,424,425,1,0,0,0,425,485,1,0,
  	0,0,426,427,5,13,0,0,427,428,5,30,0,0,428,429,3,52,26,0,429,430,5,31,
  	0,0,430,431,3,40,20,0,431,485,1,0,0,0,432,433,5,14,0,0,433,435,5,30,0,
  	0,434,436,3,42,21,0,435,434,1,0,0,0,435,436,1,0,0,0,436,437,1,0,0,0,437,
  	439,5,37,0,0,438,440,3,52,26,0,439,438,1,0,0,0,439,440,1,0,0,0,440,441,
  	1,0,0,0,441,443,5,37,0,0,442,444,3,42,21,0,443,442,1,0,0,0,443,444,1,
  	0,0,0,444,445,1,0,0,0,445,446,5,31,0,0,446,485,3,40,20,0,447,448,5,15,
  	0,0,448,449,5,30,0,0,449,450,3,52,26,0,450,451,5,31,0,0,451,455,5,34,
  	0,0,452,454,3,48,24,0,453,452,1,0,0,0,454,457,1,0,0,0,455,453,1,0,0,0,
  	455,456,1,0,0,0,456,458,1,0,0,0,457,455,1,0,0,0,458,459,5,35,0,0,459,
  	485,1,0,0,0,460,462,5,18,0,0,461,463,3,52,26,0,462,461,1,0,0,0,462,463,
  	1,0,0,0,463,464,1,0,0,0,464,485,5,37,0,0,465,466,5,19,0,0,466,485,5,37,
  	0,0,467,468,5,20,0,0,468,485,5,37,0,0,469,470,5,21,0,0,470,471,5,76,0,
  	0,471,485,5,37,0,0,472,473,5,76,0,0,473,474,5,73,0,0,474,485,3,40,20,
  	0,475,477,5,84,0,0,476,478,5,85,0,0,477,476,1,0,0,0,477,478,1,0,0,0,478,
  	479,1,0,0,0,479,485,5,86,0,0,480,481,3,42,21,0,481,482,5,37,0,0,482,485,
  	1,0,0,0,483,485,5,37,0,0,484,416,1,0,0,0,484,417,1,0,0,0,484,426,1,0,
  	0,0,484,432,1,0,0,0,484,447,1,0,0,0,484,460,1,0,0,0,484,465,1,0,0,0,484,
  	467,1,0,0,0,484,469,1,0,0,0,484,472,1,0,0,0,484,475,1,0,0,0,484,480,1,
  	0,0,0,484,483,1,0,0,0,485,41,1,0,0,0,486,488,5,25,0,0,487,486,1,0,0,0,
  	487,488,1,0,0,0,488,490,1,0,0,0,489,491,5,24,0,0,490,489,1,0,0,0,490,
  	491,1,0,0,0,491,493,1,0,0,0,492,494,5,26,0,0,493,492,1,0,0,0,493,494,
  	1,0,0,0,494,495,1,0,0,0,495,496,3,2,1,0,496,501,3,44,22,0,497,498,5,38,
  	0,0,498,500,3,44,22,0,499,497,1,0,0,0,500,503,1,0,0,0,501,499,1,0,0,0,
  	501,502,1,0,0,0,502,545,1,0,0,0,503,501,1,0,0,0,504,506,5,23,0,0,505,
  	507,5,24,0,0,506,505,1,0,0,0,506,507,1,0,0,0,507,509,1,0,0,0,508,510,
  	5,26,0,0,509,508,1,0,0,0,509,510,1,0,0,0,510,511,1,0,0,0,511,512,3,2,
  	1,0,512,517,3,46,23,0,513,514,5,38,0,0,514,516,3,46,23,0,515,513,1,0,
  	0,0,516,519,1,0,0,0,517,515,1,0,0,0,517,518,1,0,0,0,518,545,1,0,0,0,519,
  	517,1,0,0,0,520,522,5,25,0,0,521,520,1,0,0,0,521,522,1,0,0,0,522,524,
  	1,0,0,0,523,525,5,24,0,0,524,523,1,0,0,0,524,525,1,0,0,0,525,527,1,0,
  	0,0,526,528,5,26,0,0,527,526,1,0,0,0,527,528,1,0,0,0,528,529,1,0,0,0,
  	529,530,3,22,11,0,530,531,5,30,0,0,531,532,5,40,0,0,532,533,5,76,0,0,
  	533,534,5,31,0,0,534,536,5,30,0,0,535,537,3,14,7,0,536,535,1,0,0,0,536,
  	537,1,0,0,0,537,538,1,0,0,0,538,541,5,31,0,0,539,540,5,39,0,0,540,542,
  	3,52,26,0,541,539,1,0,0,0,541,542,1,0,0,0,542,545,1,0,0,0,543,545,3,52,
  	26,0,544,487,1,0,0,0,544,504,1,0,0,0,544,521,1,0,0,0,544,543,1,0,0,0,
  	545,43,1,0,0,0,546,550,5,76,0,0,547,548,5,32,0,0,548,549,5,77,0,0,549,
  	551,5,33,0,0,550,547,1,0,0,0,551,552,1,0,0,0,552,550,1,0,0,0,552,553,
  	1,0,0,0,553,556,1,0,0,0,554,555,5,39,0,0,555,557,3,34,17,0,556,554,1,
  	0,0,0,556,557,1,0,0,0,557,564,1,0,0,0,558,561,5,76,0,0,559,560,5,39,0,
  	0,560,562,3,52,26,0,561,559,1,0,0,0,561,562,1,0,0,0,562,564,1,0,0,0,563,
  	546,1,0,0,0,563,558,1,0,0,0,564,45,1,0,0,0,565,569,5,76,0,0,566,567,5,
  	32,0,0,567,568,5,77,0,0,568,570,5,33,0,0,569,566,1,0,0,0,570,571,1,0,
  	0,0,571,569,1,0,0,0,571,572,1,0,0,0,572,575,1,0,0,0,573,574,5,39,0,0,
  	574,576,3,34,17,0,575,573,1,0,0,0,575,576,1,0,0,0,576,589,1,0,0,0,577,
  	586,5,76,0,0,578,584,5,39,0,0,579,581,5,42,0,0,580,579,1,0,0,0,580,581,
  	1,0,0,0,581,582,1,0,0,0,582,585,5,77,0,0,583,585,5,76,0,0,584,580,1,0,
  	0,0,584,583,1,0,0,0,585,587,1,0,0,0,586,578,1,0,0,0,586,587,1,0,0,0,587,
  	589,1,0,0,0,588,565,1,0,0,0,588,577,1,0,0,0,589,47,1,0,0,0,590,596,5,
  	16,0,0,591,593,5,42,0,0,592,591,1,0,0,0,592,593,1,0,0,0,593,594,1,0,0,
  	0,594,597,5,77,0,0,595,597,5,76,0,0,596,592,1,0,0,0,596,595,1,0,0,0,597,
  	598,1,0,0,0,598,602,5,73,0,0,599,601,3,40,20,0,600,599,1,0,0,0,601,604,
  	1,0,0,0,602,600,1,0,0,0,602,603,1,0,0,0,603,614,1,0,0,0,604,602,1,0,0,
  	0,605,606,5,17,0,0,606,610,5,73,0,0,607,609,3,40,20,0,608,607,1,0,0,0,
  	609,612,1,0,0,0,610,608,1,0,0,0,610,611,1,0,0,0,611,614,1,0,0,0,612,610,
  	1,0,0,0,613,590,1,0,0,0,613,605,1,0,0,0,614,49,1,0,0,0,615,616,7,2,0,
  	0,616,51,1,0,0,0,617,618,5,40,0,0,618,619,3,54,27,0,619,620,3,50,25,0,
  	620,621,3,52,26,0,621,664,1,0,0,0,622,627,5,76,0,0,623,624,5,32,0,0,624,
  	625,3,52,26,0,625,626,5,33,0,0,626,628,1,0,0,0,627,623,1,0,0,0,628,629,
  	1,0,0,0,629,627,1,0,0,0,629,630,1,0,0,0,630,631,1,0,0,0,631,632,3,50,
  	25,0,632,633,3,52,26,0,633,664,1,0,0,0,634,635,5,76,0,0,635,636,3,50,
  	25,0,636,637,3,52,26,0,637,664,1,0,0,0,638,639,3,54,27,0,639,640,5,74,
  	0,0,640,645,5,76,0,0,641,642,5,32,0,0,642,643,3,52,26,0,643,644,5,33,
  	0,0,644,646,1,0,0,0,645,641,1,0,0,0,645,646,1,0,0,0,646,647,1,0,0,0,647,
  	648,3,50,25,0,648,649,3,52,26,0,649,664,1,0,0,0,650,651,3,54,27,0,651,
  	652,5,75,0,0,652,657,5,76,0,0,653,654,5,32,0,0,654,655,3,52,26,0,655,
  	656,5,33,0,0,656,658,1,0,0,0,657,653,1,0,0,0,657,658,1,0,0,0,658,659,
  	1,0,0,0,659,660,3,50,25,0,660,661,3,52,26,0,661,664,1,0,0,0,662,664,3,
  	54,27,0,663,617,1,0,0,0,663,622,1,0,0,0,663,634,1,0,0,0,663,638,1,0,0,
  	0,663,650,1,0,0,0,663,662,1,0,0,0,664,53,1,0,0,0,665,666,6,27,-1,0,666,
  	667,5,76,0,0,667,753,7,3,0,0,668,673,5,76,0,0,669,670,5,32,0,0,670,671,
  	3,52,26,0,671,672,5,33,0,0,672,674,1,0,0,0,673,669,1,0,0,0,674,675,1,
  	0,0,0,675,673,1,0,0,0,675,676,1,0,0,0,676,677,1,0,0,0,677,678,7,3,0,0,
  	678,753,1,0,0,0,679,680,5,40,0,0,680,681,3,54,27,0,681,682,7,3,0,0,682,
  	753,1,0,0,0,683,684,5,76,0,0,684,686,5,30,0,0,685,687,3,56,28,0,686,685,
  	1,0,0,0,686,687,1,0,0,0,687,688,1,0,0,0,688,753,5,31,0,0,689,690,5,30,
  	0,0,690,691,3,52,26,0,691,692,5,31,0,0,692,694,5,30,0,0,693,695,3,56,
  	28,0,694,693,1,0,0,0,694,695,1,0,0,0,695,696,1,0,0,0,696,697,5,31,0,0,
  	697,753,1,0,0,0,698,703,5,76,0,0,699,700,5,32,0,0,700,701,3,52,26,0,701,
  	702,5,33,0,0,702,704,1,0,0,0,703,699,1,0,0,0,704,705,1,0,0,0,705,703,
  	1,0,0,0,705,706,1,0,0,0,706,753,1,0,0,0,707,753,5,76,0,0,708,753,5,77,
  	0,0,709,753,5,78,0,0,710,753,5,79,0,0,711,753,5,80,0,0,712,713,5,30,0,
  	0,713,714,3,52,26,0,714,715,5,31,0,0,715,753,1,0,0,0,716,717,5,30,0,0,
  	717,718,3,2,1,0,718,719,5,31,0,0,719,720,3,54,27,22,720,753,1,0,0,0,721,
  	722,5,10,0,0,722,723,5,30,0,0,723,724,3,2,1,0,724,725,5,31,0,0,725,753,
  	1,0,0,0,726,727,5,10,0,0,727,728,5,30,0,0,728,729,3,52,26,0,729,730,5,
  	31,0,0,730,753,1,0,0,0,731,732,5,40,0,0,732,753,3,54,27,19,733,734,5,
  	41,0,0,734,753,3,54,27,18,735,736,7,4,0,0,736,753,3,54,27,15,737,738,
  	7,3,0,0,738,753,5,76,0,0,739,740,7,3,0,0,740,745,5,76,0,0,741,742,5,32,
  	0,0,742,743,3,52,26,0,743,744,5,33,0,0,744,746,1,0,0,0,745,741,1,0,0,
  	0,746,747,1,0,0,0,747,745,1,0,0,0,747,748,1,0,0,0,748,753,1,0,0,0,749,
  	750,7,3,0,0,750,751,5,40,0,0,751,753,3,54,27,12,752,665,1,0,0,0,752,668,
  	1,0,0,0,752,679,1,0,0,0,752,683,1,0,0,0,752,689,1,0,0,0,752,698,1,0,0,
  	0,752,707,1,0,0,0,752,708,1,0,0,0,752,709,1,0,0,0,752,710,1,0,0,0,752,
  	711,1,0,0,0,752,712,1,0,0,0,752,716,1,0,0,0,752,721,1,0,0,0,752,726,1,
  	0,0,0,752,731,1,0,0,0,752,733,1,0,0,0,752,735,1,0,0,0,752,737,1,0,0,0,
  	752,739,1,0,0,0,752,749,1,0,0,0,753,810,1,0,0,0,754,755,10,11,0,0,755,
  	756,7,5,0,0,756,809,3,54,27,12,757,758,10,10,0,0,758,759,7,6,0,0,759,
  	809,3,54,27,11,760,761,10,9,0,0,761,762,7,7,0,0,762,809,3,54,27,10,763,
  	764,10,8,0,0,764,765,7,8,0,0,765,809,3,54,27,9,766,767,10,7,0,0,767,768,
  	7,9,0,0,768,809,3,54,27,8,769,770,10,6,0,0,770,771,5,41,0,0,771,809,3,
  	54,27,7,772,773,10,5,0,0,773,774,5,56,0,0,774,809,3,54,27,6,775,776,10,
  	4,0,0,776,777,5,57,0,0,777,809,3,54,27,5,778,779,10,3,0,0,779,780,5,58,
  	0,0,780,809,3,54,27,4,781,782,10,2,0,0,782,783,5,59,0,0,783,809,3,54,
  	27,3,784,785,10,1,0,0,785,786,5,72,0,0,786,787,3,52,26,0,787,788,5,73,
  	0,0,788,789,3,54,27,1,789,809,1,0,0,0,790,791,10,17,0,0,791,792,5,74,
  	0,0,792,797,5,76,0,0,793,794,5,32,0,0,794,795,3,52,26,0,795,796,5,33,
  	0,0,796,798,1,0,0,0,797,793,1,0,0,0,797,798,1,0,0,0,798,809,1,0,0,0,799,
  	800,10,16,0,0,800,801,5,75,0,0,801,806,5,76,0,0,802,803,5,32,0,0,803,
  	804,3,52,26,0,804,805,5,33,0,0,805,807,1,0,0,0,806,802,1,0,0,0,806,807,
  	1,0,0,0,807,809,1,0,0,0,808,754,1,0,0,0,808,757,1,0,0,0,808,760,1,0,0,
  	0,808,763,1,0,0,0,808,766,1,0,0,0,808,769,1,0,0,0,808,772,1,0,0,0,808,
  	775,1,0,0,0,808,778,1,0,0,0,808,781,1,0,0,0,808,784,1,0,0,0,808,790,1,
  	0,0,0,808,799,1,0,0,0,809,812,1,0,0,0,810,808,1,0,0,0,810,811,1,0,0,0,
  	811,55,1,0,0,0,812,810,1,0,0,0,813,818,3,52,26,0,814,815,5,38,0,0,815,
  	817,3,52,26,0,816,814,1,0,0,0,817,820,1,0,0,0,818,816,1,0,0,0,818,819,
  	1,0,0,0,819,57,1,0,0,0,820,818,1,0,0,0,119,61,70,77,79,82,86,90,93,97,
  	102,105,109,120,127,133,139,148,154,164,175,180,187,191,201,205,213,216,
  	223,228,233,239,244,248,252,254,258,265,269,272,275,278,284,287,290,299,
  	303,307,310,318,324,327,330,338,343,351,354,362,366,370,375,379,381,385,
  	387,395,401,405,411,424,435,439,443,455,462,477,484,487,490,493,501,506,
  	509,517,521,524,527,536,541,544,552,556,561,563,571,575,580,584,586,588,
  	592,596,602,610,613,629,645,657,663,675,686,694,705,747,752,797,806,808,
  	810,818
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
    setState(61);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 1035994110) != 0)) {
      setState(58);
      topLevelDecl();
      setState(63);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(64);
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
    setState(79);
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
      case CParser::UNION_KW:
      case CParser::ENUM_KW: {
        enterOuterAlt(_localctx, 1);
        setState(66);
        baseTypeSpec();
        setState(70);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::STAR) {
          setState(67);
          match(CParser::STAR);
          setState(72);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        break;
      }

      case CParser::VOID_KW: {
        enterOuterAlt(_localctx, 2);
        setState(73);
        match(CParser::VOID_KW);
        setState(75); 
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(74);
          match(CParser::STAR);
          setState(77); 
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
//----------------- UnionTypeContext ------------------------------------------------------------------

tree::TerminalNode* CParser::UnionTypeContext::UNION_KW() {
  return getToken(CParser::UNION_KW, 0);
}

tree::TerminalNode* CParser::UnionTypeContext::IDENT() {
  return getToken(CParser::IDENT, 0);
}

CParser::UnionTypeContext::UnionTypeContext(BaseTypeSpecContext *ctx) { copyFrom(ctx); }


std::any CParser::UnionTypeContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitUnionType(this);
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
    setState(120);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 12, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::CharTypeContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(82);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(81);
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
      setState(84);
      match(CParser::CHAR_KW);
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::ShortTypeContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(86);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(85);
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
      setState(88);
      match(CParser::SHORT_KW);
      setState(90);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(89);
        match(CParser::INT_KW);
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::IntTypeContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(93);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(92);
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
      setState(95);
      match(CParser::INT_KW);
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::LongLongTypeContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(97);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(96);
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
      setState(99);
      match(CParser::LONG_KW);
      setState(100);
      match(CParser::LONG_KW);
      setState(102);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(101);
        match(CParser::INT_KW);
      }
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::LongTypeContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(105);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::SIGNED_KW

      || _la == CParser::UNSIGNED_KW) {
        setState(104);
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
      setState(107);
      match(CParser::LONG_KW);
      setState(109);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::INT_KW) {
        setState(108);
        match(CParser::INT_KW);
      }
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::SignedOrUnsignedTypeContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(111);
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
      setState(112);
      match(CParser::FLOAT_KW);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<CParser::DoubleTypeContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(113);
      match(CParser::DOUBLE_KW);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<CParser::StructTypeContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(114);
      match(CParser::STRUCT_KW);
      setState(115);
      match(CParser::IDENT);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CParser::UnionTypeContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(116);
      match(CParser::UNION_KW);
      setState(117);
      match(CParser::IDENT);
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<CParser::EnumTypeContext>(_localctx);
      enterOuterAlt(_localctx, 11);
      setState(118);
      match(CParser::ENUM_KW);
      setState(119);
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

CParser::UnionDeclContext* CParser::TopLevelDeclContext::unionDecl() {
  return getRuleContext<CParser::UnionDeclContext>(0);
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
    setState(127);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 13, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(122);
      functionDecl();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(123);
      globalDecl();
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(124);
      structDecl();
      break;
    }

    case 4: {
      enterOuterAlt(_localctx, 4);
      setState(125);
      unionDecl();
      break;
    }

    case 5: {
      enterOuterAlt(_localctx, 5);
      setState(126);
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
    setState(129);
    match(CParser::STRUCT_KW);
    setState(130);
    match(CParser::IDENT);
    setState(133);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::AT) {
      setState(131);
      match(CParser::AT);
      setState(132);
      antlrcpp::downCast<StructDeclContext *>(_localctx)->packedTag = match(CParser::IDENT);
    }
    setState(135);
    match(CParser::LBRACE);
    setState(137); 
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(136);
      structMember();
      setState(139); 
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 939525118) != 0));
    setState(141);
    match(CParser::RBRACE);
    setState(142);
    match(CParser::SEMI);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- UnionDeclContext ------------------------------------------------------------------

CParser::UnionDeclContext::UnionDeclContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* CParser::UnionDeclContext::UNION_KW() {
  return getToken(CParser::UNION_KW, 0);
}

std::vector<tree::TerminalNode *> CParser::UnionDeclContext::IDENT() {
  return getTokens(CParser::IDENT);
}

tree::TerminalNode* CParser::UnionDeclContext::IDENT(size_t i) {
  return getToken(CParser::IDENT, i);
}

tree::TerminalNode* CParser::UnionDeclContext::LBRACE() {
  return getToken(CParser::LBRACE, 0);
}

tree::TerminalNode* CParser::UnionDeclContext::RBRACE() {
  return getToken(CParser::RBRACE, 0);
}

tree::TerminalNode* CParser::UnionDeclContext::SEMI() {
  return getToken(CParser::SEMI, 0);
}

tree::TerminalNode* CParser::UnionDeclContext::AT() {
  return getToken(CParser::AT, 0);
}

std::vector<CParser::StructMemberContext *> CParser::UnionDeclContext::structMember() {
  return getRuleContexts<CParser::StructMemberContext>();
}

CParser::StructMemberContext* CParser::UnionDeclContext::structMember(size_t i) {
  return getRuleContext<CParser::StructMemberContext>(i);
}


size_t CParser::UnionDeclContext::getRuleIndex() const {
  return CParser::RuleUnionDecl;
}


std::any CParser::UnionDeclContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<CParserVisitor*>(visitor))
    return parserVisitor->visitUnionDecl(this);
  else
    return visitor->visitChildren(this);
}

CParser::UnionDeclContext* CParser::unionDecl() {
  UnionDeclContext *_localctx = _tracker.createInstance<UnionDeclContext>(_ctx, getState());
  enterRule(_localctx, 10, CParser::RuleUnionDecl);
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
    setState(144);
    match(CParser::UNION_KW);
    setState(145);
    match(CParser::IDENT);
    setState(148);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::AT) {
      setState(146);
      match(CParser::AT);
      setState(147);
      antlrcpp::downCast<UnionDeclContext *>(_localctx)->packedTag = match(CParser::IDENT);
    }
    setState(150);
    match(CParser::LBRACE);
    setState(152); 
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(151);
      structMember();
      setState(154); 
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 939525118) != 0));
    setState(156);
    match(CParser::RBRACE);
    setState(157);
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
  enterRule(_localctx, 12, CParser::RuleStructMember);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(180);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 20, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(159);
      typeSpec();
      setState(160);
      match(CParser::IDENT);
      setState(164);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(161);
        match(CParser::LBRACK);
        setState(162);
        antlrcpp::downCast<StructMemberContext *>(_localctx)->size = match(CParser::NUMBER);
        setState(163);
        match(CParser::RBRACK);
      }
      setState(166);
      match(CParser::SEMI);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(168);
      returnTypeSpec();
      setState(169);
      match(CParser::LPAREN);
      setState(170);
      match(CParser::STAR);
      setState(171);
      match(CParser::IDENT);
      setState(172);
      match(CParser::RPAREN);
      setState(173);
      match(CParser::LPAREN);
      setState(175);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 939525118) != 0)) {
        setState(174);
        funcPtrParamTypeList();
      }
      setState(177);
      match(CParser::RPAREN);
      setState(178);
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
  enterRule(_localctx, 14, CParser::RuleFuncPtrParamTypeList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(191);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 22, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(182);
      typeSpec();
      setState(187);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(183);
        match(CParser::COMMA);
        setState(184);
        typeSpec();
        setState(189);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(190);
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
  enterRule(_localctx, 16, CParser::RuleEnumDecl);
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
    setState(193);
    match(CParser::ENUM_KW);
    setState(194);
    match(CParser::IDENT);
    setState(195);
    match(CParser::LBRACE);
    setState(196);
    enumMember();
    setState(201);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 23, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(197);
        match(CParser::COMMA);
        setState(198);
        enumMember(); 
      }
      setState(203);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 23, _ctx);
    }
    setState(205);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::COMMA) {
      setState(204);
      match(CParser::COMMA);
    }
    setState(207);
    match(CParser::RBRACE);
    setState(208);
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
  enterRule(_localctx, 18, CParser::RuleEnumMember);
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
    setState(210);
    match(CParser::IDENT);
    setState(216);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CParser::ASSIGN) {
      setState(211);
      match(CParser::ASSIGN);
      setState(213);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::MINUS) {
        setState(212);
        antlrcpp::downCast<EnumMemberContext *>(_localctx)->sign = match(CParser::MINUS);
      }
      setState(215);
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
  enterRule(_localctx, 20, CParser::RuleFunctionDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(254);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::EXTERN_KW: {
        _localctx = _tracker.createInstance<CParser::ExternFunctionDeclContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(218);
        match(CParser::EXTERN_KW);
        setState(219);
        returnTypeSpec();
        setState(220);
        match(CParser::IDENT);
        setState(221);
        match(CParser::LPAREN);
        setState(223);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 1056965630) != 0)) {
          setState(222);
          paramList();
        }
        setState(225);
        match(CParser::RPAREN);
        setState(228);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::AT) {
          setState(226);
          match(CParser::AT);
          setState(227);
          antlrcpp::downCast<ExternFunctionDeclContext *>(_localctx)->tag = match(CParser::IDENT);
        }
        setState(230);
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
      case CParser::UNION_KW:
      case CParser::ENUM_KW: {
        _localctx = _tracker.createInstance<CParser::LocalFunctionDeclContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(233);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::STATIC_KW) {
          setState(232);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->stat = match(CParser::STATIC_KW);
        }
        setState(235);
        returnTypeSpec();
        setState(236);
        match(CParser::IDENT);
        setState(237);
        match(CParser::LPAREN);
        setState(239);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 1056965630) != 0)) {
          setState(238);
          paramList();
        }
        setState(241);
        match(CParser::RPAREN);
        setState(244);
        _errHandler->sync(this);

        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 31, _ctx)) {
        case 1: {
          setState(242);
          match(CParser::AT);
          setState(243);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->tag = match(CParser::IDENT);
          break;
        }

        default:
          break;
        }
        setState(248);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::AT) {
          setState(246);
          match(CParser::AT);
          setState(247);
          antlrcpp::downCast<LocalFunctionDeclContext *>(_localctx)->addr = match(CParser::NUMBER);
        }
        setState(252);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::LBRACE: {
            setState(250);
            block();
            break;
          }

          case CParser::SEMI: {
            setState(251);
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
  enterRule(_localctx, 22, CParser::RuleReturnTypeSpec);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(258);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 35, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(256);
      typeSpec();
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(257);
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
  enterRule(_localctx, 24, CParser::RuleParamList);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(269);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 37, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(260);
      param();
      setState(265);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(261);
        match(CParser::COMMA);
        setState(262);
        param();
        setState(267);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(268);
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
  enterRule(_localctx, 26, CParser::RuleParam);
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
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 45, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(272);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(271);
        antlrcpp::downCast<ParamContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(275);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(274);
        antlrcpp::downCast<ParamContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(278);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(277);
        antlrcpp::downCast<ParamContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(280);
      typeSpec();
      setState(281);
      match(CParser::IDENT);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(284);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(283);
        antlrcpp::downCast<ParamContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(287);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(286);
        antlrcpp::downCast<ParamContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(290);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(289);
        antlrcpp::downCast<ParamContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(292);
      returnTypeSpec();
      setState(293);
      match(CParser::LPAREN);
      setState(294);
      match(CParser::STAR);
      setState(295);
      match(CParser::IDENT);
      setState(296);
      match(CParser::RPAREN);
      setState(297);
      match(CParser::LPAREN);
      setState(299);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 939525118) != 0)) {
        setState(298);
        funcPtrParamTypeList();
      }
      setState(301);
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
  enterRule(_localctx, 28, CParser::RuleGlobalDecl);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(343);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::EXTERN_KW: {
        _localctx = _tracker.createInstance<CParser::ExternDeclGroupContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(305);
        match(CParser::EXTERN_KW);
        setState(307);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::CONST_KW) {
          setState(306);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
        }
        setState(310);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::VOLATILE_KW) {
          setState(309);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
        }
        setState(312);
        typeSpec();
        setState(313);
        antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext = externDeclarator();
        antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext);
        setState(318);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::COMMA) {
          setState(314);
          match(CParser::COMMA);
          setState(315);
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext = externDeclarator();
          antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<ExternDeclGroupContext *>(_localctx)->externDeclaratorContext);
          setState(320);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(321);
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
      case CParser::UNION_KW:
      case CParser::ENUM_KW: {
        _localctx = _tracker.createInstance<CParser::GlobalDeclGroupContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(324);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::STATIC_KW) {
          setState(323);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->stat = match(CParser::STATIC_KW);
        }
        setState(327);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::CONST_KW) {
          setState(326);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
        }
        setState(330);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::VOLATILE_KW) {
          setState(329);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
        }
        setState(332);
        typeSpec();
        setState(333);
        antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext = globalDeclarator();
        antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext);
        setState(338);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CParser::COMMA) {
          setState(334);
          match(CParser::COMMA);
          setState(335);
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext = globalDeclarator();
          antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<GlobalDeclGroupContext *>(_localctx)->globalDeclaratorContext);
          setState(340);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(341);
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
  enterRule(_localctx, 30, CParser::RuleExternDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(354);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 55, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::ExternArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(345);
      match(CParser::IDENT);
      setState(349); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(346);
        match(CParser::LBRACK);
        setState(347);
        antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<ExternArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(348);
        match(CParser::RBRACK);
        setState(351); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::ExternScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(353);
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
  enterRule(_localctx, 32, CParser::RuleGlobalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(387);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 63, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::GlobalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(356);
      match(CParser::IDENT);
      setState(360); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(357);
        match(CParser::LBRACK);
        setState(358);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(359);
        match(CParser::RBRACK);
        setState(362); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(366);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(364);
        match(CParser::ASSIGN);
        setState(365);
        arrayInit();
      }
      setState(370);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::AT) {
        setState(368);
        match(CParser::AT);
        setState(369);
        antlrcpp::downCast<GlobalArrayDeclaratorContext *>(_localctx)->addr = match(CParser::NUMBER);
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::GlobalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(372);
      match(CParser::IDENT);
      setState(381);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(373);
        match(CParser::ASSIGN);
        setState(379);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER:
          case CParser::FLOAT_NUMBER: {
            setState(375);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(374);
              antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(377);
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
            setState(378);
            antlrcpp::downCast<GlobalScalarDeclaratorContext *>(_localctx)->identVal = match(CParser::IDENT);
            break;
          }

        default:
          throw NoViableAltException(this);
        }
      }
      setState(385);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::AT) {
        setState(383);
        match(CParser::AT);
        setState(384);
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
  enterRule(_localctx, 34, CParser::RuleArrayInit);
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
    setState(389);
    match(CParser::LBRACE);
    setState(390);
    antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext = arrayInitElem();
    antlrcpp::downCast<ArrayInitContext *>(_localctx)->elem.push_back(antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext);
    setState(395);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CParser::COMMA) {
      setState(391);
      match(CParser::COMMA);
      setState(392);
      antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext = arrayInitElem();
      antlrcpp::downCast<ArrayInitContext *>(_localctx)->elem.push_back(antlrcpp::downCast<ArrayInitContext *>(_localctx)->arrayInitElemContext);
      setState(397);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(398);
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
  enterRule(_localctx, 36, CParser::RuleArrayInitElem);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(405);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::MINUS:
      case CParser::NUMBER:
      case CParser::FLOAT_NUMBER: {
        _localctx = _tracker.createInstance<CParser::NumArrayElemContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(401);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CParser::MINUS) {
          setState(400);
          antlrcpp::downCast<NumArrayElemContext *>(_localctx)->sign = match(CParser::MINUS);
        }
        setState(403);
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
        setState(404);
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
  enterRule(_localctx, 38, CParser::RuleBlock);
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
    setState(407);
    match(CParser::LBRACE);
    setState(411);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 34241622372350) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 70)) & 18371) != 0)) {
      setState(408);
      statement();
      setState(413);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(414);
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
  enterRule(_localctx, 40, CParser::RuleStatement);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(484);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 75, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::BlockStmtContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(416);
      block();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::IfStmtContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(417);
      match(CParser::IF_KW);
      setState(418);
      match(CParser::LPAREN);
      setState(419);
      expr();
      setState(420);
      match(CParser::RPAREN);
      setState(421);
      antlrcpp::downCast<IfStmtContext *>(_localctx)->thenS = statement();
      setState(424);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 68, _ctx)) {
      case 1: {
        setState(422);
        match(CParser::ELSE_KW);
        setState(423);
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
      setState(426);
      match(CParser::WHILE_KW);
      setState(427);
      match(CParser::LPAREN);
      setState(428);
      expr();
      setState(429);
      match(CParser::RPAREN);
      setState(430);
      statement();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::ForStmtContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(432);
      match(CParser::FOR_KW);
      setState(433);
      match(CParser::LPAREN);
      setState(435);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34086999558142) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(434);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->init = simpleStmt();
      }
      setState(437);
      match(CParser::SEMI);
      setState(439);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34085934203904) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(438);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->cond = expr();
      }
      setState(441);
      match(CParser::SEMI);
      setState(443);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34086999558142) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(442);
        antlrcpp::downCast<ForStmtContext *>(_localctx)->post = simpleStmt();
      }
      setState(445);
      match(CParser::RPAREN);
      setState(446);
      statement();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::SwitchStmtContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(447);
      match(CParser::SWITCH_KW);
      setState(448);
      match(CParser::LPAREN);
      setState(449);
      expr();
      setState(450);
      match(CParser::RPAREN);
      setState(451);
      match(CParser::LBRACE);
      setState(455);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::CASE_KW

      || _la == CParser::DEFAULT_KW) {
        setState(452);
        switchCase();
        setState(457);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      setState(458);
      match(CParser::RBRACE);
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::ReturnStmtContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(460);
      match(CParser::RETURN_KW);
      setState(462);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34085934203904) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(461);
        expr();
      }
      setState(464);
      match(CParser::SEMI);
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<CParser::BreakStmtContext>(_localctx);
      enterOuterAlt(_localctx, 7);
      setState(465);
      match(CParser::BREAK_KW);
      setState(466);
      match(CParser::SEMI);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<CParser::ContinueStmtContext>(_localctx);
      enterOuterAlt(_localctx, 8);
      setState(467);
      match(CParser::CONTINUE_KW);
      setState(468);
      match(CParser::SEMI);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<CParser::GotoStmtContext>(_localctx);
      enterOuterAlt(_localctx, 9);
      setState(469);
      match(CParser::GOTO_KW);
      setState(470);
      match(CParser::IDENT);
      setState(471);
      match(CParser::SEMI);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CParser::LabelStmtContext>(_localctx);
      enterOuterAlt(_localctx, 10);
      setState(472);
      match(CParser::IDENT);
      setState(473);
      match(CParser::COLON);
      setState(474);
      statement();
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<CParser::AsmStmtContext>(_localctx);
      enterOuterAlt(_localctx, 11);
      setState(475);
      match(CParser::ASM_BEGIN);
      setState(477);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASM_TEXT) {
        setState(476);
        antlrcpp::downCast<AsmStmtContext *>(_localctx)->text = match(CParser::ASM_TEXT);
      }
      setState(479);
      match(CParser::ASM_END);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<CParser::SimpleStmtWrapperContext>(_localctx);
      enterOuterAlt(_localctx, 12);
      setState(480);
      simpleStmt();
      setState(481);
      match(CParser::SEMI);
      break;
    }

    case 13: {
      _localctx = _tracker.createInstance<CParser::EmptyStmtContext>(_localctx);
      enterOuterAlt(_localctx, 13);
      setState(483);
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
  enterRule(_localctx, 42, CParser::RuleSimpleStmt);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(544);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 88, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::LocalDeclGroupContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(487);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(486);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(490);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(489);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(493);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(492);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(495);
      typeSpec();
      setState(496);
      antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext = localDeclarator();
      antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext);
      setState(501);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(497);
        match(CParser::COMMA);
        setState(498);
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext = localDeclarator();
        antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<LocalDeclGroupContext *>(_localctx)->localDeclaratorContext);
        setState(503);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::StaticLocalDeclGroupContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(504);
      match(CParser::STATIC_KW);
      setState(506);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(505);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(509);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(508);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(511);
      typeSpec();
      setState(512);
      antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext = staticLocalDeclarator();
      antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext);
      setState(517);
      _errHandler->sync(this);
      _la = _input->LA(1);
      while (_la == CParser::COMMA) {
        setState(513);
        match(CParser::COMMA);
        setState(514);
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext = staticLocalDeclarator();
        antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->decl.push_back(antlrcpp::downCast<StaticLocalDeclGroupContext *>(_localctx)->staticLocalDeclaratorContext);
        setState(519);
        _errHandler->sync(this);
        _la = _input->LA(1);
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::FuncPtrLocalDeclStmtContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(521);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::REGISTER_KW) {
        setState(520);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->reg = match(CParser::REGISTER_KW);
      }
      setState(524);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::CONST_KW) {
        setState(523);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->cst = match(CParser::CONST_KW);
      }
      setState(527);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::VOLATILE_KW) {
        setState(526);
        antlrcpp::downCast<FuncPtrLocalDeclStmtContext *>(_localctx)->vol = match(CParser::VOLATILE_KW);
      }
      setState(529);
      returnTypeSpec();
      setState(530);
      match(CParser::LPAREN);
      setState(531);
      match(CParser::STAR);
      setState(532);
      match(CParser::IDENT);
      setState(533);
      match(CParser::RPAREN);
      setState(534);
      match(CParser::LPAREN);
      setState(536);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 939525118) != 0)) {
        setState(535);
        funcPtrParamTypeList();
      }
      setState(538);
      match(CParser::RPAREN);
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

    case 4: {
      _localctx = _tracker.createInstance<CParser::ExprStmtContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(543);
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
  enterRule(_localctx, 44, CParser::RuleLocalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(563);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 92, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::LocalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(546);
      match(CParser::IDENT);
      setState(550); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(547);
        match(CParser::LBRACK);
        setState(548);
        antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<LocalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(549);
        match(CParser::RBRACK);
        setState(552); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(556);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(554);
        match(CParser::ASSIGN);
        setState(555);
        arrayInit();
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::LocalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(558);
      match(CParser::IDENT);
      setState(561);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(559);
        match(CParser::ASSIGN);
        setState(560);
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
  enterRule(_localctx, 46, CParser::RuleStaticLocalDeclarator);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(588);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 98, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::StaticLocalArrayDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(565);
      match(CParser::IDENT);
      setState(569); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(566);
        match(CParser::LBRACK);
        setState(567);
        antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->numberToken = match(CParser::NUMBER);
        antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->dims.push_back(antlrcpp::downCast<StaticLocalArrayDeclaratorContext *>(_localctx)->numberToken);
        setState(568);
        match(CParser::RBRACK);
        setState(571); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(575);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(573);
        match(CParser::ASSIGN);
        setState(574);
        arrayInit();
      }
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::StaticLocalScalarDeclaratorContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(577);
      match(CParser::IDENT);
      setState(586);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::ASSIGN) {
        setState(578);
        match(CParser::ASSIGN);
        setState(584);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER: {
            setState(580);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(579);
              antlrcpp::downCast<StaticLocalScalarDeclaratorContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(582);
            antlrcpp::downCast<StaticLocalScalarDeclaratorContext *>(_localctx)->val = match(CParser::NUMBER);
            break;
          }

          case CParser::IDENT: {
            setState(583);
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
  enterRule(_localctx, 48, CParser::RuleSwitchCase);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(613);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CParser::CASE_KW: {
        _localctx = _tracker.createInstance<CParser::CaseLabelContext>(_localctx);
        enterOuterAlt(_localctx, 1);
        setState(590);
        match(CParser::CASE_KW);
        setState(596);
        _errHandler->sync(this);
        switch (_input->LA(1)) {
          case CParser::MINUS:
          case CParser::NUMBER: {
            setState(592);
            _errHandler->sync(this);

            _la = _input->LA(1);
            if (_la == CParser::MINUS) {
              setState(591);
              antlrcpp::downCast<CaseLabelContext *>(_localctx)->sign = match(CParser::MINUS);
            }
            setState(594);
            antlrcpp::downCast<CaseLabelContext *>(_localctx)->val = match(CParser::NUMBER);
            break;
          }

          case CParser::IDENT: {
            setState(595);
            antlrcpp::downCast<CaseLabelContext *>(_localctx)->identVal = match(CParser::IDENT);
            break;
          }

        default:
          throw NoViableAltException(this);
        }
        setState(598);
        match(CParser::COLON);
        setState(602);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 34241622372350) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
          ((1ULL << (_la - 70)) & 18371) != 0)) {
          setState(599);
          statement();
          setState(604);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        break;
      }

      case CParser::DEFAULT_KW: {
        _localctx = _tracker.createInstance<CParser::DefaultLabelContext>(_localctx);
        enterOuterAlt(_localctx, 2);
        setState(605);
        match(CParser::DEFAULT_KW);
        setState(606);
        match(CParser::COLON);
        setState(610);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while ((((_la & ~ 0x3fULL) == 0) &&
          ((1ULL << _la) & 34241622372350) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
          ((1ULL << (_la - 70)) & 18371) != 0)) {
          setState(607);
          statement();
          setState(612);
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
  enterRule(_localctx, 50, CParser::RuleAssignOp);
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
    setState(615);
    _la = _input->LA(1);
    if (!(((((_la - 39) & ~ 0x3fULL) == 0) &&
      ((1ULL << (_la - 39)) & 2145386497) != 0))) {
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
  enterRule(_localctx, 52, CParser::RuleExpr);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(663);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 107, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<CParser::AssignDerefExprContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(617);
      match(CParser::STAR);
      setState(618);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->ptr = condExpr(0);
      setState(619);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->op = assignOp();
      setState(620);
      antlrcpp::downCast<AssignDerefExprContext *>(_localctx)->val = expr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<CParser::AssignIndexExprContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(622);
      match(CParser::IDENT);
      setState(627); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(623);
        match(CParser::LBRACK);
        setState(624);
        antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->exprContext = expr();
        antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->exprContext);
        setState(625);
        match(CParser::RBRACK);
        setState(629); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(631);
      antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->op = assignOp();
      setState(632);
      antlrcpp::downCast<AssignIndexExprContext *>(_localctx)->val = expr();
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<CParser::AssignExprContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(634);
      match(CParser::IDENT);
      setState(635);
      antlrcpp::downCast<AssignExprContext *>(_localctx)->op = assignOp();
      setState(636);
      antlrcpp::downCast<AssignExprContext *>(_localctx)->val = expr();
      break;
    }

    case 4: {
      _localctx = _tracker.createInstance<CParser::AssignMemberExprContext>(_localctx);
      enterOuterAlt(_localctx, 4);
      setState(638);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->base = condExpr(0);
      setState(639);
      match(CParser::DOT);
      setState(640);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->name = match(CParser::IDENT);
      setState(645);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(641);
        match(CParser::LBRACK);
        setState(642);
        antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->idx = expr();
        setState(643);
        match(CParser::RBRACK);
      }
      setState(647);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->op = assignOp();
      setState(648);
      antlrcpp::downCast<AssignMemberExprContext *>(_localctx)->val = expr();
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CParser::AssignMemberPtrExprContext>(_localctx);
      enterOuterAlt(_localctx, 5);
      setState(650);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->base = condExpr(0);
      setState(651);
      match(CParser::ARROW);
      setState(652);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->name = match(CParser::IDENT);
      setState(657);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CParser::LBRACK) {
        setState(653);
        match(CParser::LBRACK);
        setState(654);
        antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->idx = expr();
        setState(655);
        match(CParser::RBRACK);
      }
      setState(659);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->op = assignOp();
      setState(660);
      antlrcpp::downCast<AssignMemberPtrExprContext *>(_localctx)->val = expr();
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<CParser::ExprCondContext>(_localctx);
      enterOuterAlt(_localctx, 6);
      setState(662);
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
  size_t startState = 54;
  enterRecursionRule(_localctx, 54, CParser::RuleCondExpr, precedence);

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
    setState(752);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 113, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<PostIncDecVarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;

      setState(666);
      match(CParser::IDENT);
      setState(667);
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
      setState(668);
      match(CParser::IDENT);
      setState(673); 
      _errHandler->sync(this);
      _la = _input->LA(1);
      do {
        setState(669);
        match(CParser::LBRACK);
        setState(670);
        antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->exprContext = expr();
        antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<PostIncDecIndexExprContext *>(_localctx)->exprContext);
        setState(671);
        match(CParser::RBRACK);
        setState(675); 
        _errHandler->sync(this);
        _la = _input->LA(1);
      } while (_la == CParser::LBRACK);
      setState(677);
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
      setState(679);
      match(CParser::STAR);
      setState(680);
      antlrcpp::downCast<PostIncDecDerefExprContext *>(_localctx)->ptr = condExpr(0);
      setState(681);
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
      setState(683);
      match(CParser::IDENT);
      setState(684);
      match(CParser::LPAREN);
      setState(686);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34085934203904) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(685);
        argList();
      }
      setState(688);
      match(CParser::RPAREN);
      break;
    }

    case 5: {
      _localctx = _tracker.createInstance<CallPtrExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(689);
      match(CParser::LPAREN);
      setState(690);
      expr();
      setState(691);
      match(CParser::RPAREN);
      setState(692);
      match(CParser::LPAREN);
      setState(694);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 34085934203904) != 0) || ((((_la - 70) & ~ 0x3fULL) == 0) &&
        ((1ULL << (_la - 70)) & 1987) != 0)) {
        setState(693);
        argList();
      }
      setState(696);
      match(CParser::RPAREN);
      break;
    }

    case 6: {
      _localctx = _tracker.createInstance<IndexExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(698);
      match(CParser::IDENT);
      setState(703); 
      _errHandler->sync(this);
      alt = 1;
      do {
        switch (alt) {
          case 1: {
                setState(699);
                match(CParser::LBRACK);
                setState(700);
                antlrcpp::downCast<IndexExprContext *>(_localctx)->exprContext = expr();
                antlrcpp::downCast<IndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<IndexExprContext *>(_localctx)->exprContext);
                setState(701);
                match(CParser::RBRACK);
                break;
              }

        default:
          throw NoViableAltException(this);
        }
        setState(705); 
        _errHandler->sync(this);
        alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 111, _ctx);
      } while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
      break;
    }

    case 7: {
      _localctx = _tracker.createInstance<VarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(707);
      match(CParser::IDENT);
      break;
    }

    case 8: {
      _localctx = _tracker.createInstance<NumExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(708);
      match(CParser::NUMBER);
      break;
    }

    case 9: {
      _localctx = _tracker.createInstance<FloatNumExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(709);
      match(CParser::FLOAT_NUMBER);
      break;
    }

    case 10: {
      _localctx = _tracker.createInstance<CharExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(710);
      match(CParser::CHARLIT);
      break;
    }

    case 11: {
      _localctx = _tracker.createInstance<StringLitExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(711);
      match(CParser::STRINGLIT);
      break;
    }

    case 12: {
      _localctx = _tracker.createInstance<ParenExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(712);
      match(CParser::LPAREN);
      setState(713);
      expr();
      setState(714);
      match(CParser::RPAREN);
      break;
    }

    case 13: {
      _localctx = _tracker.createInstance<CastExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(716);
      match(CParser::LPAREN);
      setState(717);
      typeSpec();
      setState(718);
      match(CParser::RPAREN);
      setState(719);
      condExpr(22);
      break;
    }

    case 14: {
      _localctx = _tracker.createInstance<SizeofTypeExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(721);
      match(CParser::SIZEOF_KW);
      setState(722);
      match(CParser::LPAREN);
      setState(723);
      typeSpec();
      setState(724);
      match(CParser::RPAREN);
      break;
    }

    case 15: {
      _localctx = _tracker.createInstance<SizeofExprExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(726);
      match(CParser::SIZEOF_KW);
      setState(727);
      match(CParser::LPAREN);
      setState(728);
      expr();
      setState(729);
      match(CParser::RPAREN);
      break;
    }

    case 16: {
      _localctx = _tracker.createInstance<DerefExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(731);
      match(CParser::STAR);
      setState(732);
      condExpr(19);
      break;
    }

    case 17: {
      _localctx = _tracker.createInstance<AddrOfExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(733);
      match(CParser::AMP);
      setState(734);
      condExpr(18);
      break;
    }

    case 18: {
      _localctx = _tracker.createInstance<UnaryExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(735);
      antlrcpp::downCast<UnaryExprContext *>(_localctx)->op = _input->LT(1);
      _la = _input->LA(1);
      if (!((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 30786325577728) != 0))) {
        antlrcpp::downCast<UnaryExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(736);
      condExpr(15);
      break;
    }

    case 19: {
      _localctx = _tracker.createInstance<PreIncDecVarExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(737);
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
      setState(738);
      match(CParser::IDENT);
      break;
    }

    case 20: {
      _localctx = _tracker.createInstance<PreIncDecIndexExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(739);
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
      setState(740);
      match(CParser::IDENT);
      setState(745); 
      _errHandler->sync(this);
      alt = 1;
      do {
        switch (alt) {
          case 1: {
                setState(741);
                match(CParser::LBRACK);
                setState(742);
                antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->exprContext = expr();
                antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->idx.push_back(antlrcpp::downCast<PreIncDecIndexExprContext *>(_localctx)->exprContext);
                setState(743);
                match(CParser::RBRACK);
                break;
              }

        default:
          throw NoViableAltException(this);
        }
        setState(747); 
        _errHandler->sync(this);
        alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 112, _ctx);
      } while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER);
      break;
    }

    case 21: {
      _localctx = _tracker.createInstance<PreIncDecDerefExprContext>(_localctx);
      _ctx = _localctx;
      previousContext = _localctx;
      setState(749);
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
      setState(750);
      match(CParser::STAR);
      setState(751);
      antlrcpp::downCast<PreIncDecDerefExprContext *>(_localctx)->ptr = condExpr(12);
      break;
    }

    default:
      break;
    }
    _ctx->stop = _input->LT(-1);
    setState(810);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 117, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty())
          triggerExitRuleEvent();
        previousContext = _localctx;
        setState(808);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 116, _ctx)) {
        case 1: {
          auto newContext = _tracker.createInstance<MulExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(754);

          if (!(precpred(_ctx, 11))) throw FailedPredicateException(this, "precpred(_ctx, 11)");
          setState(755);
          antlrcpp::downCast<MulExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 106652627894272) != 0))) {
            antlrcpp::downCast<MulExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(756);
          condExpr(12);
          break;
        }

        case 2: {
          auto newContext = _tracker.createInstance<AddExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(757);

          if (!(precpred(_ctx, 10))) throw FailedPredicateException(this, "precpred(_ctx, 10)");
          setState(758);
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
          setState(759);
          condExpr(11);
          break;
        }

        case 3: {
          auto newContext = _tracker.createInstance<ShiftExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(760);

          if (!(precpred(_ctx, 9))) throw FailedPredicateException(this, "precpred(_ctx, 9)");
          setState(761);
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
          setState(762);
          condExpr(10);
          break;
        }

        case 4: {
          auto newContext = _tracker.createInstance<RelExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(763);

          if (!(precpred(_ctx, 8))) throw FailedPredicateException(this, "precpred(_ctx, 8)");
          setState(764);
          antlrcpp::downCast<RelExprContext *>(_localctx)->op = _input->LT(1);
          _la = _input->LA(1);
          if (!((((_la & ~ 0x3fULL) == 0) &&
            ((1ULL << _la) & 16888498602639360) != 0))) {
            antlrcpp::downCast<RelExprContext *>(_localctx)->op = _errHandler->recoverInline(this);
          }
          else {
            _errHandler->reportMatch(this);
            consume();
          }
          setState(765);
          condExpr(9);
          break;
        }

        case 5: {
          auto newContext = _tracker.createInstance<EqExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(766);

          if (!(precpred(_ctx, 7))) throw FailedPredicateException(this, "precpred(_ctx, 7)");
          setState(767);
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
          setState(768);
          condExpr(8);
          break;
        }

        case 6: {
          auto newContext = _tracker.createInstance<BitAndExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(769);

          if (!(precpred(_ctx, 6))) throw FailedPredicateException(this, "precpred(_ctx, 6)");
          setState(770);
          match(CParser::AMP);
          setState(771);
          condExpr(7);
          break;
        }

        case 7: {
          auto newContext = _tracker.createInstance<BitXorExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(772);

          if (!(precpred(_ctx, 5))) throw FailedPredicateException(this, "precpred(_ctx, 5)");
          setState(773);
          match(CParser::CARET);
          setState(774);
          condExpr(6);
          break;
        }

        case 8: {
          auto newContext = _tracker.createInstance<BitOrExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(775);

          if (!(precpred(_ctx, 4))) throw FailedPredicateException(this, "precpred(_ctx, 4)");
          setState(776);
          match(CParser::PIPE);
          setState(777);
          condExpr(5);
          break;
        }

        case 9: {
          auto newContext = _tracker.createInstance<AndExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(778);

          if (!(precpred(_ctx, 3))) throw FailedPredicateException(this, "precpred(_ctx, 3)");
          setState(779);
          match(CParser::ANDAND);
          setState(780);
          condExpr(4);
          break;
        }

        case 10: {
          auto newContext = _tracker.createInstance<OrExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(781);

          if (!(precpred(_ctx, 2))) throw FailedPredicateException(this, "precpred(_ctx, 2)");
          setState(782);
          match(CParser::OROR);
          setState(783);
          condExpr(3);
          break;
        }

        case 11: {
          auto newContext = _tracker.createInstance<TernaryExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          newContext->cond = previousContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(784);

          if (!(precpred(_ctx, 1))) throw FailedPredicateException(this, "precpred(_ctx, 1)");
          setState(785);
          match(CParser::QUESTION);
          setState(786);
          antlrcpp::downCast<TernaryExprContext *>(_localctx)->then = expr();
          setState(787);
          match(CParser::COLON);
          setState(788);
          antlrcpp::downCast<TernaryExprContext *>(_localctx)->els = condExpr(1);
          break;
        }

        case 12: {
          auto newContext = _tracker.createInstance<MemberAccessExprContext>(_tracker.createInstance<CondExprContext>(parentContext, parentState));
          _localctx = newContext;
          newContext->base = previousContext;
          pushNewRecursionContext(newContext, startState, RuleCondExpr);
          setState(790);

          if (!(precpred(_ctx, 17))) throw FailedPredicateException(this, "precpred(_ctx, 17)");
          setState(791);
          match(CParser::DOT);
          setState(792);
          antlrcpp::downCast<MemberAccessExprContext *>(_localctx)->name = match(CParser::IDENT);
          setState(797);
          _errHandler->sync(this);

          switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 114, _ctx)) {
          case 1: {
            setState(793);
            match(CParser::LBRACK);
            setState(794);
            antlrcpp::downCast<MemberAccessExprContext *>(_localctx)->idx = expr();
            setState(795);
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
          setState(799);

          if (!(precpred(_ctx, 16))) throw FailedPredicateException(this, "precpred(_ctx, 16)");
          setState(800);
          match(CParser::ARROW);
          setState(801);
          antlrcpp::downCast<MemberAccessPtrExprContext *>(_localctx)->name = match(CParser::IDENT);
          setState(806);
          _errHandler->sync(this);

          switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 115, _ctx)) {
          case 1: {
            setState(802);
            match(CParser::LBRACK);
            setState(803);
            antlrcpp::downCast<MemberAccessPtrExprContext *>(_localctx)->idx = expr();
            setState(804);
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
      setState(812);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 117, _ctx);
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
  enterRule(_localctx, 56, CParser::RuleArgList);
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
    setState(813);
    expr();
    setState(818);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CParser::COMMA) {
      setState(814);
      match(CParser::COMMA);
      setState(815);
      expr();
      setState(820);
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
    case 27: return condExprSempred(antlrcpp::downCast<CondExprContext *>(context), predicateIndex);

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
