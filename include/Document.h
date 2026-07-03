#pragma once

#include <string>
#include <cstdint>

namespace mse {

/**
 * Represents a single document that has been read from disk.
 * Holds the document's unique ID, display name, file path, and
 * the total number of tokens it contains (used for TF-IDF normalization).
 */
class Document {
public:
    using DocId = uint32_t;

    Document() = default;
    Document(DocId id, std::string name, std::string path, uint32_t termCount);

    DocId        id()        const noexcept { return m_id; }
    const std::string& name() const noexcept { return m_name; }
    const std::string& path() const noexcept { return m_path; }
    uint32_t     termCount() const noexcept { return m_termCount; }

    void setTermCount(uint32_t count) noexcept { m_termCount = count; }

private:
    DocId       m_id        = 0;
    std::string m_name;
    std::string m_path;
    uint32_t    m_termCount = 0;
};

} // namespace mse
