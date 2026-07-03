/**
 * test_main.cpp - Lightweight test harness for MiniSearchEngine
 *
 * Build:
 *   g++ -std=c++17 -O2 -Iinclude \
 *       src/Document.cpp src/TextNormalizer.cpp src/Trie.cpp \
 *       src/Indexer.cpp src/Ranker.cpp src/QueryParser.cpp \
 *       src/SearchEngine.cpp src/Statistics.cpp src/IndexSerializer.cpp \
 *       tests/test_main.cpp -o run_tests
 *
 * Run:
 *   ./run_tests
 */

#include "TextNormalizer.h"
#include "Trie.h"
#include "Indexer.h"
#include "Ranker.h"
#include "QueryParser.h"
#include "SearchEngine.h"
#include "Statistics.h"
#include "IndexSerializer.h"

#include <iostream>
#include <cassert>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <vector>
#include <string>

namespace fs = std::filesystem;

// ===========================================================================
// Mini test framework
// ===========================================================================

static int s_passed = 0;
static int s_failed = 0;

#define EXPECT_TRUE(expr)                                             \
    do {                                                              \
        if (!(expr)) {                                                \
            std::cerr << "  [FAIL] " << __FILE__ << ":" << __LINE__  \
                      << "  " << #expr << "\n";                      \
            ++s_failed;                                               \
        } else {                                                      \
            ++s_passed;                                               \
        }                                                             \
    } while (false)

#define EXPECT_EQ(a, b)                                               \
    do {                                                              \
        if ((a) != (b)) {                                             \
            std::cerr << "  [FAIL] " << __FILE__ << ":" << __LINE__  \
                      << "  Expected: " << #a << " == " << #b << "\n"; \
            ++s_failed;                                               \
        } else {                                                      \
            ++s_passed;                                               \
        }                                                             \
    } while (false)

static void section(const std::string& name) {
    std::cout << "\n-- " << name << " --\n";
}

// ===========================================================================
// Helpers: create temp .txt files for tests
// ===========================================================================

struct TempDir {
    fs::path path;

    TempDir() {
        path = fs::temp_directory_path() / "mse_test_dir";
        fs::create_directories(path);
    }

    void writeFile(const std::string& name, const std::string& content) {
        std::ofstream f(path / name);
        f << content;
    }

    ~TempDir() {
        fs::remove_all(path);
    }
};

// ===========================================================================
// Tests: TextNormalizer
// ===========================================================================

static void testTextNormalizer() {
    section("TextNormalizer");
    mse::TextNormalizer norm;

    EXPECT_EQ(norm.normalize("Hello, World!"),    std::string("hello world"));
    EXPECT_EQ(norm.normalize("  C++17   rules! "), std::string("c rules"));
    EXPECT_EQ(norm.normalize(""),                  std::string(""));
    EXPECT_EQ(norm.normalize("   "),               std::string(""));
    EXPECT_EQ(norm.normalize("ALL CAPS"),           std::string("all caps"));
    EXPECT_EQ(norm.normalize("don't stop"),         std::string("don t stop"));
    EXPECT_EQ(norm.normalize("123 numbers 456"),    std::string("numbers"));

    auto tokens = norm.normalizeAndTokenize("The Quick Brown Fox");
    EXPECT_EQ(tokens.size(), size_t(4));
    EXPECT_EQ(tokens[0], std::string("the"));
    EXPECT_EQ(tokens[3], std::string("fox"));

    EXPECT_EQ(norm.normalizeWord("C++"),            std::string("c"));
    EXPECT_EQ(norm.normalizeWord("Hello123"),        std::string("hello"));
}

// ===========================================================================
// Tests: Trie
// ===========================================================================

