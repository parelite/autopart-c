#pragma once

#include "sales/sale.h"

class QPrinter;

namespace autopart::app {
void print_document(const Document& document, QPrinter& printer);
}
