
// Generated from /Users/tom/projects/rcc/grammar/rccasm/RccAsm.g4 by ANTLR 4.13.2


#include "RccAsmVisitor.h"

#include "RccAsmParser.h"


using namespace antlrcpp;

using namespace antlr4;

namespace {

struct RccAsmParserStaticData final {
  RccAsmParserStaticData(std::vector<std::string> ruleNames,
                        std::vector<std::string> literalNames,
                        std::vector<std::string> symbolicNames)
      : ruleNames(std::move(ruleNames)), literalNames(std::move(literalNames)),
        symbolicNames(std::move(symbolicNames)),
        vocabulary(this->literalNames, this->symbolicNames) {}

  RccAsmParserStaticData(const RccAsmParserStaticData&) = delete;
  RccAsmParserStaticData(RccAsmParserStaticData&&) = delete;
  RccAsmParserStaticData& operator=(const RccAsmParserStaticData&) = delete;
  RccAsmParserStaticData& operator=(RccAsmParserStaticData&&) = delete;

  std::vector<antlr4::dfa::DFA> decisionToDFA;
  antlr4::atn::PredictionContextCache sharedContextCache;
  const std::vector<std::string> ruleNames;
  const std::vector<std::string> literalNames;
  const std::vector<std::string> symbolicNames;
  const antlr4::dfa::Vocabulary vocabulary;
  antlr4::atn::SerializedATNView serializedATN;
  std::unique_ptr<antlr4::atn::ATN> atn;
};

::antlr4::internal::OnceFlag rccasmParserOnceFlag;
#if ANTLR4_USE_THREAD_LOCAL_CACHE
static thread_local
#endif
std::unique_ptr<RccAsmParserStaticData> rccasmParserStaticData = nullptr;

void rccasmParserInitialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  if (rccasmParserStaticData != nullptr) {
    return;
  }
#else
  assert(rccasmParserStaticData == nullptr);
#endif
  auto staticData = std::make_unique<RccAsmParserStaticData>(
    std::vector<std::string>{
      "program", "line", "predicate", "label", "statement", "operand", "farAddr", 
      "memRef", "memModifier", "memIncDec", "expr", "syllable", "sign", 
      "atom"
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
  	4,1,18,185,2,0,7,0,2,1,7,1,2,2,7,2,2,3,7,3,2,4,7,4,2,5,7,5,2,6,7,6,2,
  	7,7,7,2,8,7,8,2,9,7,9,2,10,7,10,2,11,7,11,2,12,7,12,2,13,7,13,1,0,5,0,
  	30,8,0,10,0,12,0,33,9,0,1,0,1,0,1,1,5,1,38,8,1,10,1,12,1,41,9,1,1,1,3,
  	1,44,8,1,1,1,3,1,47,8,1,1,1,3,1,50,8,1,1,1,1,1,1,2,1,2,3,2,56,8,2,1,2,
  	1,2,1,2,1,3,1,3,1,3,1,4,1,4,1,4,1,4,1,4,1,4,1,4,1,4,1,4,1,4,1,4,5,4,75,
  	8,4,10,4,12,4,78,9,4,3,4,80,8,4,1,4,1,4,3,4,84,8,4,1,4,1,4,1,4,5,4,89,
  	8,4,10,4,12,4,92,9,4,3,4,94,8,4,3,4,96,8,4,1,5,3,5,99,8,5,1,5,1,5,3,5,
  	103,8,5,1,5,1,5,1,5,3,5,108,8,5,1,5,1,5,1,5,1,5,3,5,114,8,5,1,5,1,5,3,
  	5,118,8,5,1,5,1,5,1,5,1,5,1,5,3,5,125,8,5,1,6,1,6,1,6,1,6,1,7,1,7,3,7,
  	133,8,7,1,7,1,7,3,7,137,8,7,1,7,1,7,1,7,1,7,1,7,1,7,1,7,1,7,3,7,147,8,
  	7,1,8,1,8,1,8,1,8,1,8,1,8,3,8,155,8,8,1,9,1,9,1,9,1,9,3,9,161,8,9,1,10,
  	1,10,5,10,165,8,10,10,10,12,10,168,9,10,1,11,3,11,171,8,11,1,11,1,11,
  	1,12,1,12,1,13,1,13,1,13,1,13,1,13,1,13,3,13,183,8,13,1,13,0,0,14,0,2,
  	4,6,8,10,12,14,16,18,20,22,24,26,0,2,1,0,2,3,1,0,7,8,204,0,31,1,0,0,0,
  	2,39,1,0,0,0,4,53,1,0,0,0,6,60,1,0,0,0,8,95,1,0,0,0,10,124,1,0,0,0,12,
  	126,1,0,0,0,14,130,1,0,0,0,16,154,1,0,0,0,18,160,1,0,0,0,20,162,1,0,0,
  	0,22,170,1,0,0,0,24,174,1,0,0,0,26,182,1,0,0,0,28,30,3,2,1,0,29,28,1,
  	0,0,0,30,33,1,0,0,0,31,29,1,0,0,0,31,32,1,0,0,0,32,34,1,0,0,0,33,31,1,
  	0,0,0,34,35,5,0,0,1,35,1,1,0,0,0,36,38,3,6,3,0,37,36,1,0,0,0,38,41,1,
  	0,0,0,39,37,1,0,0,0,39,40,1,0,0,0,40,43,1,0,0,0,41,39,1,0,0,0,42,44,5,
  	15,0,0,43,42,1,0,0,0,43,44,1,0,0,0,44,46,1,0,0,0,45,47,3,4,2,0,46,45,
  	1,0,0,0,46,47,1,0,0,0,47,49,1,0,0,0,48,50,3,8,4,0,49,48,1,0,0,0,49,50,
  	1,0,0,0,50,51,1,0,0,0,51,52,5,17,0,0,52,3,1,0,0,0,53,55,5,9,0,0,54,56,
  	5,14,0,0,55,54,1,0,0,0,55,56,1,0,0,0,56,57,1,0,0,0,57,58,5,2,0,0,58,59,
  	5,10,0,0,59,5,1,0,0,0,60,61,5,2,0,0,61,62,5,4,0,0,62,7,1,0,0,0,63,64,
  	5,2,0,0,64,65,5,5,0,0,65,96,3,20,10,0,66,67,5,1,0,0,67,68,5,11,0,0,68,
  	69,3,20,10,0,69,70,5,12,0,0,70,79,7,0,0,0,71,76,3,10,5,0,72,73,5,6,0,
  	0,73,75,3,10,5,0,74,72,1,0,0,0,75,78,1,0,0,0,76,74,1,0,0,0,76,77,1,0,
  	0,0,77,80,1,0,0,0,78,76,1,0,0,0,79,71,1,0,0,0,79,80,1,0,0,0,80,96,1,0,
  	0,0,81,93,7,0,0,0,82,84,5,6,0,0,83,82,1,0,0,0,83,84,1,0,0,0,84,85,1,0,
  	0,0,85,90,3,10,5,0,86,87,5,6,0,0,87,89,3,10,5,0,88,86,1,0,0,0,89,92,1,
  	0,0,0,90,88,1,0,0,0,90,91,1,0,0,0,91,94,1,0,0,0,92,90,1,0,0,0,93,83,1,
  	0,0,0,93,94,1,0,0,0,94,96,1,0,0,0,95,63,1,0,0,0,95,66,1,0,0,0,95,81,1,
  	0,0,0,96,9,1,0,0,0,97,99,5,2,0,0,98,97,1,0,0,0,98,99,1,0,0,0,99,102,1,
  	0,0,0,100,101,5,2,0,0,101,103,5,4,0,0,102,100,1,0,0,0,102,103,1,0,0,0,
  	103,104,1,0,0,0,104,107,5,9,0,0,105,106,5,2,0,0,106,108,5,4,0,0,107,105,
  	1,0,0,0,107,108,1,0,0,0,108,109,1,0,0,0,109,110,3,20,10,0,110,111,5,10,
  	0,0,111,125,1,0,0,0,112,114,5,2,0,0,113,112,1,0,0,0,113,114,1,0,0,0,114,
  	115,1,0,0,0,115,125,3,14,7,0,116,118,5,2,0,0,117,116,1,0,0,0,117,118,
  	1,0,0,0,118,119,1,0,0,0,119,120,5,2,0,0,120,121,5,4,0,0,121,125,5,2,0,
  	0,122,125,3,12,6,0,123,125,3,20,10,0,124,98,1,0,0,0,124,113,1,0,0,0,124,
  	117,1,0,0,0,124,122,1,0,0,0,124,123,1,0,0,0,125,11,1,0,0,0,126,127,3,
  	20,10,0,127,128,5,4,0,0,128,129,3,20,10,0,129,13,1,0,0,0,130,132,5,13,
  	0,0,131,133,3,16,8,0,132,131,1,0,0,0,132,133,1,0,0,0,133,134,1,0,0,0,
  	134,136,5,2,0,0,135,137,3,18,9,0,136,135,1,0,0,0,136,137,1,0,0,0,137,
  	146,1,0,0,0,138,139,5,9,0,0,139,140,3,20,10,0,140,141,5,10,0,0,141,147,
  	1,0,0,0,142,143,5,11,0,0,143,144,3,20,10,0,144,145,5,12,0,0,145,147,1,
  	0,0,0,146,138,1,0,0,0,146,142,1,0,0,0,146,147,1,0,0,0,147,15,1,0,0,0,
  	148,149,5,7,0,0,149,155,5,7,0,0,150,151,5,8,0,0,151,155,5,8,0,0,152,155,
  	5,7,0,0,153,155,5,8,0,0,154,148,1,0,0,0,154,150,1,0,0,0,154,152,1,0,0,
  	0,154,153,1,0,0,0,155,17,1,0,0,0,156,157,5,7,0,0,157,161,5,7,0,0,158,
  	159,5,8,0,0,159,161,5,8,0,0,160,156,1,0,0,0,160,158,1,0,0,0,161,19,1,
  	0,0,0,162,166,3,22,11,0,163,165,3,22,11,0,164,163,1,0,0,0,165,168,1,0,
  	0,0,166,164,1,0,0,0,166,167,1,0,0,0,167,21,1,0,0,0,168,166,1,0,0,0,169,
  	171,3,24,12,0,170,169,1,0,0,0,170,171,1,0,0,0,171,172,1,0,0,0,172,173,
  	3,26,13,0,173,23,1,0,0,0,174,175,7,1,0,0,175,25,1,0,0,0,176,183,5,2,0,
  	0,177,183,5,3,0,0,178,179,5,11,0,0,179,180,3,20,10,0,180,181,5,12,0,0,
  	181,183,1,0,0,0,182,176,1,0,0,0,182,177,1,0,0,0,182,178,1,0,0,0,183,27,
  	1,0,0,0,26,31,39,43,46,49,55,76,79,83,90,93,95,98,102,107,113,117,124,
  	132,136,146,154,160,166,170,182
  };
  staticData->serializedATN = antlr4::atn::SerializedATNView(serializedATNSegment, sizeof(serializedATNSegment) / sizeof(serializedATNSegment[0]));

  antlr4::atn::ATNDeserializer deserializer;
  staticData->atn = deserializer.deserialize(staticData->serializedATN);

  const size_t count = staticData->atn->getNumberOfDecisions();
  staticData->decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) { 
    staticData->decisionToDFA.emplace_back(staticData->atn->getDecisionState(i), i);
  }
  rccasmParserStaticData = std::move(staticData);
}

}