static void testTrie() {
    section("Trie");
    mse::Trie trie;

    EXPECT_EQ(trie.size(), size_t(0));
    EXPECT_TRUE(!trie.contains("hello"));

    trie.insert("hello");
    trie.insert("hello");  // duplicate - should not increase count
    trie.insert("world");
    trie.insert("help");
    trie.insert("heap");
    trie.insert("he");
    trie.insert("algorithm");

    EXPECT_EQ(trie.size(), size_t(6));

    EXPECT_TRUE( trie.contains("hello"));
    EXPECT_TRUE( trie.contains("world"));
    EXPECT_TRUE( trie.contains("he"));
    EXPECT_TRUE(!trie.contains("hel"));   // not a complete word
    EXPECT_TRUE(!trie.contains("xyz"));

    EXPECT_TRUE( trie.hasPrefix("hel"));
    EXPECT_TRUE( trie.hasPrefix("he"));
    EXPECT_TRUE(!trie.hasPrefix("xyz"));

    // Autocomplete for "hel" -> {hello, help}
    auto ac = trie.autocomplete("hel", 10);
    EXPECT_EQ(ac.size(), size_t(2));
    EXPECT_EQ(ac[0], std::string("hello"));
    EXPECT_EQ(ac[1], std::string("help"));

    // Autocomplete for "hea" -> {heap}
    auto ac2 = trie.autocomplete("hea");
    EXPECT_EQ(ac2.size(), size_t(1));
    EXPECT_EQ(ac2[0], std::string("heap"));

    // Limit results
    auto ac3 = trie.autocomplete("h", 2);
    EXPECT_EQ(ac3.size(), size_t(2));

    // No matches
    auto ac4 = trie.autocomplete("xyz");
    EXPECT_TRUE(ac4.empty());

    // Empty prefix
    auto ac5 = trie.autocomplete("");
    EXPECT_TRUE(ac5.empty());

    trie.clear();
    EXPECT_EQ(trie.size(), size_t(0));
    EXPECT_TRUE(!trie.contains("hello"));
}

// ===========================================================================
// Tests: Indexer
// ===========================================================================

