#include "Ranker.h"

#include <cmath>
#include <algorithm>
#include <unordered_map>

namespace mse {

Ranker::Ranker(const Indexer& indexer)
    : m_indexer(indexer)
{}

std::vector<SearchResult> Ranker::rankSingleTerm(const std::string& term) const {
    const PostingMap* postings = m_indexer.getPostings(term);
    if (!postings || postings->empty()) return {};

    const size_t docFreq     = postings->size();

    std::vector<SearchResult> results;
    results.reserve(postings->size());

    for (const auto& [docId, posting] : *postings) {
        const Document* doc = m_indexer.getDocument(docId);
        if (!doc) continue;

        SearchResult r;
        r.docId    = docId;
        r.docName  = doc->name();
        r.termFreq = posting.frequency;
        r.score    = tfidf(posting.frequency, doc->termCount(), docFreq);
        results.push_back(std::move(r));
    }

    std::sort(results.begin(), results.end(),
              [](const SearchResult& a, const SearchResult& b) {
                  return a.score > b.score;
              });

    return results;
}

std::vector<SearchResult> Ranker::rankTerms(
    const std::vector<std::string>& terms,
    const std::vector<Document::DocId>& docIds) const
{
    // Accumulate TF-IDF score per document across all terms
    std::unordered_map<Document::DocId, double> scoreMap;
    std::unordered_map<Document::DocId, uint32_t> freqMap;

    for (const std::string& term : terms) {
        const PostingMap* postings = m_indexer.getPostings(term);
        if (!postings) continue;

        const size_t docFreq = postings->size();

        for (Document::DocId id : docIds) {
            auto it = postings->find(id);
            if (it == postings->end()) continue;

            const Document* doc = m_indexer.getDocument(id);
            if (!doc) continue;

            scoreMap[id] += tfidf(it->second.frequency, doc->termCount(), docFreq);
            freqMap[id]  += it->second.frequency;
        }
    }

    std::vector<SearchResult> results;
    results.reserve(scoreMap.size());

    for (const auto& [docId, score] : scoreMap) {
        const Document* doc = m_indexer.getDocument(docId);
        if (!doc) continue;

        SearchResult r;
        r.docId    = docId;
        r.docName  = doc->name();
        r.termFreq = freqMap.count(docId) ? freqMap.at(docId) : 0;
        r.score    = score;
        results.push_back(std::move(r));
    }

    std::sort(results.begin(), results.end(),
              [](const SearchResult& a, const SearchResult& b) {
                  return a.score > b.score;
              });

    return results;
}

double Ranker::computeTF(uint32_t termFreq, uint32_t docLength) const {
    if (docLength == 0) return 0.0;
    // Logarithmic TF to dampen large frequency differences
    return (1.0 + std::log10(static_cast<double>(termFreq)));
}

double Ranker::computeIDF(size_t docFreq) const {
    const size_t N = m_indexer.documents().size();
    if (N == 0 || docFreq == 0) return 0.0;
    // Smooth IDF: log10(N / df) + 1
    return std::log10(static_cast<double>(N) / static_cast<double>(docFreq)) + 1.0;
}

double Ranker::tfidf(uint32_t termFreq, uint32_t docLength, size_t docFreq) const {
    return computeTF(termFreq, docLength) * computeIDF(docFreq);
}

} // namespace mse