RccAsmParser::RccAsmParser(TokenStream *input) : RccAsmParser(input, antlr4::atn::ParserATNSimulatorOptions()) {}

RccAsmParser::RccAsmParser(TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options) : Parser(input) {
  RccAsmParser::initialize();
  _interpreter = new atn::ParserATNSimulator(this, *rccasmParserStaticData->atn, rccasmParserStaticData->decisionToDFA, rccasmParserStaticData->sharedContextCache, options);
}

RccAsmParser::~RccAsmParser() {
  delete _interpreter;
}

const atn::ATN& RccAsmParser::getATN() const {
  return *rccasmParserStaticData->atn;
}

std::string RccAsmParser::getGrammarFileName() const {
  return "RccAsm.g4";
}

const std::vector<std::string>& RccAsmParser::getRuleNames() const {
  return rccasmParserStaticData->ruleNames;
}

const dfa::Vocabulary& RccAsmParser::getVocabulary() const {
  return rccasmParserStaticData->vocabulary;
}

antlr4::atn::SerializedATNView RccAsmParser::getSerializedATN() const {
  return rccasmParserStaticData->serializedATN;
}


//----------------- ProgramContext ------------------------------------------------------------------

RccAsmParser::ProgramContext::ProgramContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::ProgramContext::EOF() {
  return getToken(RccAsmParser::EOF, 0);
}

