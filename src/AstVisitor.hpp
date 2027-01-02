#pragma once
#ifndef ASTVISITOR_HPP
#define ASTVISITOR_HPP

#include <stdint.h>
#include <string>
#include <charconv>

#include "antlr4-runtime.h"
#include "a4shLexer.h"
#include "a4shParser.h"
#include "a4shParserBaseVisitor.h"

#include "ShellContext.hpp"
#include "Options.hpp"
#include "InputOutput.hpp"
#include "PathGlobExp.hpp"

namespace a4sh {

class AstVisitor : public a4shParserBaseVisitor {
    std::string source_code = ""; // source code
    antlr4::ANTLRInputStream input_stream;
    a4shLexer* lexer = nullptr;
    antlr4::CommonTokenStream* token_stream = nullptr;
public:
    a4shParser* parser = nullptr;
    antlr4::tree::ParseTree* parse_tree = nullptr;
    ShellContext &shctx;

public:
    AstVisitor(ShellContext& SC) : shctx(SC) {
    }
    antlr4::tree::ParseTree* parse(const std::string &source_string) {
        source_code = source_string;
        input_stream = antlr4::ANTLRInputStream(source_code);
        lexer = new a4shLexer(&input_stream);
        token_stream = new antlr4::CommonTokenStream(lexer);
        parser = new a4shParser(token_stream);
        parse_tree = parser->prog();
        return parse_tree;
    }
    std::string toStringTree(void) {
        return parse_tree->toStringTree(parser);
    }

    std::any visitListCompoundEx(a4shParser::ListCompoundContext *ctx, bool subshell=false) {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        for (size_t i=0; i<ctx->children.size(); i++) {
            if (auto *elctx = dynamic_cast<a4shParser::ListAndOrContext*>(ctx->children[i])) {
                bool bg = subshell;
                if ((i+1) <ctx->children.size()) {
                    if (auto *sctx = dynamic_cast<a4shParser::SeparatorContext*>(ctx->children[i+1])) {
                        if (sctx->AMP() != nullptr) bg = true;
                    }
                }
                for (size_t j=0; j<elctx->children.size(); j++) {
                    auto *elctx_child = elctx->children[j];
                    std::string s = elctx_child->getText();
                    if (auto *pipectx = dynamic_cast<a4shParser::PipelineContext*>(elctx_child)) {
                        XOUT(xout_debug) << "PipelineContext:" << s << std::endl;
                        std::any a = visitPipeline(pipectx);
                        if (auto *spp = std::any_cast<std::shared_ptr<struct CommandDesc>>(&a)) {
                            XOUT(xout_debug) << "shared_ptr<CommandDesc>*" << std::endl;
                            // キャスト成功（spp は shared_ptr<CommandDesc>* 型）
                            std::shared_ptr<struct CommandDesc> CDSP = *spp;
                            struct CommandDesc &CD = *CDSP;
                            if (CD.redirects.empty()) { // no redirect
                                shctx.exit_status = CD.execute(bg);
                            } else { // has redirect
                                PipelineDesc PD;
                                PD.commands.push_back(CDSP);
                                PipelineResult res = PD.execute_with_redirects();
                                res.wait();
                                shctx.exit_status = res.statuses.back(); // get last command status
                            }
                        } else if (auto *spp = std::any_cast<std::shared_ptr<struct PipelineDesc>>(&a)) {
                            XOUT(xout_debug) << "PipelineDesc*" << std::endl;
                            std::shared_ptr<struct PipelineDesc> PDSP = *spp;
                            struct PipelineDesc &PD = *PDSP;
                            std::shared_ptr<CommandDesc> CDSP = PD.getLastCommand();
                            if (CDSP != nullptr) {
                                struct CommandDesc &CD = *CDSP;
                                if (CD.redirects.size() == 0) { // no redirect
#if 1
                                    shctx.exit_status = PD.execute_sync();
#else
                                    bool redirect_stderr = false;
                                    PipelineResult res = PD.execute_async(redirect_stderr);
                                    res.wait();
                                    shctx.exit_status = res.statuses.back(); // get last command status
#endif
                                } else { // has redirect
                                    PipelineResult res = PD.execute_with_redirects();
                                    res.wait();
                                    shctx.exit_status = res.statuses.back(); // get last command status
                                }
                            }
                            return shctx.exit_status;
                        } else if (auto *spp = std::any_cast<std::shared_ptr<CommandBase>>(&a)) {
                            XOUT(xout_debug) << "std::shared_ptr<CommandBase>*" << std::endl;
                            (void)spp;
                        } else if (auto *spp = std::any_cast<CommandBase>(&a)) {
                            XOUT(xout_debug) << "CommandBase*" << std::endl;
                            (void)spp;
                        } else if (auto* p = std::any_cast<int>(&a)) {
                            shctx.exit_status = *p;
                        } else {
                            // 型が違っていた場合
                        }
                    } else if (auto *tn = dynamic_cast<antlr4::tree::TerminalNode*>(elctx_child)) {
                        XOUT(xout_debug) << "TerminalNode:" << s << std::endl;
                        XOUT(xout_debug) << "status:" << shctx.exit_status << std::endl;
                        XOUT(xout_debug) << "tn:" << tn->getSymbol()->getText() << std::endl;
                        XOUT(xout_debug) << "tn:" << tn->getText() << std::endl;
                        if (tn->getSymbol()->getType() == a4shLexer::AND_IF) {
                            if (shctx.exit_status != 0) {
                                j++; // exit exprLogicalContext
                            }
                        } else if (tn->getSymbol()->getType() == a4shLexer::OR_IF) {
                            if (shctx.exit_status == 0) {
                                j++; // exit exprLogicalContext
                            }
                        }
                    }
                }
            }
        }
        return shctx.exit_status;
    }
    virtual std::any visitListCompound(a4shParser::ListCompoundContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitListCompoundEx(ctx, false);
    }

