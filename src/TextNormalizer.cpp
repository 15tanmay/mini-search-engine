#include "TextNormalizer.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace mse {

std::string TextNormalizer::normalize(const std::string& text) const {
    std::string result;
    result.reserve(text.size());

    bool lastWasSpace = true; // treat start-of-string as space to strip leading spaces

    for (unsigned char ch : text) {
        if (std::isalpha(ch)) {
            result += static_cast<char>(std::tolower(ch));
            lastWasSpace = false;
        } else {
            // Any non-alpha character (punctuation, digit, whitespace) becomes a space
            if (!lastWasSpace) {
                result += ' ';
                lastWasSpace = true;
            }
        }
    }

    // Trim trailing space
    if (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }

    return result;
}

std::vector<std::string> TextNormalizer::tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::istringstream stream(text);
    std::string token;
    while (stream >> token) {
        tokens.push_back(std::move(token));
    }
    return tokens;
}

std::vector<std::string> TextNormalizer::normalizeAndTokenize(const std::string& text) const {
    return tokenize(normalize(text));
}

std::string TextNormalizer::normalizeWord(const std::string& word) const {
    std::string result;
    result.reserve(word.size());
    for (unsigned char ch : word) {
        if (std::isalpha(ch)) {
            result += static_cast<char>(std::tolower(ch));
        }
    }
    return result;
}

} // namespace mse
