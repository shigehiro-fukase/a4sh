#include "ShellContext.hpp"
#include "AstVisitor.hpp"

namespace a4sh {

int ShellContext::exec_source(const std::string &code, const std::vector<std::string>& args) {
    int status = 0;
    AstVisitor av(*this);
    av.parse(code);
    if (g_opts.x_sexpr) {
        std::cout << av.toStringTree() << std::endl;
    }
    std::any a = av.visit(av.parse_tree);
    if (a.has_value()) {
        if (auto p = std::any_cast<int>(&a)) {
            status = *p;
        }
    }
    return status;
}

}; // namespace a4sh