    virtual std::any visitPipeline(a4shParser::PipelineContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;

#if 0
        if (ctx->cmdTime()) {
            XOUT(xout_debug) << "cmdTime():" << ctx->cmdTime()->getText() << std::endl;
        }
#endif

        // 文法規則で `pipeSequence: command ('|' command)*` のように定義されている場合、
        // ctx->command() で含まれるすべての command の vector が取得できます。
        auto commandContexts = ctx->command();

        // コマンドが1つだけなら、パイプラインにせずそのまま単一コマンドとして返す
        if (commandContexts.size() == 1) {
            return visit(commandContexts[0]);
        }

        // 複数の場合はPipelineDescを作成
        auto PD = std::make_shared<PipelineDesc>();
        for (auto* cmdCtx : commandContexts) {
            // 各 command をパース (visitCommand が呼ばれる)
            std::any visited = visit(cmdCtx);

            // std::any から shared_ptr<CommandDesc> を取り出して追加
            auto commandNode = std::any_cast<std::shared_ptr<CommandDesc>>(visited);
            PD->commands.push_back(commandNode);
        }
        // PipelineDesc を std::any に包んで返す
#if 0
        return std::dynamic_pointer_cast<CommandBase>(PD);
#else
        return PD;
#endif
    }

    virtual std::any visitCommand(a4shParser::CommandContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::any a;

        if (ctx->cmdSimple() != nullptr) {
            // CmdSimpleContext *cmdSimple();

            // cmdSimple を取得
            a4shParser::CmdSimpleContext *cmdSimpleCtx = ctx->cmdSimple();
            a = visitCmdSimple(cmdSimpleCtx);
            return a;
#if 0
        } else if (ctx->cmdElement() != nullptr) {
            // CmdElementContext *cmdElement();
            a = visit(ctx->cmdElement());
        } else if (ctx->assignment() != nullptr) {
            // AssignmentContext *assignment();
            a = visit(ctx->assignment());
#endif
        } else if (ctx->defFunction() != nullptr) {
            // DefFunctionContext *defFunction();
            a = visit(ctx->defFunction());
#if 0
        } else if (ctx->clauseIf() != nullptr) {
            // ClauseIfContext *clauseIf();
            a = visit(ctx->clauseIf());
        } else if (ctx->clauseWhile() != nullptr) {
            // ClauseWhileContext *clauseWhile();
            a = visit(ctx->clauseWhile());
        } else if (ctx->clauseFor() != nullptr) {
            // ClauseForContext *clauseFor();
            a = visit(ctx->clauseFor());
        } else if (ctx->stmtPrint() != nullptr) {
            // StmtPrintContext *stmtPrint();
            a = visit(ctx->stmtPrint());
        } else if (ctx->subShell() != nullptr) {
            // SubShellContext *subShell();
            a = visit(ctx->subShell());
#endif
        } else {
            a = visitChildren(ctx);
        }
        return a;
    }

