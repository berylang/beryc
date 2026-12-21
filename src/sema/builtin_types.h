#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct BuiltinMember {
    std::string returnType;
    std::vector<std::string> paramTypes;
    bool storesElement = false;
};

struct BuiltinTypeInfo {
    size_t arity;
    std::unordered_map<std::string, BuiltinMember> methods;
    std::unordered_map<std::string, std::string> properties;
};

inline  const std::unordered_set<std::string> PRIMITIVE_TYPE_NAMES = {"int", "bigint", "float", "double", "bool", "char", "string"};

inline const std::unordered_map<std::string, BuiltinTypeInfo> BUILTIN_TYPES = {
    {
        "stack", {
            1, 
            {
                {"push", {"", {"{T}"}, true}},
                {"clear", {"", {}}},
                {"len", {"int", {}}},
                {"pop", {"{T}", {}}}
            }, 
            {
                {"top", "{T}"}, 
                {"isEmpty", "bool"}
            }
        }
    },
    {
        "queue",{
            1,
            {
                {"enqueue",{"", {"{T}"}, true}},
                {"dequeue",{"{T}",{}}},
                {"clear",{"",{}}},
                {"len",{"int",{}}}
            },
            {
                {"front","{T}"},
                {"isEmpty","bool"}
            }
        }
    },
    {
        "linkedlist", {
            1,
            {
                {"addFirst", {"", {"{T}"}, true}},
                {"addLast", {"", {"{T}"}, true}},
                {"insert", {"", {"int", "{T}"}, true}},
                {"setAt", {"", {"int", "{T}"}, true}},
                {"get", {"{T}", {"int"}}},
                {"removeAt", {"{T}", {"int"}}},
                {"removeValue", {"bool", {"{T}"}}},
                {"contains", {"bool", {"{T}"}}},
                {"indexOf", {"int", {"{T}"}}},
                {"reverse", {"", {}}},
                {"clear", {"", {}}},
                {"len", {"int", {}}}
            },
            {
                {"first", "{T}"},
                {"last", "{T}"},
                {"isEmpty", "bool"}
            }
        }
    },
};

inline std::string makeBuiltinTypeName(std::string& name, const std::vector<std::string>& args) {
    std::string result = name + "<";
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) result += ",";
        result += args[i];
    }
    return result + ">";
}

inline bool parseBuiltinType(const std::string& type, std::string& name, std::vector<std::string>& args) {
    if (type.empty() || type.back() != '>') return false;
    size_t open = type.find('<');
    if (open==std::string::npos) return false;

    std::string base = type.substr(0, open);
    if (BUILTIN_TYPES.count(base) == 0) return false;

    std::vector<std::string> parsed;
    std::string current;
    int depth = 0;

    for (size_t i = open + 1; i+1 < type.size(); ++i) {
        char c = type[i];
        if (c == '<') depth++;
        if (c == '>') depth--;
        if (c==',' && depth==0) {
            parsed.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }

    parsed.push_back(current);
    name = base;
    args = parsed;
    return true;
}

inline std::string substitueTypeArg(const std::string& type, const std::vector<std::string>& args) {
    if (type == "{T}" && !args.empty()) return args[0];
    return type;
}