#pragma once

#include "rapidjson/document.h"

#include <cstddef>
#include <set>
#include <string>

// 配表加载器共用的几条严格规则：字段必须恰好齐全、文字按字符计数、不含首尾空格和控制字符。
// 手记文字（MonsterCodex）和评级（StarRating）都按这里的口径拒绝坏数据。
namespace config_json
{
inline bool fail(std::string* error, const std::string& message)
{
    if (error) *error = message;
    return false;
}

// 按字符（不是字节）计数；UTF-8 的后续字节以 10 开头。
inline std::size_t characters(const std::string& text)
{
    std::size_t count = 0;
    for (const unsigned char byte : text)
        if ((byte & 0xC0) != 0x80) ++count;
    return count;
}

// 读一个字符串成员：1 至 limit 个字符，首尾无空格，没有换行等控制字符。
inline bool validText(const rapidjson::Value& object, const char* key, std::size_t limit, std::string& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsString()) return false;
    std::string text(member->value.GetString(), member->value.GetStringLength());
    const auto count = characters(text);
    if (count == 0 || count > limit) return false;
    if (text.front() == ' ' || text.back() == ' ') return false;
    for (const unsigned char byte : text)
        if (byte < 0x20 || byte == 0x7F) return false;
    output = std::move(text);
    return true;
}

// 对象必须恰好含有 allowed 里的成员，多一个或少一个都算损坏，避免写错字段名却悄悄用默认值。
inline bool exactMembers(const rapidjson::Value& object, const std::set<std::string>& allowed)
{
    if (!object.IsObject() || object.MemberCount() != allowed.size()) return false;
    for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it)
        if (!allowed.count(it->name.GetString())) return false;
    return true;
}
}  // namespace config_json
