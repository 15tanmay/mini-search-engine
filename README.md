# 🔍 Mini Search Engine

A **production-quality, offline full-text search engine** built from scratch in Modern C++17. Designed to showcase software engineering skills, data structures, and information retrieval concepts — suitable for internship interviews and GitHub portfolios.

---

## ✨ Features

| Feature | Description |
|---|---|
| **Inverted Index** | Hash-map based `O(1)` average lookup per term |
| **Positional Posting Lists** | Enables exact phrase search across documents |
| **TF-IDF Ranking** | Log-normalized TF × smooth IDF — documents ranked by relevance |
| **Trie Autocomplete** | Prefix-based word suggestions in `O(L + K)` |
| **Query Types** | Single-word, AND, OR, and `"phrase"` queries |
| **Index Serialization** | Save/load the index to disk — no re-indexing needed |
| **Corpus Statistics** | Document count, vocabulary size, top-N terms, avg length |
| **Graceful Error Handling** | Missing dirs, empty files, bad queries — no crashes |
| **RAII & Smart Pointers** | Zero raw ownership; memory-safe throughout |

---

## 📁 Project Structure

```
MiniSearchEngine/
├── include/
│   ├── Document.h           # Document metadata (id, name, path, token count)
│   ├── TextNormalizer.h     # Normalization pipeline (lowercase, strip punct)
│   ├── Trie.h               # Trie + TrieNode for autocomplete
│   ├── Indexer.h            # Inverted index builder (positional posting lists)
│   ├── Ranker.h             # TF-IDF scorer
│   ├── QueryParser.h        # AND / OR / Phrase / Single query parser
│   ├── SearchEngine.h       # Search coordinator (AND intersect, OR union, phrase)
│   ├── Statistics.h         # Corpus-level analytics
│   └── IndexSerializer.h    # Save & load index to/from disk
│
├── src/
│   ├── Document.cpp
│   ├── TextNormalizer.cpp
│   ├── Trie.cpp
│   ├── Indexer.cpp
│   ├── Ranker.cpp
│   ├── QueryParser.cpp
│   ├── SearchEngine.cpp
│   ├── Statistics.cpp
│   └── IndexSerializer.cpp
│
├── documents/               # Sample .txt documents to index
│   ├── machine_learning.txt
│   ├── data_structures.txt
│   ├── cpp_programming.txt
│   ├── information_retrieval.txt
│   └── operating_systems.txt
│
├── tests/
│   └── test_main.cpp        # Lightweight test harness (~50 test cases)
│
├── main.cpp                 # Interactive CLI (REPL)
├── CMakeLists.txt           # CMake build file
└── README.md
```

---

## 🛠️ Build Instructions

### Option 1 — Using CMake (Recommended)

```bash
cd MiniSearchEngine
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

Executables produced:
- `search_engine` — main interactive CLI
- `run_tests`     — test suite

### Option 2 — Direct g++ (C++17)

```bash
cd MiniSearchEngine

# Build the main application
g++ -std=c++17 -O2 -Iinclude \
    src/Document.cpp src/TextNormalizer.cpp src/Trie.cpp \
    src/Indexer.cpp src/Ranker.cpp src/QueryParser.cpp \
    src/SearchEngine.cpp src/Statistics.cpp src/IndexSerializer.cpp \
    main.cpp -o search_engine

# Build the test suite
g++ -std=c++17 -O2 -Iinclude \
    src/Document.cpp src/TextNormalizer.cpp src/Trie.cpp \
    src/Indexer.cpp src/Ranker.cpp src/QueryParser.cpp \
    src/SearchEngine.cpp src/Statistics.cpp src/IndexSerializer.cpp \
    tests/test_main.cpp -o run_tests
```

> **Requires:** GCC 8+ or Clang 7+ with C++17 support (`std::filesystem`).

---

## 🚀 Run Instructions

### Start the Search Engine

```bash
# From the MiniSearchEngine directory (auto-indexes ./documents)
./search_engine

# Or specify a documents directory and saved index path:
./search_engine path/to/docs  saved_index.mse
```

On first run, the engine indexes all `.txt` files in `documents/`. If a saved index file is found, it asks whether to load it instead.

### REPL Commands

| Command | Description |
|---|---|
| `:help` | Show help menu |
| `:stats` | Print corpus statistics |
| `:save <file>` | Save current index to a file |
| `:load <file>` | Load a previously saved index |
| `:index <dir>` | Index a new directory |
| `:autocomplete <prefix>` | Show autocomplete suggestions |
| `:quit` | Exit |

### Query Syntax

```
machine                    → single-word search
machine learning           → AND search (implicit — both terms required)
machine AND learning       → explicit AND
machine OR learning        → OR search (either term)
"machine learning"         → exact phrase search
```

### Sample Session

```
search> machine learning
  [AND query]  terms: "machine" "learning"

  Found 2 result(s) for: "machine learning"

  #   Document                           Freq      TF-IDF
  -------------------------------------------------------------
  1   machine_learning.txt               10        2.1461
  2   information_retrieval.txt          3         1.4771

search> "inverted index"
  [Phrase query]  terms: "inverted" "index"

  Found 2 result(s) for: "inverted index"

  #   Document                           Freq      TF-IDF
  -------------------------------------------------------------
  1   information_retrieval.txt          4         1.6021
  2   data_structures.txt                1         1.0000

