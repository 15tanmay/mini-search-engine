#pragma once

#include "Indexer.h"

#include <string>

namespace mse {

/**
 * IndexSerializer handles saving and loading the inverted index to/from disk.
 *
 * File format (plain text, human-readable):
 *
 *   DOCS <count>
 *   DOC <id> <termCount> <name> <path>
 *   ...
 *   TERMS <count>
 *   TERM <word> <docCount>
 *     POSTING <docId> <freq> <posCount> <pos0> <pos1> ...
 *     ...
 *   ...
 *
 * This format is human-inspectable and avoids any endian issues.
 *
 * Complexity:
 *   - save: O(V * D_avg)  V = vocab, D_avg = avg docs per term
 *   - load: O(same)
 */
class IndexSerializer {
public:
    /**
     * Save the current index state to filePath.
     * Returns true on success, false on I/O failure.
     */
    static bool save(const Indexer& indexer, const std::string& filePath);

    /**
     * Load index state from filePath into indexer (clears existing state first).
     * Returns true on success, false if file not found or format error.
     * On failure, indexer is left in a cleared state.
     */
    static bool load(Indexer& indexer, const std::string& filePath);
};

} // namespace mse
