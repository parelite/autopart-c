#pragma once

#include <QColor>

class QApplication;
class QFont;

// autopart.qss repeats these colours; keep the two in step.
namespace autopart::app::theme {
inline const QColor chrome{14, 13, 19};
inline const QColor desktop{19, 18, 25};
inline const QColor paper{27, 26, 35};
inline const QColor band{33, 32, 42};
inline const QColor raised{38, 37, 49};
inline const QColor hover{45, 43, 58};
inline const QColor selection{49, 40, 92};
inline const QColor border{43, 41, 54};
inline const QColor border_strong{65, 62, 82};

inline const QColor ink{233, 231, 241};
inline const QColor muted{150, 146, 168};
inline const QColor disabled_text{98, 95, 115};

inline const QColor accent{117, 82, 255};
inline const QColor accent_text{178, 163, 255};
inline const QColor on_accent{255, 255, 255};
inline const QColor part_note{248, 113, 113};

namespace print {
inline const QColor ink{27, 37, 53};
inline const QColor muted{75, 85, 101};
inline const QColor brand{44, 53, 91};
inline const QColor border{201, 209, 220};
inline const QColor band{232, 236, 244};
inline const QColor settled{20, 115, 44};
inline const QColor due{143, 29, 29};
}

QFont bold(QFont font);
QFont chip(QFont font);
void apply(QApplication& application);
}
