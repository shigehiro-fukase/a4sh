
#include <deque>
#include <string>
#include <vector>


// Generated from a4shLexer.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  a4shLexer : public antlr4::Lexer {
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
    MODE_DQUOTE = 1, MODE_PARAM_NAME = 2, MODE_PARAM_EXPANSION = 3, MODE_ARITH = 4, 
    MODE_BACKTICK = 5, MODE_HEREDOC_DELIM = 6, MODE_HEREDOC_BODY = 7
  };

  explicit a4shLexer(antlr4::CharStream *input);

  ~a4shLexer() override;


      std::deque<std::string> heredocDelims;
      std::vector<int> arithDepthStack;

      void registerHeredocDelim(std::string raw) {
          if (raw.size() >= 2 && (raw.front() == '\'' || raw.front() == '"')) {
              raw = raw.substr(1, raw.size() - 2);
          }
          heredocDelims.push_back(raw);
      }

      bool isCurrentHeredocEnd(const std::string& line) {
          if (heredocDelims.empty()) return false;
          std::string trimmed = line;
          while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
              trimmed.pop_back();
          }
          return trimmed == heredocDelims.front();
      }


  std::string getGrammarFileName() const override;

  const std::vector<std::string>& getRuleNames() const override;

  const std::vector<std::string>& getChannelNames() const override;

  const std::vector<std::string>& getModeNames() const override;

  const antlr4::dfa::Vocabulary& getVocabulary() const override;

  antlr4::atn::SerializedATNView getSerializedATN() const override;

  const antlr4::atn::ATN& getATN() const override;

  void action(antlr4::RuleContext *context, size_t ruleIndex, size_t actionIndex) override;

  bool sempred(antlr4::RuleContext *_localctx, size_t ruleIndex, size_t predicateIndex) override;

  // By default the static state used to implement the lexer is lazily initialized during the first
  // call to the constructor. You can call this function if you wish to initialize the static state
  // ahead of time.
  static void initialize();

private:

  // Individual action functions triggered by action() above.
  void DLPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void RPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void NLAction(antlr4::RuleContext *context, size_t actionIndex);
  void IO_NUMBERAction(antlr4::RuleContext *context, size_t actionIndex);
  void ARITH_OPENAction(antlr4::RuleContext *context, size_t actionIndex);
  void DQ_ARITH_OPENAction(antlr4::RuleContext *context, size_t actionIndex);
  void PE_ARITH_OPENAction(antlr4::RuleContext *context, size_t actionIndex);
  void ARITH_CLOSEAction(antlr4::RuleContext *context, size_t actionIndex);
  void ARITH_LPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void ARITH_RPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void ARITH_NEST_ARITHAction(antlr4::RuleContext *context, size_t actionIndex);
  void BT_DLPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void BT_RPARENAction(antlr4::RuleContext *context, size_t actionIndex);
  void BT_NLAction(antlr4::RuleContext *context, size_t actionIndex);
  void BT_IO_NUMBERAction(antlr4::RuleContext *context, size_t actionIndex);
  void BT_ARITH_OPENAction(antlr4::RuleContext *context, size_t actionIndex);
  void HD_DELIMAction(antlr4::RuleContext *context, size_t actionIndex);
  void HEREDOC_LINEAction(antlr4::RuleContext *context, size_t actionIndex);

  // Individual semantic predicate functions triggered by sempred() above.
  bool SHEBANGSempred(antlr4::RuleContext *_localctx, size_t predicateIndex);
  bool DUMMY_TOKENSempred(antlr4::RuleContext *_localctx, size_t predicateIndex);
  bool PARAM_HASHSempred(antlr4::RuleContext *_localctx, size_t predicateIndex);
  bool PN_BANGSempred(antlr4::RuleContext *_localctx, size_t predicateIndex);
  bool ARITH_CLOSESempred(antlr4::RuleContext *_localctx, size_t predicateIndex);

};