static void testIndexer() {
    section("Indexer");

    TempDir tmp;
    tmp.writeFile("doc1.txt", "the quick brown fox jumps over the lazy dog");
    tmp.writeFile("doc2.txt", "machine learning is a subset of artificial intelligence");
    tmp.writeFile("doc3.txt", "quick sort and merge sort are fast sorting algorithms");
    tmp.writeFile("empty.txt", "");       // should be skipped
    tmp.writeFile("notxt.csv", "hello");  // should be skipped

    mse::Indexer indexer;
    int count = indexer.indexDirectory(tmp.path.string());

    EXPECT_EQ(count, 3);
    EXPECT_EQ(indexer.documents().size(), size_t(3));
    EXPECT_TRUE(!indexer.empty());

    // "quick" appears in doc1 and doc3
    const mse::PostingMap* quickPostings = indexer.getPostings("quick");
    EXPECT_TRUE(quickPostings != nullptr);
    EXPECT_EQ(quickPostings->size(), size_t(2));

    // "machine" appears only in doc2
    const mse::PostingMap* mlPostings = indexer.getPostings("machine");
    EXPECT_TRUE(mlPostings != nullptr);
    EXPECT_EQ(mlPostings->size(), size_t(1));

    // "xyz" does not appear
    EXPECT_TRUE(indexer.getPostings("xyz") == nullptr);

    // "the" appears twice in doc1 - check frequency
    const mse::PostingMap* thePostings = indexer.getPostings("the");
    EXPECT_TRUE(thePostings != nullptr);
    for (const auto& [docId, posting] : *thePostings) {
        const mse::Document* doc = indexer.getDocument(docId);
        if (doc && doc->name() == "doc1.txt") {
            EXPECT_EQ(posting.frequency, uint32_t(2));
        }
    }

    // Vocabulary includes words from all docs
    EXPECT_TRUE(indexer.vocabularySize() > 10);

    // Trie should contain "machine"
    EXPECT_TRUE(indexer.trie().contains("machine"));
    EXPECT_TRUE(!indexer.trie().contains("xyz"));

    // Test duplicate detection
    int count2 = indexer.indexDirectory(tmp.path.string());
    // All files are duplicates now
    EXPECT_EQ(count2, 0);

    // Test missing directory
    bool threw = false;
    try {
        indexer.indexDirectory("/nonexistent/path/that/does/not/exist");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    EXPECT_TRUE(threw);
}

// ===========================================================================
// Tests: QueryParser
// ===========================================================================

static void testQueryParser() {
    section("QueryParser");
    mse::QueryParser parser;

    {
        auto q = parser.parse("machine");
        EXPECT_EQ(q.type, mse::QueryType::Single);
        EXPECT_EQ(q.terms.size(), size_t(1));
        EXPECT_EQ(q.terms[0], std::string("machine"));
    }
    {
        auto q = parser.parse("machine AND learning");
        EXPECT_EQ(q.type, mse::QueryType::AND);
        EXPECT_EQ(q.terms.size(), size_t(2));
    }
    {
        auto q = parser.parse("machine OR learning");
        EXPECT_EQ(q.type, mse::QueryType::OR);
        EXPECT_EQ(q.terms.size(), size_t(2));
    }
    {
        auto q = parser.parse("\"machine learning\"");
        EXPECT_EQ(q.type, mse::QueryType::Phrase);
        EXPECT_EQ(q.terms.size(), size_t(2));
        EXPECT_EQ(q.terms[0], std::string("machine"));
        EXPECT_EQ(q.terms[1], std::string("learning"));
    }
    {
        // Multiple words without operator -> AND by default
        auto q = parser.parse("machine learning");
        EXPECT_EQ(q.type, mse::QueryType::AND);
        EXPECT_EQ(q.terms.size(), size_t(2));
    }
    {
        // Empty query
        auto q = parser.parse("   ");
        EXPECT_TRUE(q.terms.empty());
    }
    {
        // Query with punctuation -> normalized
        auto q = parser.parse("C++ programming!");
        EXPECT_EQ(q.type, mse::QueryType::AND);
        EXPECT_TRUE(!q.terms.empty());
        // "C++" -> "c", "programming!" -> "programming"
        bool hasC = false, hasProg = false;
        for (const auto& t : q.terms) {
            if (t == "c") hasC = true;
            if (t == "programming") hasProg = true;
        }
        EXPECT_TRUE(hasC);
        EXPECT_TRUE(hasProg);
    }
}

// ===========================================================================
// Tests: SearchEngine
// ===========================================================================

static void testSearchEngine() {
    section("SearchEngine");

    TempDir tmp;
    tmp.writeFile("alpha.txt", "the quick brown fox jumps over the lazy dog the fox");
    tmp.writeFile("beta.txt",  "machine learning and deep learning are subsets of artificial intelligence");
    tmp.writeFile("gamma.txt", "quick sort and merge sort are fast algorithms for sorting data");

    mse::Indexer indexer;
    indexer.indexDirectory(tmp.path.string());
    mse::SearchEngine engine(indexer);
    mse::QueryParser  parser;

    // Single-word search
    {
        auto q = parser.parse("fox");
        auto results = engine.search(q);
        EXPECT_EQ(results.size(), size_t(1));
        EXPECT_EQ(results[0].docName, std::string("alpha.txt"));
        EXPECT_EQ(results[0].termFreq, uint32_t(2));
    }

    // AND search - both "quick" and "fox" are only in alpha.txt
    {
        auto q = parser.parse("quick AND fox");
        auto results = engine.search(q);
        EXPECT_EQ(results.size(), size_t(1));
    }

    // OR search - "fox" in alpha, "machine" in beta
    {
        auto q = parser.parse("fox OR machine");
        auto results = engine.search(q);
        EXPECT_EQ(results.size(), size_t(2));
    }

    // Phrase search - "machine learning" in beta.txt
    {
        auto q = parser.parse("\"machine learning\"");
        auto results = engine.search(q);
        EXPECT_EQ(results.size(), size_t(1));
        EXPECT_EQ(results[0].docName, std::string("beta.txt"));
    }

    // Phrase search - phrase that doesn't exist as contiguous
    {
        // "quick dog" - "quick" and "dog" are both in alpha but not adjacent
        auto q = parser.parse("\"quick dog\"");
        auto results = engine.search(q);
        EXPECT_TRUE(results.empty());
    }

    // Search for non-existent term
    {
        auto q = parser.parse("xylophone");
        auto results = engine.search(q);
        EXPECT_TRUE(results.empty());
    }

    // AND search with one missing term
    {
        auto q = parser.parse("fox AND xylophone");
        auto results = engine.search(q);
        EXPECT_TRUE(results.empty());
    }

    // Results are sorted by score (descending)
    {
        // "learning" appears twice in beta, once each in machine_learning scenarios
        auto q = parser.parse("learning");
        auto results = engine.search(q);
        EXPECT_TRUE(!results.empty());
        for (size_t i = 1; i < results.size(); ++i) {
            EXPECT_TRUE(results[i-1].score >= results[i].score);
        }
    }

    // Autocomplete
    {
        auto suggestions = engine.autocomplete("qu");
        bool hasQuick = false;
        for (const auto& s : suggestions) {
            if (s == "quick") hasQuick = true;
        }
        EXPECT_TRUE(hasQuick);
    }
    {
        auto suggestions = engine.autocomplete("xyz");
        EXPECT_TRUE(suggestions.empty());
    }
    {
        auto suggestions = engine.autocomplete("");
        EXPECT_TRUE(suggestions.empty());
    }
}

// ===========================================================================
// Tests: IndexSerializer
// ===========================================================================

static void testIndexSerializer() {
    section("IndexSerializer");

    TempDir tmp;
    tmp.writeFile("doc1.txt", "the quick brown fox jumps over the lazy dog");
    tmp.writeFile("doc2.txt", "machine learning is a subset of artificial intelligence");

    mse::Indexer original;
    original.indexDirectory(tmp.path.string());

    std::string indexPath = (tmp.path / "test_index.mse").string();

    // Save
    bool saved = mse::IndexSerializer::save(original, indexPath);
    EXPECT_TRUE(saved);
    EXPECT_TRUE(fs::exists(indexPath));

    // Load into a fresh indexer
    mse::Indexer loaded;
    bool loadOk = mse::IndexSerializer::load(loaded, indexPath);
    EXPECT_TRUE(loadOk);

    // Compare
    EXPECT_EQ(loaded.documents().size(), original.documents().size());
    EXPECT_EQ(loaded.vocabularySize(),   original.vocabularySize());

    // Verify a specific posting is intact after round-trip
    const mse::PostingMap* origPostings = original.getPostings("machine");
    const mse::PostingMap* loadPostings = loaded.getPostings("machine");
    EXPECT_TRUE(origPostings != nullptr);
    EXPECT_TRUE(loadPostings != nullptr);
    EXPECT_EQ(origPostings->size(), loadPostings->size());

    // Positions are preserved
    for (const auto& [docId, origPosting] : *origPostings) {
        auto it = loadPostings->find(docId);
        EXPECT_TRUE(it != loadPostings->end());
        if (it != loadPostings->end()) {
            EXPECT_EQ(it->second.frequency, origPosting.frequency);
            EXPECT_EQ(it->second.positions, origPosting.positions);
        }
    }

    // Trie is rebuilt on load
    EXPECT_TRUE(loaded.trie().contains("machine"));
    EXPECT_TRUE(loaded.trie().contains("fox"));

    // Load non-existent file
    mse::Indexer empty;
    bool badLoad = mse::IndexSerializer::load(empty, "/nonexistent/path.mse");
    EXPECT_TRUE(!badLoad);
    EXPECT_TRUE(empty.empty());
}

// ===========================================================================
// Tests: Statistics
// ===========================================================================

static void testStatistics() {
    section("Statistics");

    TempDir tmp;
    tmp.writeFile("s1.txt", "apple banana cherry apple banana apple");
    tmp.writeFile("s2.txt", "banana cherry date elderberry");

    mse::Indexer indexer;
    indexer.indexDirectory(tmp.path.string());

    mse::Statistics stats(indexer);
    auto cs = stats.compute(5);

    EXPECT_EQ(cs.totalDocuments, size_t(2));
    EXPECT_TRUE(cs.vocabularySize >= 5); // apple, banana, cherry, date, elderberry
    EXPECT_TRUE(cs.avgDocumentLength > 0.0);
    EXPECT_TRUE(!cs.topTerms.empty());

    // "apple" has total freq=3, "banana"=3 (2 in s1, 1 in s2), "cherry"=2, etc.
    // Most frequent should be apple or banana
    bool topIsAppleOrBanana = (cs.topTerms[0].first == "apple" ||
                                cs.topTerms[0].first == "banana");
    EXPECT_TRUE(topIsAppleOrBanana);

    // Sorted descending
    for (size_t i = 1; i < cs.topTerms.size(); ++i) {
        EXPECT_TRUE(cs.topTerms[i-1].second >= cs.topTerms[i].second);
    }

    // Empty indexer
    mse::Indexer empty;
    mse::Statistics emptyStats(empty);
    auto emptyCs = emptyStats.compute();
    EXPECT_EQ(emptyCs.totalDocuments, size_t(0));
    EXPECT_EQ(emptyCs.vocabularySize, size_t(0));
}

// ===========================================================================
// Tests: Edge cases
// ===========================================================================

static void testEdgeCases() {
    section("Edge Cases");

    mse::Indexer indexer;
    mse::SearchEngine engine(indexer);
    mse::QueryParser  parser;

    // Search on empty index
    {
        auto q = parser.parse("hello");
        auto results = engine.search(q);
        EXPECT_TRUE(results.empty());
    }

    // Autocomplete on empty index
    {
        auto s = engine.autocomplete("hel");
        EXPECT_TRUE(s.empty());
    }

    // Single-word phrase (becomes Single query)
    {
        auto q = parser.parse("\"hello\"");
        EXPECT_EQ(q.type, mse::QueryType::Single);
        EXPECT_EQ(q.terms.size(), size_t(1));
    }

    // Phrase with punctuation inside quotes
    {
        auto q = parser.parse("\"hello, world!\"");
        EXPECT_EQ(q.type, mse::QueryType::Phrase);
        EXPECT_EQ(q.terms[0], std::string("hello"));
        EXPECT_EQ(q.terms[1], std::string("world"));
    }

    // Very long token in normalizer
    {
        mse::TextNormalizer norm;
        std::string longWord(10000, 'a');
        auto result = norm.normalize(longWord);
        EXPECT_EQ(result.size(), size_t(10000));
    }

    // File with only punctuation and numbers
    {
        TempDir tmp;
        tmp.writeFile("punct.txt", "!@#$% 1234 ??? ...");
        mse::Indexer idx2;
        int cnt = idx2.indexDirectory(tmp.path.string());
        EXPECT_EQ(cnt, 0);  // no valid tokens -> file skipped
    }

    // Phrase longer than any document
    {
        TempDir tmp;
        tmp.writeFile("short.txt", "hello world");
        mse::Indexer idx3;
        idx3.indexDirectory(tmp.path.string());
        mse::SearchEngine eng3(idx3);
        auto q = parser.parse("\"hello world this phrase is too long\"");
        auto results = eng3.search(q);
        EXPECT_TRUE(results.empty());
    }
}

// ===========================================================================
// Main
// ===========================================================================

int main() {
    std::cout << "+==========================================+\n";
    std::cout << "|     MiniSearchEngine Test Suite          |\n";
    std::cout << "+==========================================+\n";

    testTextNormalizer();
    testTrie();
    testIndexer();
    testQueryParser();
    testSearchEngine();
    testIndexSerializer();
    testStatistics();
    testEdgeCases();

    std::cout << "\n===========================================\n";
    std::cout << "  Results:  " << s_passed << " passed  |  " << s_failed << " failed\n";
    std::cout << "===========================================\n\n";

    return s_failed == 0 ? 0 : 1;
}
