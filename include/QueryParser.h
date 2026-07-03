#pragma once

#include "Indexer.h"

#include <string>
#include <vector>

namespace mse {

/**
 * Query types supported by the engine.
 */
enum class QueryType {
    Single,  // single keyword
    AND,     // all terms must be present
    OR,      // any term must be present
    Phrase   // exact contiguous sequence of words (quoted input)
};

/**
 * Parsed representation of a user query.
 */
struct ParsedQuery {
    QueryType                type  = QueryType::Single;
    std::vector<std::string> terms;   // normalized tokens
    std::string              raw;     // original user string
};

/**
 * QueryParser takes a raw user input string and produces a ParsedQuery.
 *
 * Syntax rules:
 *   - "hello world"           → Phrase query
 *   - hello AND world         → AND query  (case-insensitive AND keyword)
 *   - hello OR world          → OR query   (case-insensitive OR keyword)
 *   - hello                   → Single query
 *
 * Terms are normalized through TextNormalizer before returning.
 */
class QueryParser {
public:
    explicit QueryParser(TextNormalizer normalizer = {});

    /**
     * Parse a raw query string.
     * Returns a ParsedQuery with empty terms if the input is blank or
     * reduces to nothing after normalization.
     */
    [[nodiscard]] ParsedQuery parse(const std::string& rawQuery) const;

private:
    TextNormalizer m_normalizer;
};

} // namespace mse
