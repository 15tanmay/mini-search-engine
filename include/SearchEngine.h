#pragma once

#include "Indexer.h"
#include "Ranker.h"
#include "QueryParser.h"

#include <string>
#include <vector>

namespace mse {

/**
 * SearchEngine is the top-level coordinator.
 *
 * Responsibilities:
 *   - Execute single / AND / OR / phrase searches via the Indexer
 *   - Delegate scoring to the Ranker
 *   - Provide autocomplete via the Trie
 *   - Surface error messages rather than throwing to the CLI layer
 */
class SearchEngine {
public:
    explicit SearchEngine(const Indexer& indexer);

    /**
     * Execute a parsed query.
     * Returns a sorted list of SearchResults (best first).
     * Returns an empty vector if no results or the query is invalid.
     */
    [[nodiscard]] std::vector<SearchResult> search(const ParsedQuery& query) const;

    /**
     * Autocomplete: returns up to maxResults words starting with prefix.
     */
    [[nodiscard]] std::vector<std::string> autocomplete(
        const std::string& prefix,
        size_t maxResults = 10
    ) const;

private:
    /** Intersect posting lists for AND query. */
    [[nodiscard]] std::vector<Document::DocId> intersectTerms(
        const std::vector<std::string>& terms
    ) const;

    /** Union posting lists for OR query. */
    [[nodiscard]] std::vector<Document::DocId> unionTerms(
        const std::vector<std::string>& terms
    ) const;

    /** Returns docIds where the phrase appears as a contiguous sequence. */
    [[nodiscard]] std::vector<Document::DocId> phraseSearch(
        const std::vector<std::string>& terms
    ) const;

    const Indexer& m_indexer;
    Ranker         m_ranker;
};

} // namespace mse