    std::vector<std::string> procArguments(const std::vector<a4shParser::ArgumentContext *> &vctx) {
        XOUT(xout_trace) << std::endl;
        std::vector<std::string> args;

        for (auto *ctx : vctx) {
            if (ctx != nullptr) {
                std::string text = ctx->getText();
                XOUT(xout_debug) << "arg=" << text << std::endl;
                std::any a = visit(ctx);
                if (auto *p = std::any_cast<std::string>(&a)) {
                    std::string arg = *p;
                    XOUT(xout_debug) << "res.str=\"" << arg << "\"" << std::endl;
                    args.push_back(arg);
                } else if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                    std::pair<std::string, Value> &val = *p;
                    std::string &s1 = val.first;
                    std::string s2 = stringify(val.second);
                    std::vector<std::string> v2 = vstringify(val.second);
                    XOUT(xout_debug) << "res.val.first=\"" << s1
                        << "\", second=\"" << s2 << "\"" << std::endl;
                    if (s1.empty() && s2.empty()) {
                        args.push_back(text);
                    } else if (v2.size() > 1) {
                        args.insert(args.end(), v2.begin(), v2.end());
                    } else {
                        args.push_back(val.first);
                    }
                }
            }
        }
        return args;
    }
    int procWordArgs(const std::vector<a4shParser::WordContext *> &vctx, std::vector<std::string> &args) {
        XOUT(xout_trace) << std::endl;
        int ret = 0;

        size_t count = 0;
        for (auto *ctx : vctx) {
            if (ctx == nullptr) continue;
            std::string text = ctx->getText();
            XOUT(xout_debug) << "args[" << count << "]=\"" << text << "\"" << std::endl;
            std::any a = visit(ctx);
            if (auto *p = std::any_cast<std::string>(&a)) {
                std::string arg = *p;
                XOUT(xout_debug) << "res.str=\"" << arg << "\"" << std::endl;
                args.push_back(arg);
                ret++;
            } else if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                std::pair<std::string, Value> &val = *p;
                std::string &s1 = val.first;
                std::string s2 = stringify(val.second);
                std::vector<std::string> v2 = vstringify(val.second);
                XOUT(xout_debug) << "res.val.first=\"" << s1
                    << "\", second=\"" << s2 << "\"" << std::endl;
                if (s1.empty() && s2.empty()) {
                    args.push_back(text);
                } else if (v2.size() > 1) {
                    args.insert(args.end(), v2.begin(), v2.end());
                } else {
                    args.push_back(val.first);
                }
                ret++;
            }
            count++;
        }
        return ret;
    }
    virtual std::any visitCmdSimple(a4shParser::CmdSimpleContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        int ret;

        struct CommandDesc CD(shctx);

        for (auto assign : ctx->assigns) {
            std::any a = visitAssignment(assign);
            if (auto *p = std::any_cast<std::string>(&a)) {
                std::string arg = *p;
                XOUT(xout_debug) << "res.str=\"" << arg << "\"" << std::endl;
            } else if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                std::pair<std::string, Value> &val = *p;
                std::string &s1 = val.first;
                std::string s2 = stringify(val.second);
                std::vector<std::string> v2 = vstringify(val.second);
                XOUT(xout_debug) << "res.val.first=\"" << s1
                    << "\", second=\"" << s2 << "\"" << std::endl;
            }
        }

        for (auto r : ctx->redirects) {
            struct RedirectDesc RD;
            std::string s = r->getText();
            XOUT(xout_debug) << "redirect=" << s << std::endl;
            if (r->opRedirect()) {
                RD.opRedirect = r->opRedirect()->getText();
                XOUT(xout_debug) << "opRedirect=" << RD.opRedirect << std::endl;
            }
            if (r->word()) {
                RD.argument = r->word()->getText();
                XOUT(xout_debug) << "argument=" << RD.argument << std::endl;
            }
            if (r->IO_NUMBER()) {
                RD.ioNumber = r->IO_NUMBER()->getText();
                XOUT(xout_debug) << "ioNumber=" << RD.ioNumber << std::endl;
            }
            CD.redirects.push_back(RD);
        }

        if (ctx->cmd_name) {
            std::string cmd_name = ctx->cmd_name->getText();
            XOUT(xout_debug) << "cmd_name=" << cmd_name << std::endl;
            ret = CD.setName(cmd_name);
            if (ret != 0) return ret;
        }

#if 0
        for (auto *pCtx : ctx->expr()) {
            ::Value val = std::any_cast<::Value>(visit(pCtx));
            CD.argv.push_back(::stringify(val));
        }
#endif

        // process arguments
#if 0
        ret = CD.setArgs(procArguments(ctx->argument()));
        if (ret != 0) return ret;
#else
        std::vector<std::string> args;
        ret = procWordArgs(ctx->args, args);
        ret = CD.setArgs(args);
        if (ret != 0) return ret;
#endif

        auto CDSP = std::make_shared<struct CommandDesc>(CD);
        return CDSP;
    }

#if 0
    virtual std::any visitCmdTime(a4shParser::CmdTimeContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }
