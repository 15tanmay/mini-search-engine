#include "Indexer.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace mse {

Indexer::Indexer(TextNormalizer normalizer)
    : m_normalizer(std::move(normalizer))
{}

int Indexer::indexDirectory(const std::string& dirPath) {
    if (!fs::exists(dirPath)) {
        throw std::runtime_error("Directory does not exist: " + dirPath);
    }
    if (!fs::is_directory(dirPath)) {
        throw std::runtime_error("Path is not a directory: " + dirPath);
    }

    int count = 0;
    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".txt") continue;

        if (indexFile(entry.path().string())) {
            ++count;
        } else {
            std::cerr << "[Indexer] Skipped (empty or unreadable): "
                      << entry.path().filename().string() << "\n";
        }
    }
    return count;
}

bool Indexer::indexFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[Indexer] Cannot open file: " << filePath << "\n";
        return false;
    }

    // Check for duplicate by path
    for (const auto& doc : m_documents) {
        if (doc.path() == filePath) {
            std::cerr << "[Indexer] Duplicate file skipped: " << filePath << "\n";
            return false;
        }
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();

    if (content.empty()) return false;

    std::vector<std::string> tokens = m_normalizer.normalizeAndTokenize(content);
    if (tokens.empty()) return false;

    Document::DocId docId = m_nextDocId++;
    std::string name = fs::path(filePath).filename().string();

    Document doc(docId, name, filePath, static_cast<uint32_t>(tokens.size()));
    m_docIdToIndex[docId] = m_documents.size();
    m_documents.push_back(std::move(doc));

    processTokens(docId, tokens);
    return true;
}

void Indexer::processTokens(Document::DocId docId,
                             const std::vector<std::string>& tokens) {
    // Track (term -> {positions}) local to this document
    std::unordered_map<std::string, std::vector<uint32_t>> localPositions;
    localPositions.reserve(tokens.size());

    for (uint32_t pos = 0; pos < static_cast<uint32_t>(tokens.size()); ++pos) {
        const std::string& tok = tokens[pos];
        if (tok.empty()) continue;
        localPositions[tok].push_back(pos);
    }

    for (auto& [term, positions] : localPositions) {
        auto& posting = m_index[term][docId];
        posting.frequency = static_cast<uint32_t>(positions.size());
        posting.positions = std::move(positions);

        // Insert term into trie only once
        if (m_index[term].size() == 1) {
            m_trie.insert(term);
        }
    }
}

const Document* Indexer::getDocument(Document::DocId id) const {
    auto it = m_docIdToIndex.find(id);
    if (it == m_docIdToIndex.end()) return nullptr;
    return &m_documents[it->second];
}

const PostingMap* Indexer::getPostings(const std::string& term) const {
    auto it = m_index.find(term);
    if (it == m_index.end()) return nullptr;
    return &it->second;
}

void Indexer::addDocument(Document doc) {
    m_docIdToIndex[doc.id()] = m_documents.size();
    if (doc.id() >= m_nextDocId) m_nextDocId = doc.id() + 1;
    m_documents.push_back(std::move(doc));
}

void Indexer::addPosting(const std::string& term,
                          Document::DocId    docId,
                          uint32_t           freq,
                          std::vector<uint32_t> positions) {
    auto& posting = m_index[term][docId];
    posting.frequency = freq;
    posting.positions = std::move(positions);

    if (m_index[term].size() == 1) {
        m_trie.insert(term);
    }
}

void Indexer::clear() {
    m_documents.clear();
    m_docIdToIndex.clear();
    m_index.clear();
    m_trie.clear();
    m_nextDocId = 0;
}

} // namespace mse
