#ifndef STARTPAGE_H
#define STARTPAGE_H

#include <QWidget>

#include "gamesetup.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;

// The start screen: edits a GameSetup and emits startRequested() when Start is pressed.
class StartPage : public QWidget {
    Q_OBJECT

    GameSetup m_setup;
    QRadioButton* m_modes[3];
    QSpinBox* m_width;
    QSpinBox* m_height;
    QLabel* m_hint;
    QCheckBox* m_humanStarts;
    QPushButton* m_start;

    void applyMode(GameMode mode);   // spinner ranges, enabled state and hint for a mode

signals:
    void startRequested(const GameSetup& setup);

public:
    explicit StartPage(QWidget* parent = nullptr);

    [[nodiscard]] GameSetup setup() const;       // what the controls say now
    void setSetup(const GameSetup& setup);         // fills the controls
    void focusStart();
};

#endif // STARTPAGE_H
