#pragma once

#include "Indexer.h"

#include <string>
#include <vector>

namespace mse {

/**
 * Corpus-level statistics derived from the Indexer.
 */
struct CorpusStats {
    size_t                              totalDocuments    = 0;
    size_t                              vocabularySize    = 0;
    double                              avgDocumentLength = 0.0; // average token count
    std::vector<std::pair<std::string, uint32_t>> topTerms; // (term, corpus_frequency) sorted desc
};

/**
 * Statistics computes and formats corpus analytics.
 * It is read-only with respect to the Indexer.
 */
class Statistics {
public:
    explicit Statistics(const Indexer& indexer);

    /**
     * Compute and return a CorpusStats snapshot.
     * O(V) where V = vocabulary size.
     */
    [[nodiscard]] CorpusStats compute(size_t topN = 10) const;

    /**
     * Print a formatted statistics report to stdout.
     */
    void printReport(size_t topN = 10) const;

private:
    const Indexer& m_indexer;
};

} // namespace mse
