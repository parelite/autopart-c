#include "pickers/record_picker.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/text_conversion.h"

#include <algorithm>

namespace autopart::app {
namespace {
using Cells = std::vector<std::string>;

Cells customer_cells(const Customer& customer) {
    return {
        customer.code,
        customer.name,
        customer.address,
        customer.city,
        customer.postcode,
        customer.account_type,
        customer.branch
    };
}

Cells part_cells(const Part& part) {
    return {part.number, part.description, part.location, money(part.price), std::to_string(part.stock)};
}

Cells operator_cells(const Operator& counter_operator) {
    return {counter_operator.code, counter_operator.name};
}

Cells document_cells(const DocumentSummary& document) {
    return {
        document.number,
        document.branch,
        document.type,
        document.customer,
        document.date,
        money(document.total),
        money(document.outstanding)
    };
}

Cells draft_cells(const DraftSummary& draft) {
    return {draft.id, draft.customer, draft.date, money(draft.total)};
}

Cells supplier_cells(const Supplier& supplier) {
    return {
        supplier.code,
        supplier.name,
        supplier.city,
        supplier.postcode,
        supplier.telephone,
        supplier.account_reference
    };
}

template <typename Record, typename ToCells>
std::vector<QStringList> table_rows(const std::vector<Record>& records, ToCells to_cells) {
    std::vector<QStringList> rows;

    for (const auto& record : records) {
        QStringList row;
        for (const auto& cell : to_cells(record)) {
            row << to_qstring(cell);
        }
        rows.push_back(row);
    }
    return rows;
}

bool has_every_word(const QStringList& row, const QStringList& words) {
    const auto text = row.join(' ');
    return std::all_of(words.begin(), words.end(), [&text](const QString& word) {
        return text.contains(word, Qt::CaseInsensitive);
    });
}

auto search_in(const std::vector<QStringList>& rows) {
    return [rows](const QString& typed, std::size_t limit) {
        const auto words = typed.split(' ', Qt::SkipEmptyParts);
        std::vector<QStringList> matches;

        for (const auto& row : rows) {
            if (matches.size() == limit) {
                break;
            }
            if (has_every_word(row, words)) {
                matches.push_back(row);
            }
        }
        return matches;
    };
}

std::optional<QStringList>
choose_record(QWidget* owner, const RecordList& records, const QString& typed = {}) {
    RecordPicker picker(owner, records, typed);
    if (picker.exec() != QDialog::Accepted) {
        return {};
    }
    return picker.chosen_row();
}

std::optional<std::string>
choose_code(QWidget* owner, const RecordList& records, const std::string& typed = "") {
    const auto row = choose_record(owner, records, to_qstring(typed));
    if (!row) {
        return {};
    }
    return trimmed_string(row->front());
}

template <typename Find> std::optional<std::string> exact_match(Find find) {
    try {
        return find();
    } catch (const std::exception&) {
        return {};
    }
}
}

int choose_row(
    QWidget* owner,
    const QString& title,
    const std::vector<Column>& columns,
    const std::vector<QStringList>& values,
    const QString& search
) {
    const auto chosen = choose_record(owner, {title, columns, search_in(values)}, search);
    if (!chosen) {
        return -1;
    }
    return static_cast<int>(std::find(values.begin(), values.end(), *chosen) - values.begin());
}

std::optional<std::string> choose_customer(QWidget* owner, TradingStore& store, const std::string& search) {
    const std::vector<Column> columns{
        {"Account", 70},
        {"Customer", 190},
        {"Address", 150},
        {"City", 90},
        {"Zip Code", 60},
        {"Type", 60},
        {"Branch", 60}
    };
    const auto find_customers = [&store](const QString& typed, int limit) {
        return table_rows(store.customers(trimmed_string(typed), limit), customer_cells);
    };
    return choose_code(owner, {"Customer Search", columns, find_customers}, search);
}

std::optional<std::string> choose_part(QWidget* owner, TradingStore& store, const std::string& search) {
    const std::vector<Column> columns{
        {"Part Number", 110},
        {"Description", 250},
        {"Bin Loc", 70},
        {"Unit Price", 80, true},
        {"Free Stock", 80, true}
    };
    const auto find_parts = [&store](const QString& typed, int limit) {
        return table_rows(store.parts(trimmed_string(typed), limit), part_cells);
    };
    return choose_code(owner, {"Product Search", columns, find_parts}, search);
}

std::optional<std::string> choose_operator(QWidget* owner, TradingStore& store, const std::string& search) {
    const auto rows = table_rows(store.operators(), operator_cells);
    return choose_code(
        owner, {"Operator Search", {{"Operator", 90}, {"Name", 300}}, search_in(rows)}, search
    );
}

std::optional<std::string> choose_document(QWidget* owner, TradingStore& store, const std::string& customer) {
    const std::vector<Column> columns{
        {"Document", 110},
        {"Branch", 60},
        {"Type", 70},
        {"Account", 70},
        {"Date", 80},
        {"Total", 80, true},
        {"Outstanding", 90, true}
    };
    const auto find_documents = [&store, &customer](const QString& typed, int limit) {
        return table_rows(store.documents(trimmed_string(typed), customer, limit), document_cells);
    };
    return choose_code(owner, {"Invoice / Credit Note Search", columns, find_documents});
}

std::optional<SaleDraft> choose_draft(QWidget* owner, TradingStore& store, const std::string& kind) {
    const QString title =
        kind == "QUOTE" ? "Quotations - select to recover" : "Suspended Transactions - select to recover";
    const std::vector<Column> columns{
        {"Document", 140}, {"Account", 100}, {"Date", 100}, {"Total", 90, true}
    };
    const auto rows = table_rows(store.drafts(kind), draft_cells);

    const auto id = choose_code(owner, {title, columns, search_in(rows)});
    if (!id) {
        return {};
    }
    return store.load_draft(*id);
}

std::optional<std::string> choose_branch(QWidget* owner, TradingStore& store) {
    const std::vector<Column> columns{
        {"Branch", 80}, {"Name", 150}, {"Address", 320}, {"Telephone", 120}, {"Status", 80}
    };
    const auto branch_cells = [&store](const Branch& branch) -> Cells {
        const auto address = branch.address + ", " + branch.city + " " + branch.postcode;
        const auto status = branch.code == store.branch().code ? "Current" : "";
        return {branch.code, branch.name, address, branch.telephone, status};
    };
    const auto rows = table_rows(store.branches(), branch_cells);
    return choose_code(owner, {"Change Branch", columns, search_in(rows)});
}

std::optional<std::string> choose_supplier(QWidget* owner, TradingStore& store, const std::string& search) {
    const std::vector<Column> columns{
        {"Supplier", 80},
        {"Name", 220},
        {"City", 110},
        {"Zip Code", 70},
        {"Telephone", 110},
        {"Our account", 100}
    };
    const auto find_suppliers = [&store](const QString& typed, int limit) {
        return table_rows(store.suppliers(trimmed_string(typed), limit), supplier_cells);
    };
    return choose_code(owner, {"Supplier Search", columns, find_suppliers}, search);
}

std::optional<std::string> resolve_customer(QWidget* owner, TradingStore& store, const std::string& typed) {
    const auto code = exact_match([&] { return store.customer(typed).code; });
    return code ? code : choose_customer(owner, store, typed);
}

std::optional<std::string> resolve_part(QWidget* owner, TradingStore& store, const std::string& typed) {
    const auto number = exact_match([&] { return store.part(typed).number; });
    return number ? number : choose_part(owner, store, typed);
}

std::optional<std::string> resolve_operator(QWidget* owner, TradingStore& store, const std::string& typed) {
    const auto code = exact_match([&] { return store.find_operator(typed).code; });
    return code ? code : choose_operator(owner, store, typed);
}

std::optional<std::string> resolve_supplier(QWidget* owner, TradingStore& store, const std::string& typed) {
    const auto code = exact_match([&] { return store.supplier(typed).code; });
    return code ? code : choose_supplier(owner, store, typed);
}
}