std::vector<RccAsmParser::LineContext *> RccAsmParser::ProgramContext::line() {
  return getRuleContexts<RccAsmParser::LineContext>();
}

RccAsmParser::LineContext* RccAsmParser::ProgramContext::line(size_t i) {
  return getRuleContext<RccAsmParser::LineContext>(i);
}


size_t RccAsmParser::ProgramContext::getRuleIndex() const {
  return RccAsmParser::RuleProgram;
}


std::any RccAsmParser::ProgramContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitProgram(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::ProgramContext* RccAsmParser::program() {
  ProgramContext *_localctx = _tracker.createInstance<ProgramContext>(_ctx, getState());
  enterRule(_localctx, 0, RccAsmParser::RuleProgram);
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
    setState(31);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 164366) != 0)) {
      setState(28);
      line();
      setState(33);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(34);
    match(RccAsmParser::EOF);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- LineContext ------------------------------------------------------------------

RccAsmParser::LineContext::LineContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::LineContext::NEWLINE() {
  return getToken(RccAsmParser::NEWLINE, 0);
}

std::vector<RccAsmParser::LabelContext *> RccAsmParser::LineContext::label() {
  return getRuleContexts<RccAsmParser::LabelContext>();
}

RccAsmParser::LabelContext* RccAsmParser::LineContext::label(size_t i) {
  return getRuleContext<RccAsmParser::LabelContext>(i);
}

tree::TerminalNode* RccAsmParser::LineContext::PARALLEL() {
  return getToken(RccAsmParser::PARALLEL, 0);
}

RccAsmParser::PredicateContext* RccAsmParser::LineContext::predicate() {
  return getRuleContext<RccAsmParser::PredicateContext>(0);
}

RccAsmParser::StatementContext* RccAsmParser::LineContext::statement() {
  return getRuleContext<RccAsmParser::StatementContext>(0);
}


size_t RccAsmParser::LineContext::getRuleIndex() const {
  return RccAsmParser::RuleLine;
}


std::any RccAsmParser::LineContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitLine(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::LineContext* RccAsmParser::line() {
  LineContext *_localctx = _tracker.createInstance<LineContext>(_ctx, getState());
  enterRule(_localctx, 2, RccAsmParser::RuleLine);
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
    setState(39);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 1, _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        setState(36);
        label(); 
      }
      setState(41);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 1, _ctx);
    }
    setState(43);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::PARALLEL) {
      setState(42);
      match(RccAsmParser::PARALLEL);
    }
    setState(46);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::LBRACKET) {
      setState(45);
      predicate();
    }
    setState(49);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 14) != 0)) {
      setState(48);
      statement();
    }
    setState(51);
    match(RccAsmParser::NEWLINE);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- PredicateContext ------------------------------------------------------------------

