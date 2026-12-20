#include "startpage.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QFormLayout>

namespace {

constexpr GameMode Modes[] = { GameMode::ThreeInARow, GameMode::FourInARow, GameMode::FiveInARow };

} // namespace

StartPage::StartPage(QWidget* parent) : QWidget(parent)
{
    auto* group = new QGroupBox(tr("New game"), this);
    auto* groupLayout = new QVBoxLayout(group);

    const QString labels[] = { tr("3 in a row (3 x 3 board)"), tr("4 in a row"), tr("5 in a row") };
    for (int i = 0; i < 3; ++i) {
        m_modes[i] = new QRadioButton(labels[i], group);
        groupLayout->addWidget(m_modes[i]);
        connect(m_modes[i], &QRadioButton::clicked, this, [this, i] {
            // Switching mode resets the size to that mode's default; keep the checkbox as it is.
            m_setup = withMode(setup(), Modes[i]);
            setSetup(m_setup);
        });
    }

    m_width = new QSpinBox(group);
    m_height = new QSpinBox(group);
    auto* form = new QFormLayout;
    form->addRow(tr("Width:"), m_width);
    form->addRow(tr("Height:"), m_height);
    groupLayout->addLayout(form);

    m_hint = new QLabel(group);
    m_hint->setWordWrap(true);
    groupLayout->addWidget(m_hint);

    m_humanStarts = new QCheckBox(tr("I start the game"), this);
    m_start = new QPushButton(tr("Start"), this);
    m_start->setDefault(true);
    connect(m_start, &QPushButton::clicked, this, [this] {
        m_setup = setup();
        emit startRequested(m_setup);
    });

    auto* column = new QVBoxLayout;
    column->addWidget(group);
    column->addWidget(m_humanStarts);
    column->addWidget(m_start, 0, Qt::AlignRight);

    // Centre the column; it keeps its natural width.
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(1);
    outer->addLayout(column);
    outer->addStretch(1);
    column->setContentsMargins(0, 0, 0, 0);
    group->setMinimumWidth(320);

    setSetup(m_setup);
}

GameSetup StartPage::setup() const
{
    GameSetup s = m_setup;
    for (int i = 0; i < 3; ++i) {
        if (m_modes[i]->isChecked()) {
            s.mode = Modes[i];
        }
    }
    s.width = m_width->value();
    s.height = m_height->value();
    s.humanStarts = m_humanStarts->isChecked();
    return s;
}

void StartPage::applyMode(const GameMode mode)
{
    const SideRange r = sideRange(mode);
    m_width->setRange(r.min, r.max);
    m_height->setRange(r.min, r.max);
    const bool editable = r.min != r.max;
    m_width->setEnabled(editable);
    m_height->setEnabled(editable);
    m_hint->setText(editable ? tr("Board side: %1 to %2 cells.").arg(r.min).arg(r.max)
                             : tr("The board is always 3 x 3."));
}

void StartPage::setSetup(const GameSetup& setup)
{
    m_setup = setup;
    for (int i = 0; i < 3; ++i) {
        m_modes[i]->setChecked(Modes[i] == setup.mode);
    }
    applyMode(setup.mode);
    const GameRules rules = setup.rules();   // clamped to the mode's range
    m_width->setValue(rules.width);
    m_height->setValue(rules.height);
    m_humanStarts->setChecked(setup.humanStarts);
}

void StartPage::focusStart() { m_start->setFocus(); }
