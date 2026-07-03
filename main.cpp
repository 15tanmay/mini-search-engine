/**
 * MiniSearchEngine - main.cpp
 * Interactive CLI for the offline full-text search engine.
 *
 * Build:
 *   g++ -std=c++17 -O2 -Iinclude \
 *       src/Document.cpp src/TextNormalizer.cpp src/Trie.cpp \
 *       src/Indexer.cpp src/Ranker.cpp src/QueryParser.cpp \
 *       src/SearchEngine.cpp src/Statistics.cpp src/IndexSerializer.cpp \
 *       main.cpp -o search_engine
 */

#include "Indexer.h"
#include "SearchEngine.h"
#include "QueryParser.h"
#include "Statistics.h"
#include "IndexSerializer.h"
#include "TextNormalizer.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <sstream>
#include <limits>

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------

static void printBanner() {
    std::cout << "\n";
    std::cout << "+------------------------------------------------------+\n";
    std::cout << "|          Mini Search Engine  v1.0                   |\n";
    std::cout << "|          Built in Modern C++17                      |\n";
    std::cout << "+------------------------------------------------------+\n\n";
}

static void printHelp() {
    std::cout << "\n";
    std::cout << "+-----------------------------------------------------+\n";
    std::cout << "|                     COMMANDS                        |\n";
    std::cout << "+----------------------+------------------------------+\n";
    std::cout << "|  :help               |  Show this help menu         |\n";
    std::cout << "|  :stats              |  Show corpus statistics      |\n";
    std::cout << "|  :save <file>        |  Save index to file          |\n";
    std::cout << "|  :load <file>        |  Load index from file        |\n";
    std::cout << "|  :index <dir>        |  Index a new directory       |\n";
    std::cout << "|  :autocomplete <pfx> |  Autocomplete a prefix       |\n";
    std::cout << "|  :quit               |  Exit the program            |\n";
    std::cout << "+-----------------------------------------------------+\n";
    std::cout << "|                   QUERY SYNTAX                      |\n";
    std::cout << "+-----------------------------------------------------+\n";
    std::cout << "|  machine              ->  single-word search        |\n";
    std::cout << "|  machine learning     ->  AND search (both needed)  |\n";
    std::cout << "|  machine AND learning ->  explicit AND              |\n";
    std::cout << "|  machine OR learning  ->  OR search (either)        |\n";
    std::cout << "|  \"machine learning\"  ->  exact phrase search       |\n";
    std::cout << "+-----------------------------------------------------+\n\n";
}

static void printResults(const std::vector<mse::SearchResult>& results,
                          const std::string& queryStr) {
    if (results.empty()) {
        std::cout << "  [!] No results found for: \"" << queryStr << "\"\n\n";
        return;
    }

    std::cout << "\n  Found " << results.size() << " result(s) for: \""
              << queryStr << "\"\n\n";

    std::cout << "  " << std::left
              << std::setw(4)  << "#"
              << std::setw(35) << "Document"
              << std::setw(10) << "Freq"
              << std::setw(12) << "TF-IDF"
              << "\n";
    std::cout << "  " << std::string(61, '-') << "\n";

    size_t rank = 1;
    for (const auto& r : results) {
        // Truncate long filenames
        std::string displayName = r.docName;
        if (displayName.size() > 33) {
            displayName = displayName.substr(0, 30) + "...";
        }
        std::cout << "  " << std::left
                  << std::setw(4)  << rank++
                  << std::setw(35) << displayName
                  << std::setw(10) << r.termFreq
                  << std::fixed << std::setprecision(4)
                  << std::setw(12) << r.score
                  << "\n";
    }
    std::cout << "\n";
}

