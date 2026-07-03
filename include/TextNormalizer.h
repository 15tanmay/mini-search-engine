#pragma once

#include <string>
#include <vector>

namespace mse {

/**
 * Utilities for text normalization.
 * All methods are stateless and thread-safe.
 *
 * Normalization pipeline:
 *   raw text → lowercase → strip punctuation → collapse whitespace → tokenize
 */
class TextNormalizer {
public:
    TextNormalizer() = default;

    /**
     * Full normalization: lowercase + remove non-alpha/space characters
     * + collapse multiple spaces into one.
     */
    [[nodiscard]] std::string normalize(const std::string& text) const;

    /**
     * Tokenize a (already-normalized) string on whitespace.
     * Returns tokens in order, preserving duplicates.
     */
    [[nodiscard]] std::vector<std::string> tokenize(const std::string& text) const;

    /**
     * Convenience: normalize then tokenize in one call.
     */
    [[nodiscard]] std::vector<std::string> normalizeAndTokenize(const std::string& text) const;

    /**
     * Normalize a single word (lowercase + strip non-alpha).
     */
    [[nodiscard]] std::string normalizeWord(const std::string& word) const;
};

} // namespace mse
