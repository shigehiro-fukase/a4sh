
// Generated from a4shParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  a4shParser : public antlr4::Parser {
public:
  enum {
    SHEBANG = 1, COMMENT = 2, BANG = 3, BREAK = 4, CASE = 5, CONTINUE = 6, 
    COPROC = 7, DO = 8, DONE = 9, ELIF = 10, ELSE = 11, ESAC = 12, FI = 13, 
    FOR = 14, FUNCTION = 15, IF = 16, IN = 17, SELECT = 18, THEN = 19, UNTIL = 20, 
    WHILE = 21, TIME = 22, PRINT = 23, AND_IF = 24, OR_IF = 25, PIPE_AMP = 26, 
    PIPE = 27, DLESS = 28, DGREAT = 29, GREATAND = 30, LESSAND = 31, CLOBBER = 32, 
    LESSGREAT = 33, GREAT = 34, LESS = 35, DLPAREN = 36, LPAREN = 37, RPAREN = 38, 
    LBRACE = 39, RBRACE = 40, LBRACK = 41, RBRACK = 42, NL = 43, WS = 44, 
    IO_NUMBER = 45, INTEGER = 46, ARITH_OPEN = 47, PARAM_OPEN = 48, CMD_OPEN = 49, 
    VAR_SPECIAL = 50, VAR_NAME = 51, BQUOTE_OPEN = 52, DQUOTE_OPEN = 53, 
    STRING_SQ = 54, PATH = 55, WILDCARD = 56, XWORD = 57, XSYM = 58, STDIONUM = 59, 
    INT = 60, ASSIGNMENT_PREFIX = 61, WORD = 62, IDENTIFIER = 63, LINE_CONT = 64, 
    ESC_SEQ = 65, NEQ = 66, SVPID = 67, SVPOS = 68, AEXP = 69, SVBGPID = 70, 
    SVNUM = 71, CSUB = 72, SVWILD = 73, SVOPT = 74, SVSTAT = 75, SVALL = 76, 
    SVARG = 77, PEXP = 78, AMOD = 79, DAMP = 80, AAND = 81, LAEVA = 82, 
    RAEVA = 83, EXP = 84, AMUL = 85, MUL = 86, INC = 87, AADD = 88, DEC = 89, 
    ASUB = 90, RARW = 91, ADIV = 92, UDEF = 93, ADEF = 94, DSEMIAMP = 95, 
    DSEMI = 96, SEMIAMP = 97, ALSH = 98, DLT = 99, IDUP = 100, LARW = 101, 
    LE = 102, LTGT = 103, DEQ = 104, ARSH = 105, DGT = 106, ODUP = 107, 
    GE = 108, GTVBAR = 109, ACOND = 110, LCEVA = 111, RCEVA = 112, AXOR = 113, 
    DVBAR = 114, VBARAMP = 115, AOR = 116, NUL = 117, SP = 118, FF = 119, 
    CRLF = 120, LF = 121, CR = 122, TAB = 123, VT = 124, EXCL = 125, DQ = 126, 
    SHARP = 127, DOL = 128, PERC = 129, AMP = 130, SQ = 131, LPAR = 132, 
    RPAR = 133, STAR = 134, PLUS = 135, COMMA = 136, MINUS = 137, SLASH = 138, 
    COLON = 139, SEMI = 140, LT = 141, EQ = 142, GT = 143, QUES = 144, AT = 145, 
    LBRC = 146, BSLASH = 147, RBRC = 148, CARET = 149, US = 150, GRV = 151, 
    LCBR = 152, VBAR = 153, RCBR = 154, TLD = 155, RESERVED_WORDS = 156, 
    RESERVED_SYMBOLS = 157, FLAG = 158, OTHER_CHAR = 159, UNKNOWN = 160, 
    DUMMY_TOKEN = 161, DQUOTE_CLOSE = 162, DQ_ESCAPED = 163, DQ_TEXT = 164, 
    PARAM_HASH = 165, PN_BANG = 166, PARAM_CLOSE = 167, PARAM_OP = 168, 
    PARAM_TEXT = 169, ARITH_CLOSE = 170, ARITH_LPAREN = 171, ARITH_RPAREN = 172, 
    ARITH_OP = 173, ARITH_NUM = 174, ARITH_IDENT = 175, ARITH_WS = 176, 
    BQUOTE_CLOSE = 177, BT_COMMENT = 178, HD_WS = 179, HD_DELIM = 180, HEREDOC_END = 181, 
    HEREDOC_LINE = 182
  };

  enum {
    RuleProg = 0, RuleCmdComplete = 1, RuleLine = 2, RuleKeyword = 3, RuleCmdSimple = 4, 
    RuleRedirect = 5, RuleInteger = 6, RuleOpRedirect = 7, RulePipeline = 8, 
    RulePipelinePrefix = 9, RuleListCompound = 10, RuleListAndOr = 11, RuleCommand = 12, 
    RuleWord = 13, RuleWordPart = 14, RuleExpandParam = 15, RuleParamItem = 16, 
    RuleCommandSubstitution = 17, RuleSubstCommand = 18, RuleExpandArith = 19, 
    RuleTokenArith = 20, RuleAssignment = 21, RuleItem = 22, RuleCsv = 23, 
    RuleArg = 24, RuleFlag = 25, RuleArgValue = 26, RuleArgument = 27, RuleElement = 28, 
    RuleExpr = 29, RuleArrayIntList = 30, RuleArrayStrList = 31, RuleArrayLiteral = 32, 
    RuleStringSq = 33, RuleStringDq = 34, RuleStringDqContent = 35, RuleVariableExpansion = 36, 
    RuleStrText = 37, RuleCmdCompound = 38, RuleClauseWhile = 39, RuleClauseUntil = 40, 
    RuleClauseIf = 41, RuleClauseFor = 42, RuleClauseCase = 43, RuleCaseItem = 44, 
    RuleSubshell = 45, RuleGroupBrace = 46, RuleCmdArith = 47, RuleDefFunction = 48, 
    RuleStmtLoopCtrl = 49, RuleStmtBreak = 50, RuleStmtPrint = 51, RuleSubShell = 52, 
    RuleBlank = 53, RuleEol = 54, RuleListNewline = 55, RuleSeparator = 56
  };

  explicit a4shParser(antlr4::TokenStream *input);

  a4shParser(antlr4::TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options);

  ~a4shParser() override;

  std::string getGrammarFileName() const override;

  const antlr4::atn::ATN& getATN() const override;

  const std::vector<std::string>& getRuleNames() const override;

  const antlr4::dfa::Vocabulary& getVocabulary() const override;

  antlr4::atn::SerializedATNView getSerializedATN() const override;


  class ProgContext;
  class CmdCompleteContext;
  class LineContext;
  class KeywordContext;
  class CmdSimpleContext;
  class RedirectContext;
  class IntegerContext;
  class OpRedirectContext;
  class PipelineContext;
  class PipelinePrefixContext;
  class ListCompoundContext;
  class ListAndOrContext;
  class CommandContext;
  class WordContext;
  class WordPartContext;
  class ExpandParamContext;
  class ParamItemContext;
  class CommandSubstitutionContext;
  class SubstCommandContext;
  class ExpandArithContext;
  class TokenArithContext;
  class AssignmentContext;
  class ItemContext;
  class CsvContext;
  class ArgContext;
  class FlagContext;
  class ArgValueContext;
  class ArgumentContext;
  class ElementContext;
  class ExprContext;
  class ArrayIntListContext;
  class ArrayStrListContext;
  class ArrayLiteralContext;
  class StringSqContext;
  class StringDqContext;
  class StringDqContentContext;
  class VariableExpansionContext;
  class StrTextContext;
  class CmdCompoundContext;
  class ClauseWhileContext;
  class ClauseUntilContext;
  class ClauseIfContext;
  class ClauseForContext;
  class ClauseCaseContext;
  class CaseItemContext;
  class SubshellContext;
  class GroupBraceContext;
  class CmdArithContext;
  class DefFunctionContext;
  class StmtLoopCtrlContext;
  class StmtBreakContext;
  class StmtPrintContext;
  class SubShellContext;
  class BlankContext;
  class EolContext;
  class ListNewlineContext;
  class SeparatorContext; 

  class  ProgContext : public antlr4::ParserRuleContext {
  public:
    ProgContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *EOF();
    std::vector<LineContext *> line();
    LineContext* line(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ProgContext* prog();

  class  CmdCompleteContext : public antlr4::ParserRuleContext {
  public:
    CmdCompleteContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ListAndOrContext *> listAndOr();
    ListAndOrContext* listAndOr(size_t i);
    std::vector<antlr4::tree::TerminalNode *> SEMI();
    antlr4::tree::TerminalNode* SEMI(size_t i);
    std::vector<antlr4::tree::TerminalNode *> AMP();
    antlr4::tree::TerminalNode* AMP(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<ListNewlineContext *> listNewline();
    ListNewlineContext* listNewline(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CmdCompleteContext* cmdComplete();

  class  LineContext : public antlr4::ParserRuleContext {
  public:
    LineContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ListCompoundContext *listCompound();
    BlankContext *blank();
    EolContext *eol();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  LineContext* line();

  class  KeywordContext : public antlr4::ParserRuleContext {
  public:
    KeywordContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *RESERVED_WORDS();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  KeywordContext* keyword();

  class  CmdSimpleContext : public antlr4::ParserRuleContext {
  public:
    a4shParser::AssignmentContext *assignmentContext = nullptr;
    std::vector<AssignmentContext *> assigns;
    a4shParser::RedirectContext *redirectContext = nullptr;
    std::vector<RedirectContext *> redirects;
    a4shParser::WordContext *cmd_name = nullptr;
    a4shParser::WordContext *wordContext = nullptr;
    std::vector<WordContext *> args;
    CmdSimpleContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<WordContext *> word();
    WordContext* word(size_t i);
    std::vector<AssignmentContext *> assignment();
    AssignmentContext* assignment(size_t i);
    std::vector<RedirectContext *> redirect();
    RedirectContext* redirect(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CmdSimpleContext* cmdSimple();

  class  RedirectContext : public antlr4::ParserRuleContext {
  public:
    RedirectContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    OpRedirectContext *opRedirect();
    WordContext *word();
    antlr4::tree::TerminalNode *IO_NUMBER();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    antlr4::tree::TerminalNode *DLESS();
    antlr4::tree::TerminalNode *HD_DELIM();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  RedirectContext* redirect();

  class  IntegerContext : public antlr4::ParserRuleContext {
  public:
    IntegerContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *INTEGER();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  IntegerContext* integer();

  class  OpRedirectContext : public antlr4::ParserRuleContext {
  public:
    OpRedirectContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *GREAT();
    antlr4::tree::TerminalNode *DGREAT();
    antlr4::tree::TerminalNode *LESS();
    antlr4::tree::TerminalNode *GREATAND();
    antlr4::tree::TerminalNode *LESSAND();
    antlr4::tree::TerminalNode *CLOBBER();
    antlr4::tree::TerminalNode *LESSGREAT();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  OpRedirectContext* opRedirect();

  class  PipelineContext : public antlr4::ParserRuleContext {
  public:
    PipelineContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<CommandContext *> command();
    CommandContext* command(size_t i);
    std::vector<PipelinePrefixContext *> pipelinePrefix();
    PipelinePrefixContext* pipelinePrefix(size_t i);
    std::vector<antlr4::tree::TerminalNode *> PIPE();
    antlr4::tree::TerminalNode* PIPE(size_t i);
    std::vector<antlr4::tree::TerminalNode *> PIPE_AMP();
    antlr4::tree::TerminalNode* PIPE_AMP(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  PipelineContext* pipeline();

  class  PipelinePrefixContext : public antlr4::ParserRuleContext {
  public:
    PipelinePrefixContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *TIME();
    antlr4::tree::TerminalNode *WORD();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);
    antlr4::tree::TerminalNode *BANG();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  PipelinePrefixContext* pipelinePrefix();

  class  ListCompoundContext : public antlr4::ParserRuleContext {
  public:
    ListCompoundContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ListAndOrContext *> listAndOr();
    ListAndOrContext* listAndOr(size_t i);
    ListNewlineContext *listNewline();
    std::vector<SeparatorContext *> separator();
    SeparatorContext* separator(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ListCompoundContext* listCompound();

  class  ListAndOrContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *op = nullptr;
    ListAndOrContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<PipelineContext *> pipeline();
    PipelineContext* pipeline(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> AND_IF();
    antlr4::tree::TerminalNode* AND_IF(size_t i);
    std::vector<antlr4::tree::TerminalNode *> OR_IF();
    antlr4::tree::TerminalNode* OR_IF(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ListAndOrContext* listAndOr();

  class  CommandContext : public antlr4::ParserRuleContext {
  public:
    CommandContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    CmdCompoundContext *cmdCompound();
    std::vector<RedirectContext *> redirect();
    RedirectContext* redirect(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    DefFunctionContext *defFunction();
    StmtLoopCtrlContext *stmtLoopCtrl();
    CmdSimpleContext *cmdSimple();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CommandContext* command();

  class  WordContext : public antlr4::ParserRuleContext {
  public:
    WordContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<WordPartContext *> wordPart();
    WordPartContext* wordPart(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  WordContext* word();

  class  WordPartContext : public antlr4::ParserRuleContext {
  public:
    WordPartContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *WORD();
    antlr4::tree::TerminalNode *ASSIGNMENT_PREFIX();
    antlr4::tree::TerminalNode *EQ();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    antlr4::tree::TerminalNode *IO_NUMBER();
    antlr4::tree::TerminalNode *INTEGER();
    antlr4::tree::TerminalNode *VAR_NAME();
    antlr4::tree::TerminalNode *VAR_SPECIAL();
    ExpandArithContext *expandArith();
    ExpandParamContext *expandParam();
    SubstCommandContext *substCommand();
    StringDqContext *stringDq();
    antlr4::tree::TerminalNode *STRING_SQ();
    antlr4::tree::TerminalNode *IF();
    antlr4::tree::TerminalNode *THEN();
    antlr4::tree::TerminalNode *ELIF();
    antlr4::tree::TerminalNode *ELSE();
    antlr4::tree::TerminalNode *FI();
    antlr4::tree::TerminalNode *FOR();
    antlr4::tree::TerminalNode *IN();
    antlr4::tree::TerminalNode *WHILE();
    antlr4::tree::TerminalNode *UNTIL();
    antlr4::tree::TerminalNode *DO();
    antlr4::tree::TerminalNode *DONE();
    antlr4::tree::TerminalNode *CASE();
    antlr4::tree::TerminalNode *ESAC();
    antlr4::tree::TerminalNode *BREAK();
    antlr4::tree::TerminalNode *CONTINUE();
    antlr4::tree::TerminalNode *FUNCTION();
    antlr4::tree::TerminalNode *COPROC();
    antlr4::tree::TerminalNode *SELECT();
    antlr4::tree::TerminalNode *TIME();
    antlr4::tree::TerminalNode *BANG();
    antlr4::tree::TerminalNode *PATH();
    antlr4::tree::TerminalNode *WILDCARD();
    antlr4::tree::TerminalNode *XWORD();
    antlr4::tree::TerminalNode *XSYM();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  WordPartContext* wordPart();

  class  ExpandParamContext : public antlr4::ParserRuleContext {
  public:
    ExpandParamContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *PARAM_OPEN();
    antlr4::tree::TerminalNode *PARAM_CLOSE();
    std::vector<antlr4::tree::TerminalNode *> PARAM_OP();
    antlr4::tree::TerminalNode* PARAM_OP(size_t i);
    std::vector<ParamItemContext *> paramItem();
    ParamItemContext* paramItem(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ExpandParamContext* expandParam();

  class  ParamItemContext : public antlr4::ParserRuleContext {
  public:
    ParamItemContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *VAR_SPECIAL();
    antlr4::tree::TerminalNode *VAR_NAME();
    antlr4::tree::TerminalNode *PARAM_TEXT();
    ExpandArithContext *expandArith();
    ExpandParamContext *expandParam();
    SubstCommandContext *substCommand();
    StringDqContext *stringDq();
    antlr4::tree::TerminalNode *STRING_SQ();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ParamItemContext* paramItem();

  class  CommandSubstitutionContext : public antlr4::ParserRuleContext {
  public:
    CommandSubstitutionContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<antlr4::tree::TerminalNode *> GRV();
    antlr4::tree::TerminalNode* GRV(size_t i);
    ListCompoundContext *listCompound();
    antlr4::tree::TerminalNode *DOL();
    antlr4::tree::TerminalNode *LPAR();
    antlr4::tree::TerminalNode *RPAR();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CommandSubstitutionContext* commandSubstitution();

  class  SubstCommandContext : public antlr4::ParserRuleContext {
  public:
    SubstCommandContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *CMD_OPEN();
    antlr4::tree::TerminalNode *RPAREN();
    ListCompoundContext *listCompound();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);
    antlr4::tree::TerminalNode *BQUOTE_OPEN();
    antlr4::tree::TerminalNode *BQUOTE_CLOSE();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  SubstCommandContext* substCommand();

  class  ExpandArithContext : public antlr4::ParserRuleContext {
  public:
    ExpandArithContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *ARITH_OPEN();
    antlr4::tree::TerminalNode *ARITH_CLOSE();
    std::vector<TokenArithContext *> tokenArith();
    TokenArithContext* tokenArith(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ExpandArithContext* expandArith();

  class  TokenArithContext : public antlr4::ParserRuleContext {
  public:
    TokenArithContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *ARITH_NUM();
    antlr4::tree::TerminalNode *ARITH_IDENT();
    antlr4::tree::TerminalNode *ARITH_OP();
    antlr4::tree::TerminalNode *ARITH_LPAREN();
    antlr4::tree::TerminalNode *ARITH_RPAREN();
    antlr4::tree::TerminalNode *VAR_NAME();
    antlr4::tree::TerminalNode *VAR_SPECIAL();
    ExpandArithContext *expandArith();
    ExpandParamContext *expandParam();
    SubstCommandContext *substCommand();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  TokenArithContext* tokenArith();

  class  AssignmentContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *var_name = nullptr;
    a4shParser::WordContext *value = nullptr;
    a4shParser::WordContext *wordContext = nullptr;
    std::vector<WordContext *> elements;
    antlr4::Token *array_name = nullptr;
    a4shParser::WordContext *array_index = nullptr;
    antlr4::Token *lhs = nullptr;
    a4shParser::ExprContext *rhs = nullptr;
    antlr4::Token *var_index = nullptr;
    AssignmentContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *ASSIGNMENT_PREFIX();
    std::vector<WordContext *> word();
    WordContext* word(size_t i);
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    antlr4::tree::TerminalNode *EQ();
    std::vector<antlr4::tree::TerminalNode *> WORD();
    antlr4::tree::TerminalNode* WORD(size_t i);
    antlr4::tree::TerminalNode *DUMMY_TOKEN();
    antlr4::tree::TerminalNode *NUL();
    ExprContext *expr();
    ArgumentContext *argument();
    ArrayLiteralContext *arrayLiteral();
    antlr4::tree::TerminalNode *RBRC();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  AssignmentContext* assignment();

  class  ItemContext : public antlr4::ParserRuleContext {
  public:
    ItemContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<antlr4::tree::TerminalNode *> IDENTIFIER();
    antlr4::tree::TerminalNode* IDENTIFIER(size_t i);
    std::vector<antlr4::tree::TerminalNode *> XSYM();
    antlr4::tree::TerminalNode* XSYM(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ItemContext* item();

  class  CsvContext : public antlr4::ParserRuleContext {
  public:
    CsvContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ItemContext *> item();
    ItemContext* item(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CsvContext* csv();

  class  ArgContext : public antlr4::ParserRuleContext {
  public:
    ArgContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    FlagContext *flag();
    ArgValueContext *argValue();
    antlr4::tree::TerminalNode *EQ();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArgContext* arg();

  class  FlagContext : public antlr4::ParserRuleContext {
  public:
    FlagContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *IDENTIFIER();
    std::vector<antlr4::tree::TerminalNode *> PLUS();
    antlr4::tree::TerminalNode* PLUS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> MINUS();
    antlr4::tree::TerminalNode* MINUS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  FlagContext* flag();

  class  ArgValueContext : public antlr4::ParserRuleContext {
  public:
    ArgValueContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ElementContext *> element();
    ElementContext* element(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArgValueContext* argValue();

  class  ArgumentContext : public antlr4::ParserRuleContext {
  public:
    ArgumentContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    FlagContext *flag();
    ArgValueContext *argValue();
    antlr4::tree::TerminalNode *EQ();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArgumentContext* argument();

  class  ElementContext : public antlr4::ParserRuleContext {
  public:
    ElementContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *PATH();
    antlr4::tree::TerminalNode *WILDCARD();
    antlr4::tree::TerminalNode *XWORD();
    WordContext *word();
    antlr4::tree::TerminalNode *IDENTIFIER();
    IntegerContext *integer();
    VariableExpansionContext *variableExpansion();
    KeywordContext *keyword();
    AssignmentContext *assignment();
    StringSqContext *stringSq();
    StringDqContext *stringDq();
    ExprContext *expr();
    antlr4::tree::TerminalNode *COMMA();
    antlr4::tree::TerminalNode *SLASH();
    antlr4::tree::TerminalNode *MINUS();
    antlr4::tree::TerminalNode *OTHER_CHAR();
    CsvContext *csv();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ElementContext* element();

  class  ExprContext : public antlr4::ParserRuleContext {
  public:
    ExprContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    ExprContext() = default;
    void copyFrom(ExprContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  ExprIntContext : public ExprContext {
  public:
    ExprIntContext(ExprContext *ctx);

    IntegerContext *integer();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprParhContext : public ExprContext {
  public:
    ExprParhContext(ExprContext *ctx);

    antlr4::tree::TerminalNode *PATH();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprStringArrayContext : public ExprContext {
  public:
    ExprStringArrayContext(ExprContext *ctx);

    antlr4::tree::TerminalNode *LPAR();
    ArrayStrListContext *arrayStrList();
    antlr4::tree::TerminalNode *RPAR();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprVarContext : public ExprContext {
  public:
    ExprVarContext(ExprContext *ctx);

    VariableExpansionContext *variableExpansion();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprIdContext : public ExprContext {
  public:
    ExprIdContext(ExprContext *ctx);

    antlr4::tree::TerminalNode *IDENTIFIER();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprStringSqContext : public ExprContext {
  public:
    ExprStringSqContext(ExprContext *ctx);

    StringSqContext *stringSq();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprIntArrayContext : public ExprContext {
  public:
    ExprIntArrayContext(ExprContext *ctx);

    antlr4::tree::TerminalNode *LPAR();
    ArrayIntListContext *arrayIntList();
    antlr4::tree::TerminalNode *RPAR();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprStringDqContext : public ExprContext {
  public:
    ExprStringDqContext(ExprContext *ctx);

    StringDqContext *stringDq();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  ExprContext* expr();

  class  ArrayIntListContext : public antlr4::ParserRuleContext {
  public:
    ArrayIntListContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<IntegerContext *> integer();
    IntegerContext* integer(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArrayIntListContext* arrayIntList();

  class  ArrayStrListContext : public antlr4::ParserRuleContext {
  public:
    ArrayStrListContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<StringDqContext *> stringDq();
    StringDqContext* stringDq(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArrayStrListContext* arrayStrList();

  class  ArrayLiteralContext : public antlr4::ParserRuleContext {
  public:
    ArrayLiteralContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LPAR();
    antlr4::tree::TerminalNode *RPAR();
    std::vector<ArgumentContext *> argument();
    ArgumentContext* argument(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArrayLiteralContext* arrayLiteral();

  class  StringSqContext : public antlr4::ParserRuleContext {
  public:
    StringSqContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *STRING_SQ();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StringSqContext* stringSq();

  class  StringDqContext : public antlr4::ParserRuleContext {
  public:
    StringDqContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *DQUOTE_OPEN();
    antlr4::tree::TerminalNode *DQUOTE_CLOSE();
    std::vector<antlr4::tree::TerminalNode *> DQ_TEXT();
    antlr4::tree::TerminalNode* DQ_TEXT(size_t i);
    std::vector<antlr4::tree::TerminalNode *> VAR_NAME();
    antlr4::tree::TerminalNode* VAR_NAME(size_t i);
    std::vector<antlr4::tree::TerminalNode *> VAR_SPECIAL();
    antlr4::tree::TerminalNode* VAR_SPECIAL(size_t i);
    std::vector<ExpandArithContext *> expandArith();
    ExpandArithContext* expandArith(size_t i);
    std::vector<ExpandParamContext *> expandParam();
    ExpandParamContext* expandParam(size_t i);
    std::vector<SubstCommandContext *> substCommand();
    SubstCommandContext* substCommand(size_t i);
    std::vector<antlr4::tree::TerminalNode *> DQ_ESCAPED();
    antlr4::tree::TerminalNode* DQ_ESCAPED(size_t i);
    std::vector<antlr4::tree::TerminalNode *> DOL();
    antlr4::tree::TerminalNode* DOL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StringDqContext* stringDq();

  class  StringDqContentContext : public antlr4::ParserRuleContext {
  public:
    StringDqContentContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    StringDqContentContext() = default;
    void copyFrom(StringDqContentContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  DqVarExContext : public StringDqContentContext {
  public:
    DqVarExContext(StringDqContentContext *ctx);

    VariableExpansionContext *variableExpansion();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  DqEscapeContext : public StringDqContentContext {
  public:
    DqEscapeContext(StringDqContentContext *ctx);

    antlr4::tree::TerminalNode *DQ_ESCAPED();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  DqStrChunkContext : public StringDqContentContext {
  public:
    DqStrChunkContext(StringDqContentContext *ctx);

    std::vector<StrTextContext *> strText();
    StrTextContext* strText(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  StringDqContentContext* stringDqContent();

  class  VariableExpansionContext : public antlr4::ParserRuleContext {
  public:
    VariableExpansionContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    VariableExpansionContext() = default;
    void copyFrom(VariableExpansionContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  VeArrayLengthContext : public VariableExpansionContext {
  public:
    VeArrayLengthContext(VariableExpansionContext *ctx);

    antlr4::Token *id = nullptr;
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *AT();
    antlr4::tree::TerminalNode *STAR();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    antlr4::tree::TerminalNode *RBRACE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  VeBracedContext : public VariableExpansionContext {
  public:
    VeBracedContext(VariableExpansionContext *ctx);

    antlr4::Token *id = nullptr;
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *PEXP();
    antlr4::tree::TerminalNode *RBRACE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  VeArrayContext : public VariableExpansionContext {
  public:
    VeArrayContext(VariableExpansionContext *ctx);

    antlr4::Token *id = nullptr;
    antlr4::Token *idx = nullptr;
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *PEXP();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *INTEGER();
    antlr4::tree::TerminalNode *AT();
    antlr4::tree::TerminalNode *STAR();
    antlr4::tree::TerminalNode *RBRACK();
    antlr4::tree::TerminalNode *RBRACE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  VeSpecialContext : public VariableExpansionContext {
  public:
    VeSpecialContext(VariableExpansionContext *ctx);

    antlr4::tree::TerminalNode *SVPOS();
    antlr4::tree::TerminalNode *SVNUM();
    antlr4::tree::TerminalNode *SVALL();
    antlr4::tree::TerminalNode *SVWILD();
    antlr4::tree::TerminalNode *SVSTAT();
    antlr4::tree::TerminalNode *SVPID();
    antlr4::tree::TerminalNode *SVBGPID();
    antlr4::tree::TerminalNode *SVOPT();
    antlr4::tree::TerminalNode *SVARG();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  VeSimpleContext : public VariableExpansionContext {
  public:
    VeSimpleContext(VariableExpansionContext *ctx);

    antlr4::Token *id = nullptr;
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *DOL();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  VariableExpansionContext* variableExpansion();

  class  StrTextContext : public antlr4::ParserRuleContext {
  public:
    StrTextContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *DQ_TEXT();
    antlr4::tree::TerminalNode *WS();
    antlr4::tree::TerminalNode *INTEGER();
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *RBRACE();
    antlr4::tree::TerminalNode *LBRACK();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StrTextContext* strText();

  class  CmdCompoundContext : public antlr4::ParserRuleContext {
  public:
    CmdCompoundContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ClauseWhileContext *clauseWhile();
    ClauseUntilContext *clauseUntil();
    ClauseIfContext *clauseIf();
    ClauseForContext *clauseFor();
    ClauseCaseContext *clauseCase();
    SubshellContext *subshell();
    GroupBraceContext *groupBrace();
    CmdArithContext *cmdArith();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CmdCompoundContext* cmdCompound();

  class  ClauseWhileContext : public antlr4::ParserRuleContext {
  public:
    ClauseWhileContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *WHILE();
    std::vector<SeparatorContext *> separator();
    SeparatorContext* separator(size_t i);
    antlr4::tree::TerminalNode *DO();
    std::vector<ListCompoundContext *> listCompound();
    ListCompoundContext* listCompound(size_t i);
    antlr4::tree::TerminalNode *DONE();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ClauseWhileContext* clauseWhile();

  class  ClauseUntilContext : public antlr4::ParserRuleContext {
  public:
    ClauseUntilContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *UNTIL();
    std::vector<ListCompoundContext *> listCompound();
    ListCompoundContext* listCompound(size_t i);
    std::vector<SeparatorContext *> separator();
    SeparatorContext* separator(size_t i);
    antlr4::tree::TerminalNode *DO();
    antlr4::tree::TerminalNode *DONE();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ClauseUntilContext* clauseUntil();

  class  ClauseIfContext : public antlr4::ParserRuleContext {
  public:
    ClauseIfContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *IF();
    std::vector<BlankContext *> blank();
    BlankContext* blank(size_t i);
    std::vector<ListCompoundContext *> listCompound();
    ListCompoundContext* listCompound(size_t i);
    antlr4::tree::TerminalNode *THEN();
    antlr4::tree::TerminalNode *FI();
    antlr4::tree::TerminalNode *ELSE();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> SEMI();
    antlr4::tree::TerminalNode* SEMI(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ClauseIfContext* clauseIf();

  class  ClauseForContext : public antlr4::ParserRuleContext {
  public:
    ClauseForContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *FOR();
    std::vector<BlankContext *> blank();
    BlankContext* blank(size_t i);
    std::vector<antlr4::tree::TerminalNode *> IDENTIFIER();
    antlr4::tree::TerminalNode* IDENTIFIER(size_t i);
    antlr4::tree::TerminalNode *IN();
    antlr4::tree::TerminalNode *DO();
    antlr4::tree::TerminalNode *DONE();
    std::vector<ListCompoundContext *> listCompound();
    ListCompoundContext* listCompound(size_t i);
    std::vector<antlr4::tree::TerminalNode *> BREAK();
    antlr4::tree::TerminalNode* BREAK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> SEMI();
    antlr4::tree::TerminalNode* SEMI(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ClauseForContext* clauseFor();

  class  ClauseCaseContext : public antlr4::ParserRuleContext {
  public:
    ClauseCaseContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *CASE();
    WordContext *word();
    antlr4::tree::TerminalNode *IN();
    antlr4::tree::TerminalNode *ESAC();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<CaseItemContext *> caseItem();
    CaseItemContext* caseItem(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ClauseCaseContext* clauseCase();

  class  CaseItemContext : public antlr4::ParserRuleContext {
  public:
    CaseItemContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<WordContext *> word();
    WordContext* word(size_t i);
    antlr4::tree::TerminalNode *RPAREN();
    antlr4::tree::TerminalNode *DSEMI();
    antlr4::tree::TerminalNode *LPAREN();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> PIPE();
    antlr4::tree::TerminalNode* PIPE(size_t i);
    ListCompoundContext *listCompound();
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CaseItemContext* caseItem();

  class  SubshellContext : public antlr4::ParserRuleContext {
  public:
    SubshellContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LPAREN();
    ListCompoundContext *listCompound();
    antlr4::tree::TerminalNode *RPAREN();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  SubshellContext* subshell();

  class  GroupBraceContext : public antlr4::ParserRuleContext {
  public:
    GroupBraceContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LBRACE();
    ListCompoundContext *listCompound();
    SeparatorContext *separator();
    antlr4::tree::TerminalNode *RBRACE();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  GroupBraceContext* groupBrace();

  class  CmdArithContext : public antlr4::ParserRuleContext {
  public:
    CmdArithContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *DLPAREN();
    antlr4::tree::TerminalNode *ARITH_CLOSE();
    std::vector<TokenArithContext *> tokenArith();
    TokenArithContext* tokenArith(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  CmdArithContext* cmdArith();

  class  DefFunctionContext : public antlr4::ParserRuleContext {
  public:
    DefFunctionContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *FUNCTION();
    antlr4::tree::TerminalNode *IDENTIFIER();
    antlr4::tree::TerminalNode *LCBR();
    ListCompoundContext *listCompound();
    antlr4::tree::TerminalNode *RBRACE();
    antlr4::tree::TerminalNode *LPAR();
    antlr4::tree::TerminalNode *RPAR();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  DefFunctionContext* defFunction();

  class  StmtLoopCtrlContext : public antlr4::ParserRuleContext {
  public:
    StmtLoopCtrlContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *BREAK();
    antlr4::tree::TerminalNode *CONTINUE();
    WordContext *word();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StmtLoopCtrlContext* stmtLoopCtrl();

  class  StmtBreakContext : public antlr4::ParserRuleContext {
  public:
    StmtBreakContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *BREAK();
    WordContext *word();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StmtBreakContext* stmtBreak();

  class  StmtPrintContext : public antlr4::ParserRuleContext {
  public:
    StmtPrintContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *PRINT();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StmtPrintContext* stmtPrint();

  class  SubShellContext : public antlr4::ParserRuleContext {
  public:
    SubShellContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LPAR();
    ListCompoundContext *listCompound();
    antlr4::tree::TerminalNode *RPAR();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  SubShellContext* subShell();

  class  BlankContext : public antlr4::ParserRuleContext {
  public:
    BlankContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  BlankContext* blank();

  class  EolContext : public antlr4::ParserRuleContext {
  public:
    EolContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *SEMI();
    BlankContext *blank();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  EolContext* eol();

  class  ListNewlineContext : public antlr4::ParserRuleContext {
  public:
    ListNewlineContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<antlr4::tree::TerminalNode *> NL();
    antlr4::tree::TerminalNode* NL(size_t i);
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    std::vector<antlr4::tree::TerminalNode *> HEREDOC_END();
    antlr4::tree::TerminalNode* HEREDOC_END(size_t i);
    std::vector<antlr4::tree::TerminalNode *> HEREDOC_LINE();
    antlr4::tree::TerminalNode* HEREDOC_LINE(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ListNewlineContext* listNewline();

  class  SeparatorContext : public antlr4::ParserRuleContext {
  public:
    SeparatorContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *SEMI();
    antlr4::tree::TerminalNode *AMP();
    std::vector<antlr4::tree::TerminalNode *> WS();
    antlr4::tree::TerminalNode* WS(size_t i);
    ListNewlineContext *listNewline();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  SeparatorContext* separator();


  bool sempred(antlr4::RuleContext *_localctx, size_t ruleIndex, size_t predicateIndex) override;

  bool pipelinePrefixSempred(PipelinePrefixContext *_localctx, size_t predicateIndex);

  // By default the static state used to implement the parser is lazily initialized during the first
  // call to the constructor. You can call this function if you wish to initialize the static state
  // ahead of time.
  static void initialize();

private:
};