RccAsmParser::PredicateContext::PredicateContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::PredicateContext::LBRACKET() {
  return getToken(RccAsmParser::LBRACKET, 0);
}

tree::TerminalNode* RccAsmParser::PredicateContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::PredicateContext::RBRACKET() {
  return getToken(RccAsmParser::RBRACKET, 0);
}

tree::TerminalNode* RccAsmParser::PredicateContext::BANG() {
  return getToken(RccAsmParser::BANG, 0);
}


size_t RccAsmParser::PredicateContext::getRuleIndex() const {
  return RccAsmParser::RulePredicate;
}


std::any RccAsmParser::PredicateContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitPredicate(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::PredicateContext* RccAsmParser::predicate() {
  PredicateContext *_localctx = _tracker.createInstance<PredicateContext>(_ctx, getState());
  enterRule(_localctx, 4, RccAsmParser::RulePredicate);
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
    setState(53);
    match(RccAsmParser::LBRACKET);
    setState(55);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::BANG) {
      setState(54);
      match(RccAsmParser::BANG);
    }
    setState(57);
    match(RccAsmParser::IDENT);
    setState(58);
    match(RccAsmParser::RBRACKET);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- LabelContext ------------------------------------------------------------------

RccAsmParser::LabelContext::LabelContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::LabelContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::LabelContext::COLON() {
  return getToken(RccAsmParser::COLON, 0);
}


size_t RccAsmParser::LabelContext::getRuleIndex() const {
  return RccAsmParser::RuleLabel;
}


std::any RccAsmParser::LabelContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitLabel(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::LabelContext* RccAsmParser::label() {
  LabelContext *_localctx = _tracker.createInstance<LabelContext>(_ctx, getState());
  enterRule(_localctx, 6, RccAsmParser::RuleLabel);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    enterOuterAlt(_localctx, 1);
    setState(60);
    match(RccAsmParser::IDENT);
    setState(61);
    match(RccAsmParser::COLON);
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StatementContext ------------------------------------------------------------------

RccAsmParser::StatementContext::StatementContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}


size_t RccAsmParser::StatementContext::getRuleIndex() const {
  return RccAsmParser::RuleStatement;
}

void RccAsmParser::StatementContext::copyFrom(StatementContext *ctx) {
  ParserRuleContext::copyFrom(ctx);
}

//----------------- TimesStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccAsmParser::TimesStmtContext::LPAREN() {
  return getToken(RccAsmParser::LPAREN, 0);
}

tree::TerminalNode* RccAsmParser::TimesStmtContext::RPAREN() {
  return getToken(RccAsmParser::RPAREN, 0);
}

RccAsmParser::ExprContext* RccAsmParser::TimesStmtContext::expr() {
  return getRuleContext<RccAsmParser::ExprContext>(0);
}

tree::TerminalNode* RccAsmParser::TimesStmtContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::TimesStmtContext::NUMBER() {
  return getToken(RccAsmParser::NUMBER, 0);
}

std::vector<RccAsmParser::OperandContext *> RccAsmParser::TimesStmtContext::operand() {
  return getRuleContexts<RccAsmParser::OperandContext>();
}

RccAsmParser::OperandContext* RccAsmParser::TimesStmtContext::operand(size_t i) {
  return getRuleContext<RccAsmParser::OperandContext>(i);
}

std::vector<tree::TerminalNode *> RccAsmParser::TimesStmtContext::COMMA() {
  return getTokens(RccAsmParser::COMMA);
}

tree::TerminalNode* RccAsmParser::TimesStmtContext::COMMA(size_t i) {
  return getToken(RccAsmParser::COMMA, i);
}

RccAsmParser::TimesStmtContext::TimesStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any RccAsmParser::TimesStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitTimesStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- AssignStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccAsmParser::AssignStmtContext::EQUALS() {
  return getToken(RccAsmParser::EQUALS, 0);
}

tree::TerminalNode* RccAsmParser::AssignStmtContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

RccAsmParser::ExprContext* RccAsmParser::AssignStmtContext::expr() {
  return getRuleContext<RccAsmParser::ExprContext>(0);
}

RccAsmParser::AssignStmtContext::AssignStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any RccAsmParser::AssignStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitAssignStmt(this);
  else
    return visitor->visitChildren(this);
}
//----------------- InstrStmtContext ------------------------------------------------------------------

tree::TerminalNode* RccAsmParser::InstrStmtContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::InstrStmtContext::NUMBER() {
  return getToken(RccAsmParser::NUMBER, 0);
}

std::vector<RccAsmParser::OperandContext *> RccAsmParser::InstrStmtContext::operand() {
  return getRuleContexts<RccAsmParser::OperandContext>();
}

RccAsmParser::OperandContext* RccAsmParser::InstrStmtContext::operand(size_t i) {
  return getRuleContext<RccAsmParser::OperandContext>(i);
}

std::vector<tree::TerminalNode *> RccAsmParser::InstrStmtContext::COMMA() {
  return getTokens(RccAsmParser::COMMA);
}