#endif

    virtual std::any visitRedirect(a4shParser::RedirectContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        int fd = (ctx->opRedirect()->getText().find('<') != std::string::npos) ? 0 : 1;

        if (ctx->IO_NUMBER()) {
            // IO_NUMBER（数字）の終わりの位置と、演算子（>など）の始まりの位置を比較する
            auto numToken = ctx->IO_NUMBER()->getSymbol();
            auto opToken = ctx->opRedirect()->start;

            // 数字トークンの末尾位置と演算子の開始位置を比較（スペースの有無をチェック）
            // 数字トークンの最後の文字インデックス + 1 が、演算子の開始インデックスと一致するか？
            // 一致していれば「スペースなしで密着している（2>）」、不一致なら「スペースがある（2 >）」
            size_t numEndPos = numToken->getCharPositionInLine() + numToken->getText().length();
            size_t opStartPos = opToken->getCharPositionInLine();

            if (numEndPos == opStartPos) {
                // スペースなしで密着している（例: 2>）ので、明示的なFD番号として採用
                fd = std::stoi(ctx->IO_NUMBER()->getText());
            } else {
                // スペースがあるので、この数字はリダイレクト番号ではなく、
                // 直前のコマンドの通常の「引数」として扱われるべきもの。
                // （このリダイレクトノードでは無視してデフォルトのFDを使う）
            }
        }

        std::string op = ctx->opRedirect()->getText();
        std::string target = std::any_cast<std::string>(visit(ctx->word()));

        // あとは fd, op, target を使用してシステムコール(dup2)を呼ぶなど
        // 実際のシステムコール処理へ（構造体などに詰めて返す、またはここで実行する）
        // RedirectInfo info{fd, op, target};
        // return info;
        // ...
        (void)fd;
        (void)op;
        (void)target;

        return {};
    }

    virtual std::any visitWord(a4shParser::WordContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::pair<std::string, Value> res;
        size_t count = 0;
        for (auto wpctx : ctx->wordPart()) {
            std::any a = visitWordPart(wpctx);
            if (auto *p = std::any_cast<std::string>(&a)) {
                std::string part = *p;
                XOUT(xout_debug) << "part=\"" << part << "\"" << std::endl;
                Value val = part;
                res.first += part;
                res.second = merge(res.second, val);
                count++;
            } else if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                std::pair<std::string, Value> &val = *p;
                res.first += val.first;
                res.second = merge(res.second, val.second);
                count++;
            } else if (auto *p = std::any_cast<std::vector<std::string>>(&a)) {
                std::vector<std::string> &vs = *p;
                res.first = ::stringify(vs);
                res.second = vs;
                count++;
            }
        }
        return res;
    }

    virtual std::any visitWordPart(a4shParser::WordPartContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        if (ctx->WORD()) {
            // exit if, fall down
        } else if (ctx->IO_NUMBER()) {
            // exit if, fall down
        } else if (ctx->VAR_NAME()) { // flat variable expansion, e.g. $HOME
            std::pair<std::string, Value> res;
            const std::string &name = ctx->getText();
            if (!name.empty() && (name[0] == '$')) {
                res.second = shctx.getVariable(name.substr(1));
                res.first = ::stringify(res.second);
            } else {
                res.first = ctx->getText();
                res.second = Value(res.first);
            }
            XOUT(xout_debug) << "res=\"" << res.first << "\"" << std::endl;
            return res;
        } else if (ctx->VAR_SPECIAL()) {
            // exit if, fall down
        } else if (ctx->expandParam()) {
            return visitChildren(ctx);
        } else if (ctx->stringDq()) {
            return visitChildren(ctx);
        } else if (ctx->PATH() || ctx->WILDCARD()) {
            std::pair<std::string, Value> res;
            std::string path = ctx->getText();
            std::vector<std::string> v;
#if 0
            int ret = path_glob(path, v);
#else
            int ret = path_wordexp(path, v);
#endif
            if ((ret == 0) && (v.size() > 0)) {
                size_t count=0;
                for (auto s : v) {
                    XOUT(xout_trace) << std::endl;
                    if (count > 0) res.first += " ";
                    res.first += s;
                    count++;
                }
                res.second = Value(v);
            } else {
                res.first = path;
                res.second = Value(res.first);
            }
            XOUT(xout_debug) << "res=\"" << res.first << "\"" << std::endl;
            return res;
        } else if (auto* terminal = dynamic_cast<antlr4::tree::TerminalNode*>(ctx->children.front())) {
            // ctx->ASSIGNMENT_PREFIX() // this is not an assignment, part of argument string
            // ctx->EQ() // this is not an assignment, part of argument string
            // ctx->LBRACK() ctx->RBRACK() // TODO
            // ctx->STRING_SQ()
            // ctx->IF() ctx->THEN() ctx->ELIF() ctx->ELSE() ctx->FI()
            // ctx->FOR() ctx->IN() ctx->WHILE() ctx->UNTIL() ctx->DO() ctx->DONE()
            // ctx->CASE() ctx->ESAC()
            // ctx->BREAK() ctx->CONTINUE()
            // ctx->FUNCTION()
            XOUT(xout_debug) << "terminal=\"" << terminal->getText() << "\"" << std::endl;
            return terminal->getText();
        }
        XOUT(xout_debug) << "return=\"" << ctx->getText() << "\"" << std::endl;
        return ctx->getText();
    }

    virtual std::any visitExpandParam(a4shParser::ExpandParamContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        size_t count = 0;
        std::string res;
        for (auto *child : ctx->children) {
            std::string param_op;
            std::string param;
            if (auto* terminal = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
                std::string text = terminal->getText();
                XOUT(xout_debug) << "child[" << count << "]=\"" << text << "\"" << std::endl;
                size_t tokenType = terminal->getSymbol()->getType();
                if (tokenType == a4shLexer::PARAM_OP) {
                    param_op = text;
                }
            } else if (auto* item = dynamic_cast<a4shParser::ParamItemContext*>(child)) {
                std::any a = visitParamItem(item);
                std::string s;
                if (auto *p = std::any_cast<std::string>(&a)) {
                    s += *p;
                } else if (auto *p = std::any_cast<::Value>(&a)) {
                    s += ::stringify(*p);
                }
                if (param_op == "#") {
                    res = std::to_string(s.size());
                } else {
                    Value var = shctx.getVariable(s);
                    res = ::stringify(var);
                }
            }
            count++;
        }
        return res;
    }

    virtual std::any visitParamItem(a4shParser::ParamItemContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return ctx->getText();
    }

    virtual std::any visitAssignment(a4shParser::AssignmentContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string var_name;
        std::string var_index;
        std::string var_value;
        if (ctx->var_name) {
            var_name = ctx->var_name->getText();
            var_name = util::rtrimmed(var_name);
            var_name = util::rtrimmed(var_name, "=");
            XOUT(xout_debug) << "var_name=" << var_name << std::endl;
            std::vector<std::string> vs;
            for (auto word : ctx->word()) {
                std::string s;
                std::any a = visitWord(word);
                if (auto *p = std::any_cast<std::string>(&a)) {
                    s = *p;
                } else if (auto *p = std::any_cast<::Value>(&a)) {
                    s = ::stringify(*p);
                }
                vs.push_back(s);
            }
            ::Value rhs(vs);
            shctx.variables[var_name] = rhs;
            return rhs;
        }
#if 0
        if (ctx->lhs) {
            std::string lhs = ctx->lhs->getText();
            XOUT(xout_debug) << "lhs=" << lhs << std::endl;
            if (!lhs.empty()) {
                ::Value rhs = std::any_cast<::Value>(visit(ctx->rhs));
                var_value = ::stringify(rhs);
                XOUT(xout_debug) << "lhs=" << lhs << " rhs=\"" << var_value << "\"" << std::endl;
                shctx.variables[lhs] = rhs;
                return rhs;
            }
        }
        if (ctx->var_index) {
            XOUT(xout_debug) << "var_index=" << ctx->var_index->getText() << std::endl;
            var_index = ctx->var_index->getText();
        }
        if (ctx->argument()) {
            XOUT(xout_debug) << "argument()=" << ctx->argument()->getText() << std::endl;
            var_value = ctx->argument()->getText();
        }
        if (ctx->arrayLiteral()) {
            XOUT(xout_debug) << "arrayLiteral()=" << ctx->arrayLiteral()->getText() << std::endl;
            var_value = ctx->arrayLiteral()->getText();
        }
        if (!var_name.empty()) {
            XOUT(xout_debug) << "var_value=\"" << var_value << "\"" << std::endl;
            shctx.variables[var_name] = var_value;
        }
#endif
        return {};
    }

    virtual std::any visitItem(a4shParser::ItemContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::pair<std::string, Value> res;
        std::vector<std::string> v;
        size_t count=0;
        for (auto child : ctx->children) {
            std::string s = child->getText();
            if (count > 0) res.first += " ";
            res.first += s;
            v.push_back(s);
            count++;
        }
        res.second = Value(v);
        return res;
    }

    virtual std::any visitCsv(a4shParser::CsvContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::pair<std::string, Value> res;
#if 1 // joined comma separated values
        std::string s;
        std::vector<std::string> v;
        for (auto *child : ctx->children) {
            if (auto* terminal = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
                std::string text = terminal->getText();
                size_t tokenType = terminal->getSymbol()->getType();
                (void)tokenType;
                s += text;
                if (v.empty()) v.push_back(text);
                else v.back() += text;
            } else if (auto* item = dynamic_cast<a4shParser::ItemContext*>(child)) {
                std::any a = visitItem(item);
                if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                    std::pair<std::string, Value> &b = *p;
                    s += b.first;
                    XOUT(xout_debug) << "res.b.first=\"" << b.first
                        << "\", second=\"" << stringify(b.second) << "\"" << std::endl;
                    std::vector<std::string> vb = vstringify(b.second);
                    if (v.empty()) {
                        v = vb;
                    }
                    if (!vb.empty()) {
                        v.back() += vb.front();
                    }
                    if (vb.size() > 1) {
                        v.insert(v.end(), vb.begin()+1, vb.end());
                    }
                }
            } else {
                ;
            }
        }
        res.first = s;
        res.second = Value(v);
