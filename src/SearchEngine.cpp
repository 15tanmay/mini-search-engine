#include "SearchEngine.h"

#include <unordered_set>
#include <algorithm>

namespace mse {

SearchEngine::SearchEngine(const Indexer& indexer)
    : m_indexer(indexer)
    , m_ranker(indexer)
{}

std::vector<SearchResult> SearchEngine::search(const ParsedQuery& query) const {
    if (query.terms.empty()) return {};

    switch (query.type) {
        case QueryType::Single: {
            return m_ranker.rankSingleTerm(query.terms[0]);
        }

        case QueryType::AND: {
            auto docIds = intersectTerms(query.terms);
            if (docIds.empty()) return {};
            return m_ranker.rankTerms(query.terms, docIds);
        }

        case QueryType::OR: {
            auto docIds = unionTerms(query.terms);
            if (docIds.empty()) return {};
            return m_ranker.rankTerms(query.terms, docIds);
        }

        case QueryType::Phrase: {
            auto docIds = phraseSearch(query.terms);
            if (docIds.empty()) return {};
            return m_ranker.rankTerms(query.terms, docIds);
        }
    }

    return {};
}

std::vector<std::string> SearchEngine::autocomplete(const std::string& prefix,
                                                      size_t maxResults) const {
    if (prefix.empty()) return {};
    return m_indexer.trie().autocomplete(prefix, maxResults);
}

std::vector<Document::DocId> SearchEngine::intersectTerms(
    const std::vector<std::string>& terms) const
{
    if (terms.empty()) return {};

    // Start with the term that has the smallest posting list (optimization)
    const PostingMap* smallest = nullptr;
    for (const auto& term : terms) {
        const PostingMap* pm = m_indexer.getPostings(term);
        if (!pm) return {};   // AND: missing term → no results
        if (!smallest || pm->size() < smallest->size()) {
            smallest = pm;
        }
    }

    std::vector<Document::DocId> result;
    for (const auto& [docId, _] : *smallest) {
        bool inAll = true;
        for (const auto& term : terms) {
            const PostingMap* pm = m_indexer.getPostings(term);
            if (!pm || pm->find(docId) == pm->end()) {
                inAll = false;
                break;
            }
        }
        if (inAll) result.push_back(docId);
    }

    return result;
}

std::vector<Document::DocId> SearchEngine::unionTerms(
    const std::vector<std::string>& terms) const
{
    std::unordered_set<Document::DocId> seen;
    for (const auto& term : terms) {
        const PostingMap* pm = m_indexer.getPostings(term);
        if (!pm) continue;
        for (const auto& [docId, _] : *pm) {
            seen.insert(docId);
        }
    }
    return {seen.begin(), seen.end()};
}

std::vector<Document::DocId> SearchEngine::phraseSearch(
    const std::vector<std::string>& terms) const
{
    if (terms.empty()) return {};
    if (terms.size() == 1) {
        const PostingMap* pm = m_indexer.getPostings(terms[0]);
        if (!pm) return {};
        std::vector<Document::DocId> ids;
        ids.reserve(pm->size());
        for (const auto& [docId, _] : *pm) ids.push_back(docId);
        return ids;
    }

    // First: AND intersect to get candidate documents
    auto candidates = intersectTerms(terms);
    if (candidates.empty()) return {};

    std::vector<Document::DocId> result;

    for (Document::DocId docId : candidates) {
        // For each candidate, check if terms appear consecutively
        // Start positions from the first term, then verify offsets for the rest

        const PostingMap* pm0 = m_indexer.getPostings(terms[0]);
        if (!pm0) continue;
        auto it0 = pm0->find(docId);
        if (it0 == pm0->end()) continue;

        const std::vector<uint32_t>& startPositions = it0->second.positions;
        bool foundPhrase = false;

        for (uint32_t startPos : startPositions) {
            bool match = true;
            for (size_t k = 1; k < terms.size(); ++k) {
                const PostingMap* pmk = m_indexer.getPostings(terms[k]);
                if (!pmk) { match = false; break; }
                auto itk = pmk->find(docId);
                if (itk == pmk->end()) { match = false; break; }

                const auto& positions = itk->second.positions;
                uint32_t expectedPos  = startPos + static_cast<uint32_t>(k);

                // Binary search for expected position
                bool found = std::binary_search(positions.begin(), positions.end(), expectedPos);
                if (!found) { match = false; break; }
            }
            if (match) { foundPhrase = true; break; }
        }

        if (foundPhrase) result.push_back(docId);
    }

    return result;
}

} // namespace mse
