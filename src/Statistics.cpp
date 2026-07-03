#include "Statistics.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace mse {

Statistics::Statistics(const Indexer& indexer)
    : m_indexer(indexer)
{}

CorpusStats Statistics::compute(size_t topN) const {
    CorpusStats stats;
    stats.totalDocuments = m_indexer.documents().size();
    stats.vocabularySize = m_indexer.vocabularySize();

    if (stats.totalDocuments == 0) return stats;

    // Average document length
    uint64_t totalTokens = 0;
    for (const auto& doc : m_indexer.documents()) {
        totalTokens += doc.termCount();
    }
    stats.avgDocumentLength = static_cast<double>(totalTokens) /
                              static_cast<double>(stats.totalDocuments);

    // Compute corpus-level frequency per term (sum over all docs)
    // O(V * D_avg)
    std::vector<std::pair<std::string, uint32_t>> termFreqs;
    termFreqs.reserve(m_indexer.invertedIndex().size());

    for (const auto& [term, postings] : m_indexer.invertedIndex()) {
        uint32_t total = 0;
        for (const auto& [docId, posting] : postings) {
            total += posting.frequency;
        }
        termFreqs.emplace_back(term, total);
    }

    // Partial sort: top-N by frequency - O(V log N)
    size_t n = std::min(topN, termFreqs.size());
    std::partial_sort(termFreqs.begin(),
                      termFreqs.begin() + static_cast<ptrdiff_t>(n),
                      termFreqs.end(),
                      [](const auto& a, const auto& b) {
                          return a.second > b.second;
                      });

    stats.topTerms.assign(termFreqs.begin(), termFreqs.begin() + static_cast<ptrdiff_t>(n));
    return stats;
}

void Statistics::printReport(size_t topN) const {
    CorpusStats stats = compute(topN);

    std::cout << "\n";
    std::cout << "+-----------------------------------------+\n";
    std::cout << "|           CORPUS STATISTICS             |\n";
    std::cout << "+-----------------------------------------+\n";
    std::cout << "|  Total Documents   : " << std::setw(18) << stats.totalDocuments << " |\n";
    std::cout << "|  Vocabulary Size   : " << std::setw(18) << stats.vocabularySize  << " |\n";
    std::cout << "|  Avg Doc Length    : " << std::setw(15) << std::fixed
              << std::setprecision(2) << stats.avgDocumentLength << " toks |\n";
    std::cout << "+-----------------------------------------+\n";
    std::cout << "|  Top " << std::setw(2) << topN << " Most Frequent Terms:          |\n";
    std::cout << "+--------------------------+--------------+\n";
    std::cout << "|  Term                    |  Freq        |\n";
    std::cout << "+--------------------------+--------------+\n";

    for (const auto& [term, freq] : stats.topTerms) {
        std::cout << "|  " << std::left << std::setw(24) << term
                  << "|  " << std::right << std::setw(10) << freq << "  |\n";
    }

    std::cout << "+--------------------------+--------------+\n";
}

} // namespace mse