#endif
#if 0 // split comma separated values
        for (auto child : ctx->item()) {
            std::any a = visitItem(child);
            if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                std::pair<std::string, Value> &val = *p;
                if (!res.first.empty() && !val.first.empty()) {
                    res.first += " ";
                }
                res.first += val.first;
                res.second = merge(res.second, val.second);
            }
        }
#endif
#if 0 // flat string
        std::vector<std::string> v;
        std::string s = ctx->getText();
        res.first = s;
        v.push_back(s);
        res.second = Value(v);
#endif
        return res;
    }

    virtual std::any visitArg(a4shParser::ArgContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::pair<std::string, Value> res;
        std::vector<std::string> v;
#if 0
        if (ctx->flag()) {
            std::string s = ctx->flag()->getText();
            if (!res.first.empty() && !s.empty()) {
                res.first += " ";
            }
            res.first += s;
            v.push_back(s);
        }
        if (ctx->EQ()) {
            std::string s = ctx->EQ()->getText();
            if (!res.first.empty() && !s.empty()) {
                res.first += " ";
            }
            res.first += s;
            v.push_back(s);
        }
        res.second = Value(v);
        if (ctx->csv()) {
            std::any a = visitCsv(ctx->csv());
            if (auto *p = std::any_cast<std::pair<std::string, Value>>(&a)) {
                std::pair<std::string, Value> &val = *p;
                if (!res.first.empty() && !val.first.empty()) {
                    res.first += " ";
                }
                res.first += val.first;
                res.second = merge(res.second, val.second);
            }
        }
#else
        std::string s = ctx->getText();
        res.first += s;
        v.push_back(s);
        res.second = Value(v);
#endif
        return res;
    }

    virtual std::any visitArgument(a4shParser::ArgumentContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
#if 0
        std::pair<std::string, Value> res;
        if (false
                || ctx->PATH()
                || ctx->WILDCARD()
           ) {
            std::string path = ctx->getText();
            std::vector<std::string> v;
#if 0
            int ret = path_glob(path, v);
#else
            int ret = path_wordexp(path, v);
#endif
            if ((ret == 0) && (v.size() > 0)) {
                size_t count=0;
                for (auto s : v) {
                    XOUT(xout_trace) << std::endl;
                    if (count > 0) res.first += " ";
                    res.first += s;
                    count++;
                }
                res.second = Value(v);
            } else {
                res.first = path;
                res.second = Value(res.first);
            }
        } else if (false
                || ctx->ARGOPT_SHORT()
                || ctx->ARGOPT_LONG()
                || ctx->IDENTIFIER()
                || ctx->keyword()
                || ctx->assignment()
                || ctx->XWORD()
           ) {
            res.first = ctx->getText();
            res.second = Value(res.first);
        } else if (ctx->word()) {
            return visitWord(ctx->word());
        } else if (ctx->arg()) {
            return visitArg(ctx->arg());
        } else if (ctx->csv()) {
            return visitCsv(ctx->csv());
        } else if (ctx->INT()) {
            res.first = ctx->INT()->getText();
            res.second = Value(std::stoi(res.first));
        } else if (ctx->variableExpansion()) {
            res.first = ctx->variableExpansion()->getText();
            res.second = Value(res.first);
        } else if (ctx->stringSq()) {
            res.first = std::any_cast<std::string>(visit(ctx->stringSq()));
            res.second = Value(res.first);
        } else if (ctx->stringDq()) {
            res.first = std::any_cast<std::string>(visit(ctx->stringDq()));
            res.second = Value(res.first);
        } else if (ctx->element().size() > 0) {
            std::vector<std::string> v;
            size_t count=0;
            for (auto elementCtx : ctx->element()) {
                XOUT(xout_trace) << std::endl;
                // 各要素（クォート文字列や変数展開）を評価して結合
                std::string s = std::any_cast<std::string>(visit(elementCtx));
                if (count > 0) res.first += " ";
                res.first += s;
                v.push_back(s);
                count++;
            }
            res.second = Value(v);
        }
#else
        std::pair<std::string, Value> res;
        std::vector<std::string> v;
        std::string s = ctx->getText();
        res.first += s;
        v.push_back(s);
        res.second = Value(v);
#endif
        XOUT(xout_debug) << "res=\"" << res.first << "\"" << std::endl;
        return res;
    }

    virtual std::any visitElement(a4shParser::ElementContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string s;
        if (ctx->IDENTIFIER()) {
            s = ctx->getText();
            XOUT(xout_debug) << "IDENTIFIER()=" << s << std::endl;
        } else
        if (ctx->stringSq()) {
            s = ctx->stringSq()->getText();
            // 前後のシングルクォート「'」を削って返す
            s = s.substr(1, s.length() - 2);
            XOUT(xout_debug) << "stringSq()=" << s << std::endl;
        // ... ダブルクォートや変数展開の処理も同様に std::string を返す ...
        } else if (ctx->stringDq()) {
            XOUT(xout_debug) << "stringDq()=" << s << std::endl;
            std::any a = visitChildren(ctx);
            if (auto *p = std::any_cast<std::string>(&a)) {
                s = *p;
            } else if (auto *p = std::any_cast<::Value>(&a)) {
                s = ::stringify(*p);
            }
        } else if (ctx->variableExpansion()) {
            s = stringify(std::any_cast<Value>(visit(ctx->variableExpansion())));
            XOUT(xout_debug) << "variableExpansion()=" << s << std::endl;
        }
        return s;
    }

    virtual std::any visitExprId(a4shParser::ExprIdContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string res = ctx->getText();
        XOUT(xout_debug) << "res=\"" << res << "\"" << std::endl;
        return Value(res);
    }

    virtual std::any visitExprParh(a4shParser::ExprParhContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string res = ctx->getText();
        XOUT(xout_debug) << "res=\"" << res << "\"" << std::endl;
        return Value(res);
    }

    virtual std::any visitExprInt(a4shParser::ExprIntContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return Value(std::stoi(ctx->getText()));
    }

    virtual std::any visitExprStringSq(a4shParser::ExprStringSqContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return Value(std::any_cast<std::string>(visit(ctx->stringSq())));
    }

    virtual std::any visitExprStringDq(a4shParser::ExprStringDqContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return Value(std::any_cast<std::string>(visit(ctx->stringDq())));
    }

    virtual std::any visitExprIntArray(a4shParser::ExprIntArrayContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return ctx->arrayIntList() ? visit(ctx->arrayIntList()) : nullptr;
    }

    virtual std::any visitExprStringArray(a4shParser::ExprStringArrayContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return ctx->arrayStrList() ? visit(ctx->arrayStrList()) : nullptr;
    }

    virtual std::any visitExprVar(a4shParser::ExprVarContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visit(ctx->variableExpansion());
    }

    virtual std::any visitArrayIntList(a4shParser::ArrayIntListContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::vector<int> arr;
        for (auto intNode : ctx->integer()) {
            arr.push_back(std::stoi(intNode->getText()));
        }
        return Value(arr);
    }

    virtual std::any visitArrayStrList(a4shParser::ArrayStrListContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::vector<std::string> arr;
        for (auto strCtx : ctx->stringDq()) {
            arr.push_back(std::any_cast<std::string>(visit(strCtx)));
        }
        return Value(arr);
    }
    virtual std::any visitArrayLiteral(a4shParser::ArrayLiteralContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return {};
    }

    virtual std::any visitStringSq(a4shParser::StringSqContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string res = ctx->getText();
        // 前後のシングルクォート「'」を削って返す
        res = res.substr(1, res.length() - 2);
        XOUT(xout_debug) << "res=\"" << res << "\"" << std::endl;
        return res;
    }

    virtual std::any visitStringDq(a4shParser::StringDqContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string res = "";
#if 0
        for (auto content : ctx->stringDqContent()) {
#if 0
            res += std::any_cast<std::string>(visit(content));
#else
            std::any a = visit(content);
            if (auto *p = std::any_cast<std::string>(&a)) {
                res += *p;
            } else if (auto *p = std::any_cast<::Value>(&a)) {
                res += ::stringify(*p);
            }
#endif
        }
#else
        res = ctx->getText();
#endif
        XOUT(xout_debug) << "res=\"" << res << "\"" << std::endl;
        return res;
    }

