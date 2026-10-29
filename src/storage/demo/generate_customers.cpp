#include "storage/demo/demo_company.h"
#include "storage/demo/vocabulary.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <map>

namespace autopart::demo {
namespace {
std::string replace_token(std::string text, const std::string& token, const std::string& name) {
    const auto position = text.find(token);
    if (position != std::string::npos) {
        text.replace(position, token.size(), name);
    }
    return text;
}

std::string email_word(const std::string& text, std::size_t longest) {
    std::string word;
    for (const unsigned char character : text) {
        if (std::isalnum(character) && word.size() < longest) {
            word += static_cast<char>(std::tolower(character));
        }
    }
    return word;
}

Customer draw_customer(Dice& dice, const Town& town, const std::string& surname, const std::string& name) {
    Customer customer;
    customer.name = name;

    const std::string street = dice.pick(streets);
    customer.address = std::format("{} {}", dice.between(1, 2400), street);
    customer.city = town.name;
    customer.postcode = town.postcode;
    customer.state = town.state;

    if (dice.chance(55)) {
        customer.account_type = "ACCOUNT";
        customer.credit_limit = dice.pick(credit_limits);
    }

    const std::string sales_first_name = dice.pick(first_names);
    const std::string accounts_first_name = dice.pick(first_names);
    customer.sales_contact = sales_first_name + ' ' + surname;
    customer.accounts_contact =
        dice.chance(50) ? customer.sales_contact : accounts_first_name + ' ' + dice.pick(surnames);

    customer.telephone = std::format("{}-555-{:04}", town.area_code, dice.between(100, 9999));
    customer.email = email_word(accounts_first_name, 12) + '@' + email_word(name, 20) + ".example";
    customer.notes = dice.chance(10) ? dice.pick(customer_notes) : "";
    return customer;
}

void insert_customer(Statement& insert, const Customer& customer) {
    insert
        .bind_all(
            customer.code,
            customer.name,
            customer.address,
            customer.city,
            customer.postcode,
            customer.state,
            customer.sales_contact,
            customer.telephone,
            customer.accounts_contact,
            customer.email,
            customer.account_type,
            customer.credit_limit,
            customer.notes,
            customer.branch
        )
        .execute();
}
}

void generate_customers(DemoCompany& company) {
    auto& dice = company.dice;
    auto insert =
        company.database.prepare("INSERT OR IGNORE INTO customers VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
    const int last_branch_index = static_cast<int>(company.branch_codes.size()) - 1;
    std::map<char, int> customer_counts;

    while (company.customers.size() < 3000) {
        const auto& town = dice.pick(towns);
        const std::string surname = dice.pick(surnames);
        const auto name =
            replace_token(replace_token(dice.pick(name_forms), "{surname}", surname), "{town}", town.name);

        const char initial = name.front();
        int& customer_count = customer_counts[initial];
        if (customer_count == 600) {
            continue;
        }

        auto customer = draw_customer(dice, town, surname, name);
        customer.code = std::format("{}{}", initial, 400 + customer_count++);
        customer.branch = company.branch_codes[std::min(town.branch_index, last_branch_index)];
        insert_customer(insert, customer);
        company.customers.push_back({customer});
    }
}
}
