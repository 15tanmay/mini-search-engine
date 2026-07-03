#pragma once

#include "Indexer.h"

#include <string>
#include <vector>

namespace mse {

/**
 * A single ranked search result returned to the caller.
 */
struct SearchResult {
    Document::DocId docId      = 0;
    std::string     docName;
    uint32_t        termFreq   = 0;   // raw count of the (first) query term in this doc
    double          score      = 0.0; // TF-IDF score (higher = more relevant)
};

/**
 * Ranker computes TF-IDF scores.
 *
 * TF  = (term frequency in doc) / (total tokens in doc)    [log-normalized optional]
 * IDF = log10( N / df(t) ) + 1   where N = num docs, df = docs containing term
 *
 * For multi-term queries the scores are summed per document.
 *
 * Time Complexity:
 *   - rankSingleTerm:  O(D_t) where D_t = number of docs containing the term
 *   - rankMultiTerm:   O(sum of D_t for each term)
 */
class Ranker {
public:
    explicit Ranker(const Indexer& indexer);

    /**
     * Rank documents for a single term.
     * Returns results sorted by descending TF-IDF score.
     */
    [[nodiscard]] std::vector<SearchResult> rankSingleTerm(const std::string& term) const;

    /**
     * Rank documents for a set of terms (used for AND/OR queries).
     * docIds restricts scoring to a specific subset (empty = all docs containing any term).
     */
    [[nodiscard]] std::vector<SearchResult> rankTerms(
        const std::vector<std::string>& terms,
        const std::vector<Document::DocId>& docIds
    ) const;

private:
    [[nodiscard]] double computeTF(uint32_t termFreq, uint32_t docLength) const;
    [[nodiscard]] double computeIDF(size_t docFreq)                        const;
    [[nodiscard]] double tfidf(uint32_t termFreq, uint32_t docLength, size_t docFreq) const;

    const Indexer& m_indexer;
};

} // namespace mse
