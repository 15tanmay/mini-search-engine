#pragma once

#include "Document.h"
#include "TextNormalizer.h"
#include "Trie.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <map>

namespace mse {

/**
 * PostingList stores, for each document, both the term frequency
 * and the positions of the term within that document.
 *
 * positions is used for phrase search.
 */
struct Posting {
    uint32_t              frequency = 0;
    std::vector<uint32_t> positions;   // 0-based token offsets within the document
};

/** Maps docId -> Posting. */
using PostingMap = std::unordered_map<Document::DocId, Posting>;

/**
 * Indexer builds and owns:
 *   1. The document registry (DocId -> Document)
 *   2. The inverted index  (term  -> PostingMap)
 *   3. The vocabulary trie for autocomplete
 *
 * It reads every .txt file from a given directory and processes them
 * through the TextNormalizer before insertion.
 *
 * Time Complexity:
 *   - Indexing one document of N tokens: O(N)
 *   - Total indexing: O(D * Navg) where D = documents, Navg = avg tokens/doc
 */
class Indexer {
public:
    explicit Indexer(TextNormalizer normalizer = {});

    /**
     * Index all .txt files found in the given directory (non-recursive).
     * Returns the number of documents successfully indexed.
     * Throws std::runtime_error if the directory cannot be opened.
     */
    int indexDirectory(const std::string& dirPath);

    /**
     * Index a single file. Returns false if the file cannot be opened
     * or is empty after normalization.
     */
    bool indexFile(const std::string& filePath);

    // ── Accessors ──────────────────────────────────────────────────────────

    /** Returns nullptr if docId not found. */
    [[nodiscard]] const Document* getDocument(Document::DocId id) const;

    /** All registered documents. */
    [[nodiscard]] const std::vector<Document>& documents() const noexcept { return m_documents; }

    /**
     * Returns the PostingMap for a term, or nullptr if the term is not indexed.
     * O(1) average via unordered_map.
     */
    [[nodiscard]] const PostingMap* getPostings(const std::string& term) const;

    /** Full inverted index — used by serializer and statistics. */
    [[nodiscard]] const std::unordered_map<std::string, PostingMap>& invertedIndex() const noexcept {
        return m_index;
    }

    [[nodiscard]] const Trie& trie() const noexcept { return m_trie; }
    [[nodiscard]] Trie&       trie()       noexcept { return m_trie; }

    /** Total unique terms across all documents. */
    [[nodiscard]] size_t vocabularySize() const noexcept { return m_index.size(); }

    /** Whether any documents have been indexed. */
    [[nodiscard]] bool empty() const noexcept { return m_documents.empty(); }

    // ── Mutators (used by IndexSerializer when loading from disk) ──────────

    void addDocument(Document doc);
    void addPosting(const std::string& term, Document::DocId docId, uint32_t freq,
                    std::vector<uint32_t> positions);

    void clear();

private:
    void processTokens(Document::DocId docId, const std::vector<std::string>& tokens);

    TextNormalizer m_normalizer;
    std::vector<Document>                              m_documents;
    std::unordered_map<Document::DocId, size_t>        m_docIdToIndex;  // docId -> index in m_documents
    std::unordered_map<std::string, PostingMap>        m_index;
    Trie                                               m_trie;
    uint32_t                                           m_nextDocId = 0;
};

} // namespace mse
