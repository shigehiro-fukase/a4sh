#include "CuiPrompt.hpp"
#include "CuiPromptLibedit.hpp"
#include "CuiPromptLinenoise.hpp"
#include "CuiPromptReplxx.hpp"
#include "CuiPromptStd.hpp"

namespace CuiPrompt {

std::unique_ptr<CuiPromptInterface> CreateLibrary(LibraryType type) {
    switch (type) {
        case LibraryType::LibStd:       return std::make_unique<CuiPromptStd>();
        case LibraryType::LibEdit:      return std::make_unique<CuiPromptLibedit>();
        case LibraryType::LibLinenoise: return std::make_unique<CuiPromptLinenoise>();
        case LibraryType::LibReplxx:    return std::make_unique<CuiPromptReplxx>();
        default: break;
    }
    return nullptr;
}

}; // namespace CuiPrompt
