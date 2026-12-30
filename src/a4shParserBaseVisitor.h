
// Generated from a4shParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "a4shParserVisitor.h"


/**
 * This class provides an empty implementation of a4shParserVisitor, which can be
 * extended to create a visitor which only needs to handle a subset of the available methods.
 */
class  a4shParserBaseVisitor : public a4shParserVisitor {
public:

  virtual std::any visitProg(a4shParser::ProgContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCmdComplete(a4shParser::CmdCompleteContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitLine(a4shParser::LineContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitKeyword(a4shParser::KeywordContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCmdSimple(a4shParser::CmdSimpleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitRedirect(a4shParser::RedirectContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitInteger(a4shParser::IntegerContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitOpRedirect(a4shParser::OpRedirectContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPipeline(a4shParser::PipelineContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPipelinePrefix(a4shParser::PipelinePrefixContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitListCompound(a4shParser::ListCompoundContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitListAndOr(a4shParser::ListAndOrContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCommand(a4shParser::CommandContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitWord(a4shParser::WordContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitWordPart(a4shParser::WordPartContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExpandParam(a4shParser::ExpandParamContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamItem(a4shParser::ParamItemContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCommandSubstitution(a4shParser::CommandSubstitutionContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSubstCommand(a4shParser::SubstCommandContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExpandArith(a4shParser::ExpandArithContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTokenArith(a4shParser::TokenArithContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAssignment(a4shParser::AssignmentContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitItem(a4shParser::ItemContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCsv(a4shParser::CsvContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArg(a4shParser::ArgContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFlag(a4shParser::FlagContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgValue(a4shParser::ArgValueContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgument(a4shParser::ArgumentContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitElement(a4shParser::ElementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprId(a4shParser::ExprIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprParh(a4shParser::ExprParhContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprInt(a4shParser::ExprIntContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStringSq(a4shParser::ExprStringSqContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStringDq(a4shParser::ExprStringDqContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprIntArray(a4shParser::ExprIntArrayContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStringArray(a4shParser::ExprStringArrayContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprVar(a4shParser::ExprVarContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArrayIntList(a4shParser::ArrayIntListContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArrayStrList(a4shParser::ArrayStrListContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArrayLiteral(a4shParser::ArrayLiteralContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStringSq(a4shParser::StringSqContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStringDq(a4shParser::StringDqContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDqVarEx(a4shParser::DqVarExContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDqStrChunk(a4shParser::DqStrChunkContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDqEscape(a4shParser::DqEscapeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVeSimple(a4shParser::VeSimpleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVeBraced(a4shParser::VeBracedContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVeArray(a4shParser::VeArrayContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVeArrayLength(a4shParser::VeArrayLengthContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVeSpecial(a4shParser::VeSpecialContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStrText(a4shParser::StrTextContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCmdCompound(a4shParser::CmdCompoundContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClauseWhile(a4shParser::ClauseWhileContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClauseUntil(a4shParser::ClauseUntilContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClauseIf(a4shParser::ClauseIfContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClauseFor(a4shParser::ClauseForContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClauseCase(a4shParser::ClauseCaseContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCaseItem(a4shParser::CaseItemContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSubshell(a4shParser::SubshellContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitGroupBrace(a4shParser::GroupBraceContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCmdArith(a4shParser::CmdArithContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDefFunction(a4shParser::DefFunctionContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtLoopCtrl(a4shParser::StmtLoopCtrlContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtBreak(a4shParser::StmtBreakContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtPrint(a4shParser::StmtPrintContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSubShell(a4shParser::SubShellContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitBlank(a4shParser::BlankContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitEol(a4shParser::EolContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitListNewline(a4shParser::ListNewlineContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSeparator(a4shParser::SeparatorContext *ctx) override {
    return visitChildren(ctx);
  }


};

