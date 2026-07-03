# 🔍 Mini Search Engine

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![CMake](https://img.shields.io/badge/CMake-Build-green)
![MIT License](https://img.shields.io/badge/License-MIT-yellow)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey)

A command-line full-text search engine built in Modern C++17 that supports document indexing, Boolean queries, phrase search, TF-IDF ranking, trie-based autocomplete, and index serialization.

This project demonstrates data structures, information retrieval concepts, object-oriented design, and modern C++ software engineering practices.
---

## Motivation

This project was built to explore the core ideas behind search engines and information retrieval systems while strengthening Modern C++ software engineering skills.

---
## ✨ Features

- Fast inverted index
- TF-IDF ranking
- Phrase search
- Boolean queries
- Trie autocomplete
- Index serialization
- Corpus statistics
- Memory-safe implementation
---
## 🛠️ Technologies

- **Language:** Modern C++17
- **Build System:** CMake
- **Libraries:** Standard Template Library (STL)
- **Filesystem:** `std::filesystem`
- **Development Environment:** Visual Studio / GCC / Clang (depending on what you used)
---

## Quick Start

git clone ...

cd MiniSearchEngine

mkdir build

cd build

cmake ..

cmake --build .

./search_engine

---
## 📁 Project Structure

```
MiniSearchEngine/
├── include/          # Header files
├── src/              # Source code
├── documents/        # Sample text corpus
├── tests/            # Test suite
├── main.cpp          # CLI entry point
├── CMakeLists.txt    # Build configuration
├── README.md         # Project documentation
└── LICENSE           # MIT License
For a detailed breakdown of individual source files and classes, see the source tree in the repository.
```
---

## 🏗️ Architecture Overview

## 🏗️ Architecture

```mermaid
flowchart TD
    Docs[Text Documents] --> TN[TextNormalizer]
    TN --> IDX[Indexer]

    IDX --> INV[Inverted Index]
    IDX --> TR[Trie]
    IDX --> SER[IndexSerializer]

    User[User Query] --> QP[QueryParser]
    QP --> SE[SearchEngine]

    INV --> SE
    TR --> SE
    SER -. Load/Save .-> SE

    SE --> RK[Ranker]
    RK --> OUT[Ranked Results]

    IDX --> ST[Statistics]
```

### 🔄 Data Flow

1. **Indexer** reads all `.txt` documents from the selected directory.
2. **TextNormalizer** converts text to lowercase, removes punctuation, and tokenizes the content.
3. **Indexer** builds the **inverted index**, **positional posting lists**, and **Trie** for autocomplete.
4. **QueryParser** parses and normalizes the user's query into supported query types.
5. **SearchEngine** executes single-word, Boolean (`AND`/`OR`), or phrase searches.
6. **Ranker** computes **TF-IDF** scores and ranks matching documents by relevance.
7. Results are displayed through the interactive command-line interface.

---

## 🛠️ Build Instructions
---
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
## 🛠️ Skills Demonstrated

### Programming
- Modern C++17
- Object-Oriented Programming (OOP)
- Standard Template Library (STL)

### Data Structures & Algorithms
- Inverted Index
- Trie
- Hash Maps (`std::unordered_map`)
- Positional Posting Lists
- TF-IDF Ranking

### Software Engineering
- Modular Project Architecture
- CMake Build System
- File Serialization
- RAII & Smart Pointers
- Command-Line Interface (CLI) Development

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
