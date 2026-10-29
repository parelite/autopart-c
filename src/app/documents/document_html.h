#pragma once

#include "sales/sale.h"

#include <iosfwd>

namespace autopart::app {
void write_document_html(std::ostream& html, const Document& document);
}
