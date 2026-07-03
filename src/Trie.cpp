#include "Trie.h"

#include <algorithm>
#include <stdexcept>

namespace mse {

Trie::Trie()
    : m_root(std::make_unique<TrieNode>())
    , m_wordCount(0)
{}

void Trie::insert(const std::string& word) {
    if (word.empty()) return;

    TrieNode* current = m_root.get();
    for (char ch : word) {
        auto it = current->children.find(ch);
        if (it == current->children.end()) {
            auto [inserted_it, ok] = current->children.emplace(ch, std::make_unique<TrieNode>());
            current = inserted_it->second.get();
        } else {
            current = it->second.get();
        }
    }

    if (!current->isEndOfWord) {
        current->isEndOfWord = true;
        ++m_wordCount;
    }
}

bool Trie::contains(const std::string& word) const {
    const TrieNode* node = findNode(word);
    return node != nullptr && node->isEndOfWord;
}

bool Trie::hasPrefix(const std::string& prefix) const {
    return findNode(prefix) != nullptr;
}

std::vector<std::string> Trie::autocomplete(const std::string& prefix,
                                             size_t maxResults) const {
    std::vector<std::string> results;
    if (prefix.empty()) return results;   // empty prefix → no suggestions
    const TrieNode* node = findNode(prefix);
    if (!node) return results;

    std::string current = prefix;
    collectWords(node, current, results, maxResults);

    // Results from collectWords arrive in lexicographic DFS order — already sorted
    return results;
}

void Trie::clear() {
    m_root      = std::make_unique<TrieNode>();
    m_wordCount = 0;
}

const TrieNode* Trie::findNode(const std::string& prefix) const {
    const TrieNode* current = m_root.get();
    for (char ch : prefix) {
        auto it = current->children.find(ch);
        if (it == current->children.end()) return nullptr;
        current = it->second.get();
    }
    return current;
}

void Trie::collectWords(const TrieNode*           node,
                        std::string&              current,
                        std::vector<std::string>& results,
                        size_t                    maxResults) const {
    if (results.size() >= maxResults) return;

    if (node->isEndOfWord) {
        results.push_back(current);
        if (results.size() >= maxResults) return;
    }

    // Iterate over children in sorted order for deterministic, lex-sorted output
    // We collect keys and sort them first (children map is unordered)
    std::vector<char> keys;
    keys.reserve(node->children.size());
    for (const auto& [ch, _] : node->children) {
        keys.push_back(ch);
    }
    std::sort(keys.begin(), keys.end());

    for (char ch : keys) {
        current.push_back(ch);
        collectWords(node->children.at(ch).get(), current, results, maxResults);
        current.pop_back();
        if (results.size() >= maxResults) return;
    }
}

} // namespace mse
