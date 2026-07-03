#include "Document.h"

namespace mse {

Document::Document(DocId id, std::string name, std::string path, uint32_t termCount)
    : m_id(id)
    , m_name(std::move(name))
    , m_path(std::move(path))
    , m_termCount(termCount)
{}

} // namespace mse
