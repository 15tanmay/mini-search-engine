#include "IndexSerializer.h"

#include <fstream>
#include <sstream>
#include <iostream>

namespace mse {

bool IndexSerializer::save(const Indexer& indexer, const std::string& filePath) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        std::cerr << "[Serializer] Cannot open file for writing: " << filePath << "\n";
        return false;
    }

    const auto& docs = indexer.documents();
    out << "DOCS " << docs.size() << "\n";
    for (const auto& doc : docs) {
        // Format: DOC <id> <termCount> <name> <path>
        // name and path are space-delimited but may contain spaces — we encode them last
        out << "DOC " << doc.id() << " " << doc.termCount()
            << " " << doc.name() << " " << doc.path() << "\n";
    }

    const auto& index = indexer.invertedIndex();
    out << "TERMS " << index.size() << "\n";
    for (const auto& [term, postings] : index) {
        out << "TERM " << term << " " << postings.size() << "\n";
        for (const auto& [docId, posting] : postings) {
            out << "POSTING " << docId << " " << posting.frequency
                << " " << posting.positions.size();
            for (uint32_t pos : posting.positions) {
                out << " " << pos;
            }
            out << "\n";
        }
    }

    out.flush();
    if (!out.good()) {
        std::cerr << "[Serializer] Write error on file: " << filePath << "\n";
        return false;
    }

    std::cout << "[Serializer] Index saved to: " << filePath << "\n";
    return true;
}

bool IndexSerializer::load(Indexer& indexer, const std::string& filePath) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        std::cerr << "[Serializer] Cannot open index file: " << filePath << "\n";
        return false;
    }

    indexer.clear();

    std::string token;
    size_t docCount = 0;

    // ── Read DOCS block ────────────────────────────────────────────────────
    if (!(in >> token) || token != "DOCS") {
        std::cerr << "[Serializer] Format error: expected DOCS\n";
        return false;
    }
    in >> docCount;
    in.ignore();  // consume newline

    for (size_t i = 0; i < docCount; ++i) {
        std::string line;
        if (!std::getline(in, line)) {
            std::cerr << "[Serializer] Unexpected EOF reading documents\n";
            return false;
        }
        std::istringstream ls(line);
        std::string tag;
        Document::DocId id;
        uint32_t termCount;
        std::string name, path;

        ls >> tag >> id >> termCount >> name;
        // The rest of the line is the path (may contain spaces)
        std::getline(ls >> std::ws, path);

        if (tag != "DOC") {
            std::cerr << "[Serializer] Format error: expected DOC tag\n";
            return false;
        }

        indexer.addDocument(Document(id, name, path, termCount));
    }

    // ── Read TERMS block ───────────────────────────────────────────────────
    size_t termCount = 0;
    if (!(in >> token) || token != "TERMS") {
        std::cerr << "[Serializer] Format error: expected TERMS\n";
        return false;
    }
    in >> termCount;

    for (size_t i = 0; i < termCount; ++i) {
        std::string term;
        size_t postingCount;
        if (!(in >> token) || token != "TERM") {
            std::cerr << "[Serializer] Format error: expected TERM tag\n";
            return false;
        }
        in >> term >> postingCount;

        for (size_t j = 0; j < postingCount; ++j) {
            std::string ptag;
            Document::DocId docId;
            uint32_t freq;
            size_t posCount;

            if (!(in >> ptag) || ptag != "POSTING") {
                std::cerr << "[Serializer] Format error: expected POSTING tag\n";
                return false;
            }
            in >> docId >> freq >> posCount;

            std::vector<uint32_t> positions(posCount);
            for (size_t k = 0; k < posCount; ++k) {
                in >> positions[k];
            }

            indexer.addPosting(term, docId, freq, std::move(positions));
        }
    }

    std::cout << "[Serializer] Index loaded from: " << filePath << "\n";
    return true;
}

} // namespace mse
