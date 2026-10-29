#include "storage/demo/calendar.h"
#include "storage/demo/demo_company.h"
#include "storage/demo/vocabulary.h"

#include <format>
#include <sstream>

namespace autopart::demo {
namespace {
std::vector<std::string> split_names(const char* names) {
    std::istringstream text(names);
    std::vector<std::string> split;
    std::string name;
    while (std::getline(text, name, '|')) {
        split.push_back(name);
    }
    return split;
}

int largest_purchase(int highest_stock) {
    if (highest_stock >= 60) {
        return 6;
    }
    return highest_stock >= 20 ? 4 : 2;
}

std::string draw_location(Dice& dice, char aisle) {
    std::string location(1, aisle);
    location += static_cast<char>('1' + dice.below(9));
    location += static_cast<char>('A' + dice.below(6));
    location += static_cast<char>('1' + dice.below(9));
    location += static_cast<char>('A' + dice.below(3));
    return location;
}

class PartGenerator {
public:
    explicit PartGenerator(DemoCompany& company)
        : company_(company),
          dice_(company.dice),
          insert_part_(company.database.prepare("INSERT OR IGNORE INTO parts VALUES (?,?,?,?,?)")) {}

    void generate(const Category& category, const std::string& brand, int sequence, char aisle) {
        DemoPart part;
        part.number = std::format("{}{}{:03}", brand, category.code, sequence);
        part.description = draw_description(category);
        part.price = dice_.chance(50) ? 95 : 49;
        part.price += dice_.between(category.lowest_price, category.highest_price) / 100 * 100;
        part.largest_purchase = largest_purchase(category.highest_stock);

        const Money list_price = part.price * dice_.between(120, 145) / 10000 * 100 + 99;
        insert_part_.bind_all(part.number, part.description, part.price, list_price, 350).execute();

        stock_branches(part, category.highest_stock, aisle);
        company_.parts.push_back(std::move(part));
    }

private:
    std::string draw_description(const Category& category) {
        const std::string vehicle = dice_.pick(vehicles);
        const auto variants = split_names(category.variants);
        const auto& variant = variants[dice_.below(static_cast<int>(variants.size()))];
        return std::format("{} {} - {}", category.name, variant, vehicle);
    }

    void stock_branches(DemoPart& part, int highest_stock, char aisle) {
        part.holdings.resize(company_.branch_codes.size());

        for (std::size_t branch_index = 0; branch_index < part.holdings.size(); ++branch_index) {
            if (!dice_.chance(branch_index == 0 ? 85 : 60)) {
                continue;
            }

            auto& holding = part.holdings[branch_index];
            holding.stock = dice_.below(highest_stock + 1);
            holding.location = draw_location(dice_, aisle);
            if (holding.stock == 0) {
                continue;
            }
            company_.movements.write(
                company_.branch_codes[branch_index],
                part.number,
                {.date = format_day(opening_day()),
                 .type = "REC",
                 .document = "OPENING",
                 .description = "Demo opening stock",
                 .quantity = holding.stock,
                 .balance = holding.stock}
            );
        }
    }

    DemoCompany& company_;
    Dice& dice_;
    Statement insert_part_;
};
}

void generate_parts(DemoCompany& company) {
    int range_count = 0;
    for (const auto& category : categories) {
        range_count += static_cast<int>(split_names(category.brands).size());
    }

    PartGenerator generator(company);
    int range_index = 0;
    int category_index = 0;

    for (const auto& category : categories) {
        const char aisle = static_cast<char>('A' + category_index++ % 8);

        for (const auto& brand : split_names(category.brands)) {
            const int part_count = 5000 / range_count + (range_index++ < 5000 % range_count ? 1 : 0);
            for (int sequence = 101; sequence < 101 + part_count; ++sequence) {
                generator.generate(category, brand, sequence, aisle);
            }
        }
    }
}
}
