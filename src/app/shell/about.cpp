#include "shell/about.h"
#include "style/message.h"

namespace autopart::app {
void about(QWidget* owner) {
    inform(
        owner,
        "AutoPart parts counter\n\n"
        "Main menu: F1 to F10 open the screen shown on each button. Right-click a button to change it.\n"
        "Sale: F2 sell, F3 remove line, F5 search, F7 full product, F8 quote, F9 suspend, F11 / F12 previous "
        "and next step. "
        "Quit closes the sale window.\n"
        "Side panel: Alt+1 to Alt+9 open the numbered entries.\n"
        "Branch: Ctrl+B changes the branch this counter trades at. Stock, bin locations and document numbers "
        "are the "
        "branch's; customer accounts are shared.\n\n"
        "The reference database contains demo records. Card terminals and pay-by-link payments are simulated."
    );
}
}
