#pragma once
#ifndef REPLERRORLISTENER_HPP
#define REPLERRORLISTENER_HPP

#include <stdint.h>
#include <string>

#include "antlr4-runtime.h"
#include "a4shLexer.h"
#include "a4shParser.h"

#include "InputOutput.hpp"

namespace a4sh {

// Custom error listener for REPL (Read-Eval-Print-Loop)
class ReplErrorListener : public antlr4::BaseErrorListener {
private:
    bool missingMoreInput = false;
    bool otherErrors = false;
    std::string errorMessage = "";

public:
    void syntaxError(antlr4::Recognizer *recognizer, 
                     antlr4::Token *offendingSymbol,
                     size_t line, 
                     size_t charPositionInLine,
                     const std::string &msg, 
                     std::exception_ptr e) override {
        
        // Offending symbol is the EOF (End Of File), input must be continued
        if (offendingSymbol != nullptr && offendingSymbol->getType() == antlr4::Token::EOF) {
            XOUT(xout_trace) << "offendingSymbol is EOF" << std::endl;
            missingMoreInput = true;
            return;
        }

        XOUT(xout_trace) << "\"" << msg << "\"" << std::endl;

        // Determine if the error is caused by EOF (such as a missing closing element)
        // based on the message content.
        if (msg.find("missing") != std::string::npos || 
            msg.find("<EOF>") != std::string::npos || 
            msg.find("EOF") != std::string::npos) {
            missingMoreInput = true;
        } else {
            // non-EOF, typo, syntax error
            otherErrors = true;
            errorMessage = msg + " (at line " + std::to_string(line) + ":" + std::to_string(charPositionInLine) + ")";
        }
    }

    bool isMissingMoreInput() const { return missingMoreInput; }
    bool hasOtherErrors() const { return otherErrors; }
    std::string getErrorMessage() const { return errorMessage; }
};

// Check syntax errors
static inline void parseCheck(const std::string &inputText, ReplErrorListener &errorListener) {
    XOUT(xout_trace) << "inputText=\"" << inputText << "\"" << std::endl;

    antlr4::ANTLRInputStream input(inputText);
    a4shLexer lexer(&input);
    antlr4::CommonTokenStream tokens(&lexer);
    a4shParser parser(&tokens);

    // Remove default error output
    lexer.removeErrorListeners();
    parser.removeErrorListeners();

    // Register custom listener
    parser.addErrorListener(&errorListener);

    // Parse root rule
    parser.prog();
}

}; // namespace a4sh

#endif // REPLERRORLISTENER_HPP
