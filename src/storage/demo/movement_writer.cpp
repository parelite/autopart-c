#include "storage/demo/movement_writer.h"

namespace autopart::demo {
MovementWriter::MovementWriter(Database& database)
    : insert_(database.prepare(
          "INSERT INTO movements(branch,part,date,type,document,quantity,balance,description) VALUES "
          "(?,?,?,?,?,?,?,?)"
      )) {}

void MovementWriter::write(const std::string& branch, const std::string& part, const Movement& movement) {
    insert_
        .bind_all(
            branch,
            part,
            movement.date,
            movement.type,
            movement.document,
            movement.quantity,
            movement.balance,
            movement.description
        )
        .execute();
}
}
