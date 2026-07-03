#include "QueryParser.h"

#include <sstream>
#include <algorithm>
#include <cctype>

namespace mse {

QueryParser::QueryParser(TextNormalizer normalizer)
    : m_normalizer(std::move(normalizer))
{}

ParsedQuery QueryParser::parse(const std::string& rawQuery) const {
    ParsedQuery result;
    result.raw = rawQuery;

    std::string trimmed = rawQuery;
    // Trim leading/trailing whitespace
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    trimmed.erase(trimmed.begin(), std::find_if(trimmed.begin(), trimmed.end(), notSpace));
    trimmed.erase(std::find_if(trimmed.rbegin(), trimmed.rend(), notSpace).base(), trimmed.end());

    if (trimmed.empty()) return result;

    // ── Phrase query: starts and ends with double-quote ────────────────────
    if (trimmed.size() >= 2 &&
        trimmed.front() == '"' &&
        trimmed.back()  == '"') {

        std::string inner = trimmed.substr(1, trimmed.size() - 2);
        result.terms = m_normalizer.normalizeAndTokenize(inner);
        result.type  = result.terms.size() == 1 ? QueryType::Single : QueryType::Phrase;
        return result;
    }

    // ── AND / OR detection ─────────────────────────────────────────────────
    // Tokenize on whitespace first, then look for AND/OR keywords
    std::vector<std::string> rawTokens;
    {
        std::istringstream stream(trimmed);
        std::string tok;
        while (stream >> tok) rawTokens.push_back(tok);
    }

    // Check if any raw token is exactly "AND" or "OR" (uppercase, per convention)
    bool hasAND = false, hasOR = false;
    std::vector<std::string> termTokens;

    for (const auto& tok : rawTokens) {
        std::string upper = tok;
        std::transform(upper.begin(), upper.end(), upper.begin(),
                       [](unsigned char c) { return std::toupper(c); });

        if (upper == "AND") {
            hasAND = true;
        } else if (upper == "OR") {
            hasOR  = true;
        } else {
            std::string normalized = m_normalizer.normalizeWord(tok);
            if (!normalized.empty()) {
                termTokens.push_back(std::move(normalized));
            }
        }
    }

    result.terms = std::move(termTokens);

    if (result.terms.empty()) return result;

    if (result.terms.size() == 1) {
        result.type = QueryType::Single;
    } else if (hasAND) {
        result.type = QueryType::AND;
    } else if (hasOR) {
        result.type = QueryType::OR;
    } else {
        // No operator keyword: treat multiple words as AND by default
        result.type = QueryType::AND;
    }

    return result;
}

} // namespace mse