tree::TerminalNode* RccAsmParser::InstrStmtContext::COMMA(size_t i) {
  return getToken(RccAsmParser::COMMA, i);
}

RccAsmParser::InstrStmtContext::InstrStmtContext(StatementContext *ctx) { copyFrom(ctx); }


std::any RccAsmParser::InstrStmtContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitInstrStmt(this);
  else
    return visitor->visitChildren(this);
}
RccAsmParser::StatementContext* RccAsmParser::statement() {
  StatementContext *_localctx = _tracker.createInstance<StatementContext>(_ctx, getState());
  enterRule(_localctx, 8, RccAsmParser::RuleStatement);
  size_t _la = 0;

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(95);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 11, _ctx)) {
    case 1: {
      _localctx = _tracker.createInstance<RccAsmParser::AssignStmtContext>(_localctx);
      enterOuterAlt(_localctx, 1);
      setState(63);
      antlrcpp::downCast<AssignStmtContext *>(_localctx)->lhs = match(RccAsmParser::IDENT);
      setState(64);
      match(RccAsmParser::EQUALS);
      setState(65);
      antlrcpp::downCast<AssignStmtContext *>(_localctx)->rhs = expr();
      break;
    }

    case 2: {
      _localctx = _tracker.createInstance<RccAsmParser::TimesStmtContext>(_localctx);
      enterOuterAlt(_localctx, 2);
      setState(66);
      match(RccAsmParser::T__0);
      setState(67);
      match(RccAsmParser::LPAREN);
      setState(68);
      antlrcpp::downCast<TimesStmtContext *>(_localctx)->count = expr();
      setState(69);
      match(RccAsmParser::RPAREN);
      setState(70);
      antlrcpp::downCast<TimesStmtContext *>(_localctx)->mnemonic = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == RccAsmParser::IDENT

      || _la == RccAsmParser::NUMBER)) {
        antlrcpp::downCast<TimesStmtContext *>(_localctx)->mnemonic = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(79);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 11148) != 0)) {
        setState(71);
        operand();
        setState(76);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == RccAsmParser::COMMA) {
          setState(72);
          match(RccAsmParser::COMMA);
          setState(73);
          operand();
          setState(78);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
      }
      break;
    }

    case 3: {
      _localctx = _tracker.createInstance<RccAsmParser::InstrStmtContext>(_localctx);
      enterOuterAlt(_localctx, 3);
      setState(81);
      antlrcpp::downCast<InstrStmtContext *>(_localctx)->mnemonic = _input->LT(1);
      _la = _input->LA(1);
      if (!(_la == RccAsmParser::IDENT

      || _la == RccAsmParser::NUMBER)) {
        antlrcpp::downCast<InstrStmtContext *>(_localctx)->mnemonic = _errHandler->recoverInline(this);
      }
      else {
        _errHandler->reportMatch(this);
        consume();
      }
      setState(93);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if ((((_la & ~ 0x3fULL) == 0) &&
        ((1ULL << _la) & 11212) != 0)) {
        setState(83);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == RccAsmParser::COMMA) {
          setState(82);
          match(RccAsmParser::COMMA);
        }
        setState(85);
        operand();
        setState(90);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == RccAsmParser::COMMA) {
          setState(86);
          match(RccAsmParser::COMMA);
          setState(87);
          operand();
          setState(92);
          _errHandler->sync(this);
          _la = _input->LA(1);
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

//----------------- OperandContext ------------------------------------------------------------------

RccAsmParser::OperandContext::OperandContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::OperandContext::LBRACKET() {
  return getToken(RccAsmParser::LBRACKET, 0);
}

RccAsmParser::ExprContext* RccAsmParser::OperandContext::expr() {
  return getRuleContext<RccAsmParser::ExprContext>(0);
}

tree::TerminalNode* RccAsmParser::OperandContext::RBRACKET() {
  return getToken(RccAsmParser::RBRACKET, 0);
}

std::vector<tree::TerminalNode *> RccAsmParser::OperandContext::COLON() {
  return getTokens(RccAsmParser::COLON);
}

tree::TerminalNode* RccAsmParser::OperandContext::COLON(size_t i) {
  return getToken(RccAsmParser::COLON, i);
}

std::vector<tree::TerminalNode *> RccAsmParser::OperandContext::IDENT() {
  return getTokens(RccAsmParser::IDENT);
}

tree::TerminalNode* RccAsmParser::OperandContext::IDENT(size_t i) {
  return getToken(RccAsmParser::IDENT, i);
}

RccAsmParser::MemRefContext* RccAsmParser::OperandContext::memRef() {
  return getRuleContext<RccAsmParser::MemRefContext>(0);
}

RccAsmParser::FarAddrContext* RccAsmParser::OperandContext::farAddr() {
  return getRuleContext<RccAsmParser::FarAddrContext>(0);
}


size_t RccAsmParser::OperandContext::getRuleIndex() const {
  return RccAsmParser::RuleOperand;
}


std::any RccAsmParser::OperandContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitOperand(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::OperandContext* RccAsmParser::operand() {
  OperandContext *_localctx = _tracker.createInstance<OperandContext>(_ctx, getState());
  enterRule(_localctx, 10, RccAsmParser::RuleOperand);
  size_t _la = 0;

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
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 17, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(98);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 12, _ctx)) {
      case 1: {
        setState(97);
        antlrcpp::downCast<OperandContext *>(_localctx)->size = match(RccAsmParser::IDENT);
        break;
      }

      default:
        break;
      }
      setState(102);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccAsmParser::IDENT) {
        setState(100);
        antlrcpp::downCast<OperandContext *>(_localctx)->segOuter = match(RccAsmParser::IDENT);
        setState(101);
        match(RccAsmParser::COLON);
      }
      setState(104);
      match(RccAsmParser::LBRACKET);
      setState(107);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 14, _ctx)) {
      case 1: {
        setState(105);
        antlrcpp::downCast<OperandContext *>(_localctx)->segInner = match(RccAsmParser::IDENT);
        setState(106);
        match(RccAsmParser::COLON);
        break;
      }

      default:
        break;
      }
      setState(109);
      expr();
      setState(110);
      match(RccAsmParser::RBRACKET);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(113);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == RccAsmParser::IDENT) {
        setState(112);
        antlrcpp::downCast<OperandContext *>(_localctx)->size = match(RccAsmParser::IDENT);
      }
      setState(115);
      memRef();
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(117);
      _errHandler->sync(this);

      switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 16, _ctx)) {
      case 1: {
        setState(116);
        antlrcpp::downCast<OperandContext *>(_localctx)->size = match(RccAsmParser::IDENT);
        break;
      }

      default:
        break;
      }
      setState(119);
      antlrcpp::downCast<OperandContext *>(_localctx)->pairHi = match(RccAsmParser::IDENT);
      setState(120);
      match(RccAsmParser::COLON);
      setState(121);
      antlrcpp::downCast<OperandContext *>(_localctx)->pairLo = match(RccAsmParser::IDENT);
      break;
    }

    case 4: {
      enterOuterAlt(_localctx, 4);
      setState(122);
      farAddr();
      break;
    }

    case 5: {
      enterOuterAlt(_localctx, 5);
      setState(123);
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

//----------------- FarAddrContext ------------------------------------------------------------------

RccAsmParser::FarAddrContext::FarAddrContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::FarAddrContext::COLON() {
  return getToken(RccAsmParser::COLON, 0);
}

std::vector<RccAsmParser::ExprContext *> RccAsmParser::FarAddrContext::expr() {
  return getRuleContexts<RccAsmParser::ExprContext>();
}

RccAsmParser::ExprContext* RccAsmParser::FarAddrContext::expr(size_t i) {
  return getRuleContext<RccAsmParser::ExprContext>(i);
}


size_t RccAsmParser::FarAddrContext::getRuleIndex() const {
  return RccAsmParser::RuleFarAddr;
}


std::any RccAsmParser::FarAddrContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitFarAddr(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::FarAddrContext* RccAsmParser::farAddr() {
  FarAddrContext *_localctx = _tracker.createInstance<FarAddrContext>(_ctx, getState());
  enterRule(_localctx, 12, RccAsmParser::RuleFarAddr);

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
    antlrcpp::downCast<FarAddrContext *>(_localctx)->seg = expr();
    setState(127);
    match(RccAsmParser::COLON);
    setState(128);
    antlrcpp::downCast<FarAddrContext *>(_localctx)->off = expr();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- MemRefContext ------------------------------------------------------------------

RccAsmParser::MemRefContext::MemRefContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::MemRefContext::STAR() {
  return getToken(RccAsmParser::STAR, 0);
}

tree::TerminalNode* RccAsmParser::MemRefContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::MemRefContext::LBRACKET() {
  return getToken(RccAsmParser::LBRACKET, 0);
}

tree::TerminalNode* RccAsmParser::MemRefContext::RBRACKET() {
  return getToken(RccAsmParser::RBRACKET, 0);
}

tree::TerminalNode* RccAsmParser::MemRefContext::LPAREN() {
  return getToken(RccAsmParser::LPAREN, 0);
}

tree::TerminalNode* RccAsmParser::MemRefContext::RPAREN() {
  return getToken(RccAsmParser::RPAREN, 0);
}

RccAsmParser::MemModifierContext* RccAsmParser::MemRefContext::memModifier() {
  return getRuleContext<RccAsmParser::MemModifierContext>(0);
}

RccAsmParser::MemIncDecContext* RccAsmParser::MemRefContext::memIncDec() {
  return getRuleContext<RccAsmParser::MemIncDecContext>(0);
}

RccAsmParser::ExprContext* RccAsmParser::MemRefContext::expr() {
  return getRuleContext<RccAsmParser::ExprContext>(0);
}


size_t RccAsmParser::MemRefContext::getRuleIndex() const {
  return RccAsmParser::RuleMemRef;
}


std::any RccAsmParser::MemRefContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitMemRef(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::MemRefContext* RccAsmParser::memRef() {
  MemRefContext *_localctx = _tracker.createInstance<MemRefContext>(_ctx, getState());
  enterRule(_localctx, 14, RccAsmParser::RuleMemRef);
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
    setState(130);
    match(RccAsmParser::STAR);
    setState(132);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::PLUS

    || _la == RccAsmParser::MINUS) {
      setState(131);
      antlrcpp::downCast<MemRefContext *>(_localctx)->pre = memModifier();
    }
    setState(134);
    antlrcpp::downCast<MemRefContext *>(_localctx)->base = match(RccAsmParser::IDENT);
    setState(136);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::PLUS

    || _la == RccAsmParser::MINUS) {
      setState(135);
      antlrcpp::downCast<MemRefContext *>(_localctx)->post = memIncDec();
    }
    setState(146);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case RccAsmParser::LBRACKET: {
        setState(138);
        match(RccAsmParser::LBRACKET);
        setState(139);
        antlrcpp::downCast<MemRefContext *>(_localctx)->scaled = expr();
        setState(140);
        match(RccAsmParser::RBRACKET);
        break;
      }

      case RccAsmParser::LPAREN: {
        setState(142);
        match(RccAsmParser::LPAREN);
        setState(143);
        antlrcpp::downCast<MemRefContext *>(_localctx)->bytes = expr();
        setState(144);
        match(RccAsmParser::RPAREN);
        break;
      }

      case RccAsmParser::COMMA:
      case RccAsmParser::NEWLINE: {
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

//----------------- MemModifierContext ------------------------------------------------------------------

RccAsmParser::MemModifierContext::MemModifierContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<tree::TerminalNode *> RccAsmParser::MemModifierContext::PLUS() {
  return getTokens(RccAsmParser::PLUS);
}

tree::TerminalNode* RccAsmParser::MemModifierContext::PLUS(size_t i) {
  return getToken(RccAsmParser::PLUS, i);
}

std::vector<tree::TerminalNode *> RccAsmParser::MemModifierContext::MINUS() {
  return getTokens(RccAsmParser::MINUS);
}

tree::TerminalNode* RccAsmParser::MemModifierContext::MINUS(size_t i) {
  return getToken(RccAsmParser::MINUS, i);
}


size_t RccAsmParser::MemModifierContext::getRuleIndex() const {
  return RccAsmParser::RuleMemModifier;
}


std::any RccAsmParser::MemModifierContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitMemModifier(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::MemModifierContext* RccAsmParser::memModifier() {
  MemModifierContext *_localctx = _tracker.createInstance<MemModifierContext>(_ctx, getState());
  enterRule(_localctx, 16, RccAsmParser::RuleMemModifier);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(154);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21, _ctx)) {
    case 1: {
      enterOuterAlt(_localctx, 1);
      setState(148);
      match(RccAsmParser::PLUS);
      setState(149);
      match(RccAsmParser::PLUS);
      break;
    }

    case 2: {
      enterOuterAlt(_localctx, 2);
      setState(150);
      match(RccAsmParser::MINUS);
      setState(151);
      match(RccAsmParser::MINUS);
      break;
    }

    case 3: {
      enterOuterAlt(_localctx, 3);
      setState(152);
      match(RccAsmParser::PLUS);
      break;
    }

    case 4: {
      enterOuterAlt(_localctx, 4);
      setState(153);
      match(RccAsmParser::MINUS);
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

//----------------- MemIncDecContext ------------------------------------------------------------------

RccAsmParser::MemIncDecContext::MemIncDecContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<tree::TerminalNode *> RccAsmParser::MemIncDecContext::PLUS() {
  return getTokens(RccAsmParser::PLUS);
}

tree::TerminalNode* RccAsmParser::MemIncDecContext::PLUS(size_t i) {
  return getToken(RccAsmParser::PLUS, i);
}

std::vector<tree::TerminalNode *> RccAsmParser::MemIncDecContext::MINUS() {
  return getTokens(RccAsmParser::MINUS);
}

tree::TerminalNode* RccAsmParser::MemIncDecContext::MINUS(size_t i) {
  return getToken(RccAsmParser::MINUS, i);
}


size_t RccAsmParser::MemIncDecContext::getRuleIndex() const {
  return RccAsmParser::RuleMemIncDec;
}


std::any RccAsmParser::MemIncDecContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitMemIncDec(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::MemIncDecContext* RccAsmParser::memIncDec() {
  MemIncDecContext *_localctx = _tracker.createInstance<MemIncDecContext>(_ctx, getState());
  enterRule(_localctx, 18, RccAsmParser::RuleMemIncDec);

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
    switch (_input->LA(1)) {
      case RccAsmParser::PLUS: {
        enterOuterAlt(_localctx, 1);
        setState(156);
        match(RccAsmParser::PLUS);
        setState(157);
        match(RccAsmParser::PLUS);
        break;
      }

      case RccAsmParser::MINUS: {
        enterOuterAlt(_localctx, 2);
        setState(158);
        match(RccAsmParser::MINUS);
        setState(159);
        match(RccAsmParser::MINUS);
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

//----------------- ExprContext ------------------------------------------------------------------

RccAsmParser::ExprContext::ExprContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

std::vector<RccAsmParser::SyllableContext *> RccAsmParser::ExprContext::syllable() {
  return getRuleContexts<RccAsmParser::SyllableContext>();
}

RccAsmParser::SyllableContext* RccAsmParser::ExprContext::syllable(size_t i) {
  return getRuleContext<RccAsmParser::SyllableContext>(i);
}


size_t RccAsmParser::ExprContext::getRuleIndex() const {
  return RccAsmParser::RuleExpr;
}


std::any RccAsmParser::ExprContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitExpr(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::ExprContext* RccAsmParser::expr() {
  ExprContext *_localctx = _tracker.createInstance<ExprContext>(_ctx, getState());
  enterRule(_localctx, 20, RccAsmParser::RuleExpr);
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
    setState(162);
    syllable();
    setState(166);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~ 0x3fULL) == 0) &&
      ((1ULL << _la) & 2444) != 0)) {
      setState(163);
      syllable();
      setState(168);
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

//----------------- SyllableContext ------------------------------------------------------------------

RccAsmParser::SyllableContext::SyllableContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

RccAsmParser::AtomContext* RccAsmParser::SyllableContext::atom() {
  return getRuleContext<RccAsmParser::AtomContext>(0);
}

RccAsmParser::SignContext* RccAsmParser::SyllableContext::sign() {
  return getRuleContext<RccAsmParser::SignContext>(0);
}


size_t RccAsmParser::SyllableContext::getRuleIndex() const {
  return RccAsmParser::RuleSyllable;
}


std::any RccAsmParser::SyllableContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitSyllable(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::SyllableContext* RccAsmParser::syllable() {
  SyllableContext *_localctx = _tracker.createInstance<SyllableContext>(_ctx, getState());
  enterRule(_localctx, 22, RccAsmParser::RuleSyllable);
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
    setState(170);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == RccAsmParser::PLUS

    || _la == RccAsmParser::MINUS) {
      setState(169);
      sign();
    }
    setState(172);
    atom();
   
  }
  catch (RecognitionException &e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- SignContext ------------------------------------------------------------------

RccAsmParser::SignContext::SignContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::SignContext::PLUS() {
  return getToken(RccAsmParser::PLUS, 0);
}

tree::TerminalNode* RccAsmParser::SignContext::MINUS() {
  return getToken(RccAsmParser::MINUS, 0);
}


size_t RccAsmParser::SignContext::getRuleIndex() const {
  return RccAsmParser::RuleSign;
}


std::any RccAsmParser::SignContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitSign(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::SignContext* RccAsmParser::sign() {
  SignContext *_localctx = _tracker.createInstance<SignContext>(_ctx, getState());
  enterRule(_localctx, 24, RccAsmParser::RuleSign);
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
    _la = _input->LA(1);
    if (!(_la == RccAsmParser::PLUS

    || _la == RccAsmParser::MINUS)) {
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

//----------------- AtomContext ------------------------------------------------------------------

RccAsmParser::AtomContext::AtomContext(ParserRuleContext *parent, size_t invokingState)
  : ParserRuleContext(parent, invokingState) {
}

tree::TerminalNode* RccAsmParser::AtomContext::IDENT() {
  return getToken(RccAsmParser::IDENT, 0);
}

tree::TerminalNode* RccAsmParser::AtomContext::NUMBER() {
  return getToken(RccAsmParser::NUMBER, 0);
}

tree::TerminalNode* RccAsmParser::AtomContext::LPAREN() {
  return getToken(RccAsmParser::LPAREN, 0);
}

RccAsmParser::ExprContext* RccAsmParser::AtomContext::expr() {
  return getRuleContext<RccAsmParser::ExprContext>(0);
}

tree::TerminalNode* RccAsmParser::AtomContext::RPAREN() {
  return getToken(RccAsmParser::RPAREN, 0);
}


size_t RccAsmParser::AtomContext::getRuleIndex() const {
  return RccAsmParser::RuleAtom;
}


std::any RccAsmParser::AtomContext::accept(tree::ParseTreeVisitor *visitor) {
  if (auto parserVisitor = dynamic_cast<RccAsmVisitor*>(visitor))
    return parserVisitor->visitAtom(this);
  else
    return visitor->visitChildren(this);
}

RccAsmParser::AtomContext* RccAsmParser::atom() {
  AtomContext *_localctx = _tracker.createInstance<AtomContext>(_ctx, getState());
  enterRule(_localctx, 26, RccAsmParser::RuleAtom);

#if __cplusplus > 201703L
  auto onExit = finally([=, this] {
#else
  auto onExit = finally([=] {
#endif
    exitRule();
  });
  try {
    setState(182);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case RccAsmParser::IDENT: {
        enterOuterAlt(_localctx, 1);
        setState(176);
        match(RccAsmParser::IDENT);
        break;
      }

      case RccAsmParser::NUMBER: {
        enterOuterAlt(_localctx, 2);
        setState(177);
        match(RccAsmParser::NUMBER);
        break;
      }

      case RccAsmParser::LPAREN: {
        enterOuterAlt(_localctx, 3);
        setState(178);
        match(RccAsmParser::LPAREN);
        setState(179);
        expr();
        setState(180);
        match(RccAsmParser::RPAREN);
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

void RccAsmParser::initialize() {
#if ANTLR4_USE_THREAD_LOCAL_CACHE
  rccasmParserInitialize();
#else
  ::antlr4::internal::call_once(rccasmParserOnceFlag, rccasmParserInitialize);
#endif
}
