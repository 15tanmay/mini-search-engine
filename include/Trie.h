#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

namespace mse {

/**
 * A single node in the Trie.
 * Children are stored in an unordered_map for O(1) average child lookup.
 */
struct TrieNode {
    std::unordered_map<char, std::unique_ptr<TrieNode>> children;
    bool isEndOfWord = false;

    TrieNode() = default;

    // Non-copyable because of unique_ptr children
    TrieNode(const TrieNode&)            = delete;
    TrieNode& operator=(const TrieNode&) = delete;
    TrieNode(TrieNode&&)                 = default;
    TrieNode& operator=(TrieNode&&)      = default;
};

/**
 * Trie data structure for prefix-based autocomplete.
 *
 * Complexity:
 *   - insert:   O(L) where L = word length
 *   - search:   O(L)
 *   - complete: O(L + K) where K = number of matching words
 *
 * Stores lowercased words only.
 */
class Trie {
public:
    Trie();

    /**
     * Insert a word into the trie.
     * Word must already be normalized (lowercase, alpha only).
     */
    void insert(const std::string& word);

    /**
     * Returns true if the exact word exists in the trie.
     */
    [[nodiscard]] bool contains(const std::string& word) const;

    /**
     * Returns true if any word with this prefix exists.
     */
    [[nodiscard]] bool hasPrefix(const std::string& prefix) const;

    /**
     * Collect up to maxResults words that start with the given prefix.
     * Results are returned in lexicographic order.
     */
    [[nodiscard]] std::vector<std::string> autocomplete(
        const std::string& prefix,
        size_t maxResults = 10
    ) const;

    /**
     * Returns the total number of unique words stored.
     */
    [[nodiscard]] size_t size() const noexcept { return m_wordCount; }

    void clear();

private:
    /**
     * Walk down the trie following chars of prefix.
     * Returns nullptr if any character is missing.
     */
    [[nodiscard]] const TrieNode* findNode(const std::string& prefix) const;

    /**
     * DFS from a given node, collecting all complete words.
     */
    void collectWords(
        const TrieNode* node,
        std::string&    current,
        std::vector<std::string>& results,
        size_t          maxResults
    ) const;

    std::unique_ptr<TrieNode> m_root;
    size_t m_wordCount = 0;
};

} // namespace mse
