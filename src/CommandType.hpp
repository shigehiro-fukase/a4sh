#pragma once
#ifndef COMMANDTYPE_HPP
#define COMMANDTYPE_HPP

namespace a4sh {

    enum class CommandType {
        None,
        Keyword,
        Alias,
        Builtin,
        File,
    };

}; // namespace a4sh

#endif // COMMANDTYPE_HPP
