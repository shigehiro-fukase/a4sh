#pragma once
#ifndef VALUE_HPP
#define VALUE_HPP

#include <variant>
#include <string>
#include <vector>
#include <type_traits>

enum class ValueIndex {
    None = 0,
    Int = 1,
    String = 2,
    IntArray = 3,
    StringArray = 4,
    Alias = 5,
    Function = 6,
};
struct alias { std::string value; };
struct function { std::string value; };
using Value = std::variant<
    std::monostate
    , int
    , std::string
    , std::vector<int>
    , std::vector<std::string>
    , struct alias
    , struct function
>;

// ラムダ式をオーバーロードするためのヘルパー
template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>;
static inline std::string get_type_name(const Value& v) {
    return std::visit(overloaded {
      [](std::monostate)            { return "none"; }
    , [](int)                       { return "int"; }
    , [](std::string)               { return "string"; }
    , [](std::vector<int>)          { return "intArray"; }
    , [](std::vector<std::string>)  { return "stringArray"; }
    , [](struct alias)              { return "alias"; }
    , [](struct function)           { return "function"; }
    }, v);
}

// Value型を文字列に変換する（print用・展開用）
static inline std::string stringify(const Value& val) {
    return std::visit([](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, int>) {
            return std::to_string(arg);
        } else if constexpr (std::is_same_v<T, std::string>) {
            return arg;
        } else if constexpr ((std::is_same_v<T, std::vector<int>>)
                || (std::is_same_v<T, std::vector<std::string>>)) {
            // 配列の場合はスペース区切りで結合（シェルスクリプト風）
            std::ostringstream oss;
            for (size_t i = 0; i < arg.size(); ++i) {
                if (i > 0) oss << " ";
                oss << arg[i];
            }
            return oss.str();
        } else if constexpr (std::is_same_v<T, struct alias>) {
            return arg.value;
        } else if constexpr (std::is_same_v<T, struct function>) {
            return arg.value;
        } else {
            return {};
        }
    }, val);
}

// Value型を std::vector<std::string> に変換する（引数用）
static inline std::vector<std::string> vstringify(const Value& val) {
    return std::visit([](auto&& arg) -> std::vector<std::string> {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, int>) {
            return std::vector<std::string> { std::to_string(arg) };
        } else if constexpr (std::is_same_v<T, std::string>) {
            return std::vector<std::string> { arg };
        } else if constexpr (std::is_same_v<T, std::vector<int>>) {
            std::vector<std::string> v;
            for (auto a : arg) {
                v.push_back(std::to_string(a));
            }
            return v;
        } else if constexpr (std::is_same_v<T, std::vector<std::string>>) {
            std::vector<std::string> v;
            for (auto a : arg) {
                v.push_back(a);
            }
            return v;
        } else if constexpr (std::is_same_v<T, struct alias>) {
            return std::vector<std::string> { arg.value };
        } else if constexpr (std::is_same_v<T, struct function>) {
            return std::vector<std::string> { arg.value };
        } else {
            return std::vector<std::string> { };
        }
    }, val);
}

static inline Value merge(const Value& v1, const Value& v2) {
    if (std::holds_alternative<std::monostate>(v1)) {
        return v2;
    }
    return std::visit(overloaded {
        // 両方が int の場合
        [](const int& a, const int& b) -> Value {
            int result = a + b;
            return result;
        },
        // 両方が std::string の場合
        [](const std::string& a, const std::string& b) -> Value {
            std::string result = a + b;
            return result;
        },
        // 両方が std::vector<std::string> の場合
        [](const std::vector<std::string>& a, const std::vector<std::string>& b) -> Value {
            std::vector<std::string> result = a;
            result.insert(result.end(), b.begin(), b.end());
            return result;
        },
        // それ以外の組み合わせ
        [](const auto& a, const auto& b) -> Value {
            std::vector<std::string> result = vstringify(a);
            std::vector<std::string> vb = vstringify(b);
            result.insert(result.end(), vb.begin(), vb.end());
            return result;
        }
    }, v1, v2);
}

#endif // VALUE_HPP

