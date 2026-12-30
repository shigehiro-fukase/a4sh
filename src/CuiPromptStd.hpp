#pragma once

#include "CuiPrompt.hpp"

namespace CuiPrompt {

class CuiPromptStd : public CuiPrompt::CuiPromptInterface {
public:
    CuiPromptStd() : CuiPrompt::CuiPromptInterface() {
        this->lib_name = "libstdc++";
    };
    ~CuiPromptStd() {};
    void Execute(const CuiPrompt::CuiPromptData& data) override { (void)data; };
public:
    int init(const char *dict_file, const char *hist_file) override;
    int end(void) override;
    int get_line(std::string &s) override;
    int history_add(const std::string &input) override;
    int history_save(void) override;
    int usage(bool detail_hist, bool detail_dict) override;
};

}; // namespace CuiPrompt