#if 0
    virtual std::any visitDqVarEx(a4shParser::DqVarExContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return stringify(std::any_cast<Value>(visit(ctx->variableExpansion())));
    }

    virtual std::any visitDqStrChunk(a4shParser::DqStrChunkContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return ctx->getText(); // Eliminate loops and concatenate nested text
    }

    virtual std::any visitDqEscape(a4shParser::DqEscapeContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string rawEscape = ctx->DQ_ESCAPED()->getText(); // ex: "\$", "\"", ..

        // eliminate heading back-slash, return 2nd raw character
        if (rawEscape.size() >= 2) {
            return std::string(1, rawEscape[1]);
        }
        return rawEscape;
    }
#endif

    virtual std::any visitVeSimple(a4shParser::VeSimpleContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return shctx.getVariable(ctx->id->getText());
    }

    virtual std::any visitVeBraced(a4shParser::VeBracedContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return shctx.getVariable(ctx->id->getText());
    }

    virtual std::any visitVeArray(a4shParser::VeArrayContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string name = ctx->id->getText();
        std::string idxStr = ctx->idx->getText();
        Value var = shctx.getVariable(name);

        if (idxStr == "@" || idxStr == "*") return var;

        int idx = std::stoi(idxStr);
        return std::visit([idx](auto&& arg) -> Value {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::vector<int>> || std::is_same_v<T, std::vector<std::string>>) {
                if (idx >= 0 && idx < static_cast<int>(arg.size())) {
                    return Value(arg[idx]);
                }
            }
            return Value(0);
        }, var);
    }

    virtual std::any visitVeArrayLength(a4shParser::VeArrayLengthContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        Value var = shctx.getVariable(ctx->id->getText());
        return Value(std::visit([](auto&& arg) -> int {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::vector<int>> || std::is_same_v<T, std::vector<std::string>>) {
                return static_cast<int>(arg.size());
            }
            return 1;
        }, var));
    }

    virtual std::any visitVeSpecial(a4shParser::VeSpecialContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string name = ctx->getText();
        XOUT(xout_debug) << "name=\"" << name << "\"" << std::endl;

        if (ctx->SVPOS()) {          // '$'[0-9]+
            const char* start = name.data() + 1;
            const char* end = name.data() + name.size();
            int index = 0;

            // パース実行
            auto [ptr, ec] = std::from_chars(start, end, index);

            // エラーがなく(ec == std::errc{})、かつ文字列の最後まで読み切れたか(ptr == end)
            if (ec == std::errc{} && ptr == end) {
                if ((index >= 0) && (index < program_argc)) {
                    return Value(program_argv[index]);
                }
            }
        } else if (ctx->SVNUM()) {   // '$#'
            return Value(program_argc-1);
        } else if (ctx->SVALL()) {   // '$@'
            std::string s;
            for (int i=1; i<program_argc; i++) {
                if (i>1) s += " ";
                if (ctx->SVALL()) {
                    s += program_argv[i];
                }
            }
            return Value(s);
        } else if (ctx->SVWILD()) { // '$*'
            std::string s;
            for (int i=1; i<program_argc; i++) {
                if (i>1) s += " ";
                s += program_argv[i];
            }
            return Value(s);
        } else if (ctx->SVSTAT()) { // '$?'
            return Value(shctx.exit_status);
        } else if (ctx->SVPID()) {   // '$$'
            pid_t pid = ::getpid();
            return Value(pid);
        } else if (ctx->SVBGPID()) { // '$!'
            return Value("NOTSUP");
        } else if (ctx->SVOPT()) {   // '$-'
            return Value("NOTSUP");
        } else if (ctx->SVARG()) {   // '$_'
            return Value("NOTSUP");
        }
        return Value(0);
    }

    virtual std::any visitStrText(a4shParser::StrTextContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitCmdCompound(a4shParser::CmdCompoundContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitClauseWhile(a4shParser::ClauseWhileContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitClauseUntil(a4shParser::ClauseUntilContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitClauseIf(a4shParser::ClauseIfContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitClauseFor(a4shParser::ClauseForContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitClauseCase(a4shParser::ClauseCaseContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitCaseItem(a4shParser::CaseItemContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitSubshell(a4shParser::SubshellContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::any a;
        pid_t pgid = getpgrp();
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            return -1;
        } else if (pid == 0) {
            // child process
            setpgid(0, 0);
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            a = visitListCompoundEx(ctx->listCompound(), false);
            exit(WEXITSTATUS(shctx.exit_status));
            return a;
        } else {
            // parent process
            setpgid(pid, pid);
            tcsetpgrp(STDIN_FILENO, pid);

            // wait child
            int status;
            // To catch Ctrl-Z, we must use waitpid(2) instead of wait(2)
            // wait(&status);
            waitpid(pid, &status, WUNTRACED);

            shctx.exit_status = status;
            tcsetpgrp(STDIN_FILENO, pgid);
            return status;
        }
        return 0;
    }

    virtual std::any visitGroupBrace(a4shParser::GroupBraceContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitCmdArith(a4shParser::CmdArithContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitDefFunction(a4shParser::DefFunctionContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitStmtLoopCtrl(a4shParser::StmtLoopCtrlContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitStmtPrint(a4shParser::StmtPrintContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        std::string s;
        size_t count = 0;
        for (auto *pCtx : ctx->expr()) {
            ::Value val = std::any_cast<::Value>(visit(pCtx));
            std::string val_str = ::stringify(val);
            if (!val_str.empty()) {
                if (count > 0) s += " ";
                s += val_str;
                count++;
            }
        }
        if (!s.empty()) {
            std::cout << s << std::endl;
        }
        return nullptr;
    }

    virtual std::any visitBlank(a4shParser::BlankContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitEol(a4shParser::EolContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitListNewline(a4shParser::ListNewlineContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }

    virtual std::any visitSeparator(a4shParser::SeparatorContext *ctx) override {
        XOUT(xout_trace) << "\"" << ctx->getText() << "\"" << std::endl;
        return visitChildren(ctx);
    }


};

}; // namespace a4sh

#endif // ASTVISITOR_HPP