static std::string queryTypeName(mse::QueryType t) {
    switch (t) {
        case mse::QueryType::Single: return "Single";
        case mse::QueryType::AND:    return "AND";
        case mse::QueryType::OR:     return "OR";
        case mse::QueryType::Phrase: return "Phrase";
    }
    return "Unknown";
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    printBanner();

    mse::TextNormalizer normalizer;
    mse::Indexer        indexer(normalizer);
    mse::QueryParser    parser(normalizer);

    // -- Optional: auto-index a directory passed as CLI argument -----------
    std::string defaultDocDir = "documents";

    if (argc >= 2) {
        defaultDocDir = argv[1];
    }

    // -- Optional: auto-load saved index ----------------------------------
    std::string savedIndexPath = "index.mse";
    bool indexLoaded = false;

    if (argc >= 3) {
        savedIndexPath = argv[2];
    }

    if (fs::exists(savedIndexPath)) {
        std::cout << "  Found saved index: " << savedIndexPath << "\n";
        std::cout << "  Load it instead of re-indexing? [y/N] ";
        char choice;
        std::cin.get(choice);
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 'y' || choice == 'Y') {
            indexLoaded = mse::IndexSerializer::load(indexer, savedIndexPath);
        }
    }

    if (!indexLoaded) {
        if (fs::exists(defaultDocDir) && fs::is_directory(defaultDocDir)) {
            std::cout << "  Indexing documents from: " << defaultDocDir << " ...\n";
            try {
                int count = indexer.indexDirectory(defaultDocDir);
                std::cout << "  [OK] Indexed " << count << " document(s). "
                          << "Vocabulary: " << indexer.vocabularySize() << " terms.\n\n";
            } catch (const std::exception& e) {
                std::cerr << "  [ERR] Indexing error: " << e.what() << "\n\n";
            }
        } else {
            std::cout << "  No documents directory found at '" << defaultDocDir << "'.\n";
            std::cout << "  Use :index <dir> to index documents, or :load <file> to load a saved index.\n\n";
        }
    }

    mse::SearchEngine engine(indexer);

    printHelp();

    // -- REPL loop -------------------------------------------------------
    std::string line;
    while (true) {
        std::cout << "search> ";
        if (!std::getline(std::cin, line)) {
            break;  // EOF (Ctrl-D / Ctrl-Z)
        }

        // Trim
        auto notSpace = [](unsigned char c) { return !std::isspace(c); };
        line.erase(line.begin(),
                   std::find_if(line.begin(), line.end(), notSpace));
        line.erase(std::find_if(line.rbegin(), line.rend(), notSpace).base(),
                   line.end());

        if (line.empty()) continue;

        // -- Commands --------------------------------------------------------
        if (line == ":quit" || line == ":exit" || line == ":q") {
            std::cout << "  Goodbye!\n";
            break;
        }

        if (line == ":help") {
            printHelp();
            continue;
        }

        if (line == ":stats") {
            if (indexer.empty()) {
                std::cout << "  No documents indexed yet.\n\n";
            } else {
                mse::Statistics stats(indexer);
                stats.printReport(10);
            }
            continue;
        }

        if (line.rfind(":save", 0) == 0) {
            std::string path = line.size() > 6 ? line.substr(6) : savedIndexPath;
            // trim path
            path.erase(path.begin(),
                       std::find_if(path.begin(), path.end(), notSpace));
            if (path.empty()) path = savedIndexPath;

            if (indexer.empty()) {
                std::cout << "  Nothing to save - index is empty.\n\n";
            } else {
                mse::IndexSerializer::save(indexer, path);
                std::cout << "\n";
            }
            continue;
        }

        if (line.rfind(":load", 0) == 0) {
            std::string path = line.size() > 6 ? line.substr(6) : savedIndexPath;
            path.erase(path.begin(),
                       std::find_if(path.begin(), path.end(), notSpace));
            if (path.empty()) path = savedIndexPath;

            mse::IndexSerializer::load(indexer, path);
            std::cout << "  Vocabulary after load: " << indexer.vocabularySize() << " terms.\n\n";
            continue;
        }

        if (line.rfind(":index", 0) == 0) {
            std::string dir = line.size() > 7 ? line.substr(7) : defaultDocDir;
            dir.erase(dir.begin(),
                      std::find_if(dir.begin(), dir.end(), notSpace));
            if (dir.empty()) dir = defaultDocDir;

            try {
                int count = indexer.indexDirectory(dir);
                std::cout << "  [OK] Indexed " << count << " document(s). "
                          << "Vocabulary: " << indexer.vocabularySize() << " terms.\n\n";
            } catch (const std::exception& e) {
                std::cerr << "  [ERR] Error: " << e.what() << "\n\n";
            }
            continue;
        }

        if (line.rfind(":autocomplete", 0) == 0 || line.rfind(":ac", 0) == 0) {
            size_t spacePos = line.find(' ');
            std::string prefix = (spacePos != std::string::npos)
                                  ? line.substr(spacePos + 1) : "";
            // normalize prefix
            prefix = normalizer.normalizeWord(prefix);

            if (prefix.empty()) {
                std::cout << "  Usage: :autocomplete <prefix>\n\n";
                continue;
            }

            auto suggestions = engine.autocomplete(prefix, 10);
            if (suggestions.empty()) {
                std::cout << "  No suggestions for prefix: \"" << prefix << "\"\n\n";
            } else {
                std::cout << "  Suggestions for \"" << prefix << "\":\n";
                for (const auto& s : suggestions) {
                    std::cout << "    * " << s << "\n";
                }
                std::cout << "\n";
            }
            continue;
        }

        // -- Unknown command ------------------------------------------------
        if (!line.empty() && line[0] == ':') {
            std::cout << "  Unknown command: " << line
                      << "  (type :help for help)\n\n";
            continue;
        }

        // -- Query ----------------------------------------------------------
        if (indexer.empty()) {
            std::cout << "  Index is empty. Use :index <dir> to index documents first.\n\n";
            continue;
        }

        mse::ParsedQuery query = parser.parse(line);

        if (query.terms.empty()) {
            std::cout << "  Query parsed to empty - please enter valid search terms.\n\n";
            continue;
        }

        std::cout << "  [" << queryTypeName(query.type) << " query]  terms: ";
        for (const auto& t : query.terms) std::cout << "\"" << t << "\" ";
        std::cout << "\n";

        auto results = engine.search(query);
        printResults(results, line);
    }

    return 0;
}
