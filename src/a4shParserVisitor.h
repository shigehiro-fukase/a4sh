
// Generated from a4shParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "a4shParser.h"



/**
 * This class defines an abstract visitor for a parse tree
 * produced by a4shParser.
 */
class  a4shParserVisitor : public antlr4::tree::AbstractParseTreeVisitor {
public:

  /**
   * Visit parse trees produced by a4shParser.
   */
    virtual std::any visitProg(a4shParser::ProgContext *context) = 0;

    virtual std::any visitCmdComplete(a4shParser::CmdCompleteContext *context) = 0;

    virtual std::any visitLine(a4shParser::LineContext *context) = 0;

    virtual std::any visitKeyword(a4shParser::KeywordContext *context) = 0;

    virtual std::any visitCmdSimple(a4shParser::CmdSimpleContext *context) = 0;

    virtual std::any visitRedirect(a4shParser::RedirectContext *context) = 0;

    virtual std::any visitInteger(a4shParser::IntegerContext *context) = 0;

    virtual std::any visitOpRedirect(a4shParser::OpRedirectContext *context) = 0;

    virtual std::any visitPipeline(a4shParser::PipelineContext *context) = 0;

    virtual std::any visitPipelinePrefix(a4shParser::PipelinePrefixContext *context) = 0;

    virtual std::any visitListCompound(a4shParser::ListCompoundContext *context) = 0;

    virtual std::any visitListAndOr(a4shParser::ListAndOrContext *context) = 0;

    virtual std::any visitCommand(a4shParser::CommandContext *context) = 0;

    virtual std::any visitWord(a4shParser::WordContext *context) = 0;

    virtual std::any visitWordPart(a4shParser::WordPartContext *context) = 0;

    virtual std::any visitExpandParam(a4shParser::ExpandParamContext *context) = 0;

    virtual std::any visitParamItem(a4shParser::ParamItemContext *context) = 0;

    virtual std::any visitCommandSubstitution(a4shParser::CommandSubstitutionContext *context) = 0;

    virtual std::any visitSubstCommand(a4shParser::SubstCommandContext *context) = 0;

    virtual std::any visitExpandArith(a4shParser::ExpandArithContext *context) = 0;

    virtual std::any visitTokenArith(a4shParser::TokenArithContext *context) = 0;

    virtual std::any visitAssignment(a4shParser::AssignmentContext *context) = 0;

    virtual std::any visitItem(a4shParser::ItemContext *context) = 0;

    virtual std::any visitCsv(a4shParser::CsvContext *context) = 0;

    virtual std::any visitArg(a4shParser::ArgContext *context) = 0;

    virtual std::any visitFlag(a4shParser::FlagContext *context) = 0;

    virtual std::any visitArgValue(a4shParser::ArgValueContext *context) = 0;

    virtual std::any visitArgument(a4shParser::ArgumentContext *context) = 0;

    virtual std::any visitElement(a4shParser::ElementContext *context) = 0;

    virtual std::any visitExprId(a4shParser::ExprIdContext *context) = 0;

    virtual std::any visitExprParh(a4shParser::ExprParhContext *context) = 0;

    virtual std::any visitExprInt(a4shParser::ExprIntContext *context) = 0;

    virtual std::any visitExprStringSq(a4shParser::ExprStringSqContext *context) = 0;

    virtual std::any visitExprStringDq(a4shParser::ExprStringDqContext *context) = 0;

    virtual std::any visitExprIntArray(a4shParser::ExprIntArrayContext *context) = 0;

    virtual std::any visitExprStringArray(a4shParser::ExprStringArrayContext *context) = 0;

    virtual std::any visitExprVar(a4shParser::ExprVarContext *context) = 0;

    virtual std::any visitArrayIntList(a4shParser::ArrayIntListContext *context) = 0;

    virtual std::any visitArrayStrList(a4shParser::ArrayStrListContext *context) = 0;

    virtual std::any visitArrayLiteral(a4shParser::ArrayLiteralContext *context) = 0;

    virtual std::any visitStringSq(a4shParser::StringSqContext *context) = 0;

    virtual std::any visitStringDq(a4shParser::StringDqContext *context) = 0;

    virtual std::any visitDqVarEx(a4shParser::DqVarExContext *context) = 0;

    virtual std::any visitDqStrChunk(a4shParser::DqStrChunkContext *context) = 0;

    virtual std::any visitDqEscape(a4shParser::DqEscapeContext *context) = 0;

    virtual std::any visitVeSimple(a4shParser::VeSimpleContext *context) = 0;

    virtual std::any visitVeBraced(a4shParser::VeBracedContext *context) = 0;

    virtual std::any visitVeArray(a4shParser::VeArrayContext *context) = 0;

    virtual std::any visitVeArrayLength(a4shParser::VeArrayLengthContext *context) = 0;

    virtual std::any visitVeSpecial(a4shParser::VeSpecialContext *context) = 0;

    virtual std::any visitStrText(a4shParser::StrTextContext *context) = 0;

    virtual std::any visitCmdCompound(a4shParser::CmdCompoundContext *context) = 0;

    virtual std::any visitClauseWhile(a4shParser::ClauseWhileContext *context) = 0;

    virtual std::any visitClauseUntil(a4shParser::ClauseUntilContext *context) = 0;

    virtual std::any visitClauseIf(a4shParser::ClauseIfContext *context) = 0;

    virtual std::any visitClauseFor(a4shParser::ClauseForContext *context) = 0;

    virtual std::any visitClauseCase(a4shParser::ClauseCaseContext *context) = 0;

    virtual std::any visitCaseItem(a4shParser::CaseItemContext *context) = 0;

    virtual std::any visitSubshell(a4shParser::SubshellContext *context) = 0;

    virtual std::any visitGroupBrace(a4shParser::GroupBraceContext *context) = 0;

    virtual std::any visitCmdArith(a4shParser::CmdArithContext *context) = 0;

    virtual std::any visitDefFunction(a4shParser::DefFunctionContext *context) = 0;

    virtual std::any visitStmtLoopCtrl(a4shParser::StmtLoopCtrlContext *context) = 0;

    virtual std::any visitStmtBreak(a4shParser::StmtBreakContext *context) = 0;

    virtual std::any visitStmtPrint(a4shParser::StmtPrintContext *context) = 0;

    virtual std::any visitSubShell(a4shParser::SubShellContext *context) = 0;

    virtual std::any visitBlank(a4shParser::BlankContext *context) = 0;

    virtual std::any visitEol(a4shParser::EolContext *context) = 0;

    virtual std::any visitListNewline(a4shParser::ListNewlineContext *context) = 0;

    virtual std::any visitSeparator(a4shParser::SeparatorContext *context) = 0;


};

