#pragma once

#include <replxx.hxx>

#include "CuiPrompt.hpp"

namespace CuiPrompt {

class CuiPromptReplxx : public CuiPrompt::CuiPromptInterface {
public:
    CuiPromptReplxx();
    ~CuiPromptReplxx() {}
    void Execute(const CuiPrompt::CuiPromptData& data) override { (void)data; };
public:
    int init(const char *dict_file, const char *hist_file) override;
    int end(void) override;
    int get_line(std::string &s) override;
    int history_add(const std::string &input) override;
    int history_save(void) override;
    int usage(bool detail_hist, bool detail_dict) override;

    replxx::Replxx rx;

    // 終了理由を追跡するための列挙型
    enum class ExitReason {
        NONE,
        CTRL_C,
        CTRL_D
    };
    ExitReason exitReason = ExitReason::NONE;
};

}; // namespace CuiPrompt