search> :autocomplete mac
  Suggestions for "mac":
    • machine

search> :stats
┌─────────────────────────────────────────┐
│           CORPUS STATISTICS             │
├─────────────────────────────────────────┤
│  Total Documents   :                  5 │
│  Vocabulary Size   :                872 │
│  Avg Doc Length    :         307.40 toks│
├─────────────────────────────────────────┤
│  Top 10 Most Frequent Terms:          │
...
```

### Run Tests

```bash
./run_tests
```

Expected output:
```
╔══════════════════════════════════════════╗
║     MiniSearchEngine Test Suite          ║
╚══════════════════════════════════════════╝

── TextNormalizer ──────────────────────────
── Trie ────────────────────────────────────
── Indexer ─────────────────────────────────
── QueryParser ─────────────────────────────
── SearchEngine ────────────────────────────
── IndexSerializer ─────────────────────────
── Statistics ──────────────────────────────
── Edge Cases ──────────────────────────────

═══════════════════════════════════════════
  Results:  52 passed  │  0 failed
═══════════════════════════════════════════
```

---

## 🏗️ Architecture Overview

```
                         ┌─────────────┐
User Input ──────────── │  main.cpp   │ (CLI / REPL)
                         └──────┬──────┘
                                │
                    ┌───────────▼───────────┐
                    │     QueryParser       │
                    │  (parse raw string)   │
                    └───────────┬───────────┘
                                │ ParsedQuery
                    ┌───────────▼───────────┐
                    │    SearchEngine       │◄─── Indexer (read-only ref)
                    │ (AND/OR/phrase logic) │◄─── Ranker  (TF-IDF)
                    └───────────┬───────────┘
                                │ vector<SearchResult>
                         ┌──────▼──────┐
                         │  Indexer    │
                         │  - Documents│
                         │  - Inv. Idx │ ◄── IndexSerializer (save/load)
                         │  - Trie     │
                         └─────────────┘
                                ▲
                    ┌───────────┴───────────┐
                    │   TextNormalizer      │
                    │ (normalize, tokenize) │
                    └───────────────────────┘
```

Data flow:
1. `FileReader` (inside `Indexer`) reads `.txt` files
2. `TextNormalizer` normalizes and tokenizes text
3. `Indexer` builds the inverted index (positional posting lists) and populates the `Trie`
4. `QueryParser` classifies user input and normalizes query terms
5. `SearchEngine` executes the appropriate set operation (AND/OR/phrase)
6. `Ranker` scores candidate documents using TF-IDF and returns sorted results

---

## 📊 DSA Concepts Used

| Concept | Where Used | Why |
|---|---|---|
| **Hash Map** (`unordered_map`) | Inverted index, posting maps | `O(1)` average term & doc lookup |
| **Trie** | Autocomplete | `O(L)` insert/search, `O(L+K)` prefix completion |
| **Priority Queue / `partial_sort`** | Top-N frequent terms | `O(V log N)` — better than full sort |
| **Set operations** | AND (intersect), OR (union) | Efficient multi-term query resolution |
| **Binary Search** | Phrase search position check | `O(log P)` per term per start position |
| **Smart Pointers** | Trie nodes | RAII, no manual `delete` |
| **Positional Posting Lists** | Phrase queries | Exact consecutive token matching |
| **TF-IDF** | Ranking | Industry-standard relevance scoring |

---

## ⏱️ Complexity Analysis

| Operation | Time Complexity | Notes |
|---|---|---|
| Index one document (N tokens) | `O(N)` | Single pass tokenization |
| Index D documents, avg N tokens | `O(D × N)` | Linear in corpus size |
| Single-term lookup | `O(1)` average | `unordered_map` hash lookup |
| AND query (k terms, smallest list S) | `O(k × S)` | Optimized: starts from smallest posting list |
| OR query (k terms, total U unique docs) | `O(k × D_avg + U)` | Union via hash set |
| Phrase search (k terms, C candidates) | `O(C × P × k)` | P = positions per term per doc |
| Trie insert / contains | `O(L)` | L = word length |
| Trie autocomplete (prefix P, K results) | `O(L + K)` | DFS from prefix node |
| TF-IDF ranking (D_t docs for term) | `O(D_t log D_t)` | sort by score |
| Save index | `O(V × D_avg)` | V = vocab, D_avg = avg docs/term |
| Load index | `O(V × D_avg)` | Same as save |
| Top-N statistics | `O(V log N)` | `std::partial_sort` |

---

## 🔮 Future Improvements

- **BM25 Ranking** — Replace TF-IDF with BM25 for better length normalization
- **Stop Word Filtering** — Remove common words (the, is, a) to reduce index size
- **Stemming / Lemmatization** — Map word variants to a common root
- **Wildcard Queries** — Support `prog*` prefix wildcards via the Trie
- **Concurrent Indexing** — `std::thread` pool to parallelize file reading
- **Memory-Mapped Files** — Use `mmap` for faster file I/O on large corpora
- **Compressed Posting Lists** — Variable-length integer encoding (delta compression)
- **Web Crawler Integration** — Extend to crawl and index HTML pages
- **REST API** — Wrap the engine in an HTTP server (e.g., with Crow or Drogon)
- **Persistent Trie** — Serialize the Trie alongside the posting lists

---

## 📝 License

MIT License — free to use, modify, and distribute.
