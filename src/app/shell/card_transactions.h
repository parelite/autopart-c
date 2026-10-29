#pragma once

class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
void card_transactions(QWidget* owner, TradingStore& store);
}
