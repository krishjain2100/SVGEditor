#include "window/icons.hpp"
#include "window/mainwindow.hpp"
#include <QActionGroup>
#include <QColorDialog>
#include <QDoubleSpinBox>
#include <QDoubleValidator>
#include <QFontDatabase>
#include <QFontInfo>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <algorithm>
#include <iterator>

namespace {
    QString widthText(double width) { return width > 0.0 ? QString::number(width, 'g', 4) + " px" : QString("None"); }

    constexpr int kFontButtonWidth = 180;
    // For the buttons next to the font size, which also take any other value.
    constexpr double kFontSizes[] = {8, 10, 12, 14, 16, 18, 24, 32, 40, 48, 64, 80, 96, 128, 160, 200, 300};
}

void MainWindow::createStyleBar() {
    fill_button_ = createButton("Fill", "Change the fill color", &MainWindow::pickFillColor);
    no_fill_button_ = createButton("No Fill", "Remove the fill", &MainWindow::removeFill);
    no_fill_button_->setIcon(Icons::swatch(QColor()));
    stroke_button_ = createButton("Stroke", "Change the stroke color", &MainWindow::pickStrokeColor);
    createStrokeWidthButton();
    createFontControls();

    auto *bar = new QToolBar("Style", this);
    bar->setMovable(false);
    // The Mac style puts the arrow of a menu below the text. The stroke width has an arrow in
    // its text instead.
    bar->setStyleSheet(QString(kFlatButtons) +
                       "QToolButton { font-size: 13px; }"
                       "QToolButton::menu-indicator { image: none; }"
                       "QLineEdit, QPushButton { border: 1px solid rgba(128, 128, 128, 130); border-radius: 4px; font-size: 15px; }"
                       "QLineEdit { background: transparent; }"
                       "QPushButton { text-align: left; }"
                       "QPushButton:hover { border-color: rgb(128, 128, 128); }"
                       "QPushButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: center right; right: 8px; width: 10px; height: 10px; }"
                       "QLineEdit:focus { border-color: rgb(26, 115, 232); }");
    bar->addWidget(createHistoryButtons());
    bar->addSeparator();
    bar->addWidget(fill_button_);
    bar->addWidget(no_fill_button_);
    bar->addSeparator();
    stroke_controls_ = {bar->addWidget(stroke_button_), bar->addWidget(stroke_width_button_)};
    font_controls_ = {bar->addWidget(font_button_), bar->addWidget(font_size_controls_), bold_action_, italic_action_};
    for (auto *action : {bold_action_, italic_action_}) {
        bar->addAction(action);
        QWidget *button = bar->widgetForAction(action);
        button->setFixedSize(30, 30);
        button->setStyleSheet(action == bold_action_ ? "font-size: 16px; font-weight: bold;" : "font-size: 16px; font-style: italic; font-family: Georgia;");
    }
    bar->addSeparator();
    for (auto *action : {front_action_, back_action_}) {
        bar->addAction(action);
        qobject_cast<QToolButton *>(bar->widgetForAction(action))->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    }
    addToolBar(Qt::TopToolBarArea, bar);
}

QWidget *MainWindow::createHistoryButtons() {
    history_buttons_ = new QWidget(this);
    auto *layout = new QHBoxLayout(history_buttons_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    for (auto *action : {undo_action_, redo_action_}) {
        action->setIconVisibleInMenu(false);
        auto *button = new QToolButton;
        button->setDefaultAction(action);
        button->setIconSize(QSize(22, 22));
        button->setFixedSize(32, 32);
        layout->addWidget(button);
    }
    return history_buttons_;
}

void MainWindow::createStrokeWidthButton() {
    auto *menu = new QMenu(this);
    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->setSpacing(0);
    panel->setStyleSheet(kFlatButtons);

    QList<QToolButton *> presets;
    for (const double width : {0.0, 1.0, 2.0, 4.0, 6.0, 10.0, 16.0}) {
        auto *preset = new QToolButton;
        preset->setText(widthText(width));
        preset->setProperty("strokeWidth", width);  // "width" is the size of the button itself
        preset->setIconSize(QSize(120, 22));
        preset->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        preset->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(preset, &QToolButton::clicked, this, [this, menu, width] {
            canvas_->setSelectionStrokeWidth(width);
            menu->close();
        });
        layout->addWidget(preset);
        presets.append(preset);
    }

    stroke_width_slider_ = new QSlider(Qt::Horizontal);
    stroke_width_slider_->setRange(0, 50);
    // One drag is one undo step, although the shapes follow the slider.
    connect(stroke_width_slider_, &QSlider::sliderPressed, this, [this] { ++slider_drag_; });
    connect(stroke_width_slider_, &QSlider::valueChanged, this, [this](int width) {
        if (!stroke_width_slider_->isSliderDown()) ++slider_drag_;
        canvas_->setSelectionStrokeWidth(width, slider_drag_);
    });

    stroke_width_box_ = new QDoubleSpinBox;
    stroke_width_box_->setRange(0.0, 1000.0);
    stroke_width_box_->setSuffix(" px");
    stroke_width_box_->setKeyboardTracking(false);  // Typing "12" is one change, not two
    connect(stroke_width_box_, &QDoubleSpinBox::valueChanged, this, [this](double width) { canvas_->setSelectionStrokeWidth(width); });

    auto *exact = new QHBoxLayout;
    exact->setContentsMargins(4, 8, 4, 0);
    exact->addWidget(stroke_width_slider_);
    exact->addWidget(stroke_width_box_);
    layout->addLayout(exact);

    auto *action = new QWidgetAction(menu);
    action->setDefaultWidget(panel);
    menu->addAction(action);
    connect(menu, &QMenu::aboutToShow, this, [this, presets] {
        for (auto *preset : presets) {
            preset->setIcon(Icons::stroke(preset->property("strokeWidth").toDouble(), palette().color(QPalette::WindowText), preset->iconSize()));
        }
    });

    stroke_width_button_ = new QToolButton(this);
    stroke_width_button_->setIconSize(QSize(36, 22));
    stroke_width_button_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    stroke_width_button_->setPopupMode(QToolButton::InstantPopup);
    stroke_width_button_->setMenu(menu);
    stroke_width_button_->setToolTip("Width of the stroke");
    stroke_width_button_->setStatusTip(stroke_width_button_->toolTip());
}

void MainWindow::createFontControls() {
    fonts_ = new QActionGroup(this);
    font_button_ = new QPushButton(this);
    font_button_->setFixedSize(kFontButtonWidth, 30);  // So that the rest of the bar stays in place
    font_button_->setFocusPolicy(Qt::NoFocus);  // Leaves a text that is being typed alone
    auto *menu = new QMenu(this);
    menu->setMinimumWidth(kFontButtonWidth);
    // Fonts differ in height, but the rows should not.
    menu->setStyleSheet("QMenu { padding: 6px; }"
                        "QMenu::item { height: 30px; padding: 0px 24px 0px 16px; border-radius: 4px; }"
                        "QMenu::item:selected { background: rgb(26, 115, 232); color: white; }"
                        "QMenu::indicator { width: 14px; height: 14px; left: 8px; }");
    font_button_->setMenu(menu);
    font_button_->setToolTip("Font");
    font_button_->setStatusTip("Change the font");
    // A computer can have hundreds of fonts. These are common, so a drawing also looks right elsewhere.
    for (const char *family : {"Arial", "Helvetica", "Verdana", "Trebuchet MS", "Times New Roman", "Georgia", "Palatino",
                               "Courier New", "Comic Sans MS", "Impact"}) {
        if (QFontDatabase::hasFamily(family)) addFont(family);
    }

    font_size_edit_ = new QLineEdit;
    font_size_edit_->setValidator(new QDoubleValidator(1.0, 1000.0, 2, font_size_edit_));
    font_size_edit_->setAlignment(Qt::AlignCenter);
    font_size_edit_->setFixedSize(48, 30);
    font_size_edit_->setToolTip("Font size");
    connect(font_size_edit_, &QLineEdit::editingFinished, this, [this] {
        const double size = font_size_edit_->text().toDouble();
        if (size > 0.0 && size != canvas_->selectionFontSize()) canvas_->setSelectionFontSize(size);
    });
    connect(font_size_edit_, &QLineEdit::returnPressed, canvas_, qOverload<>(&QWidget::setFocus));

    font_size_controls_ = new QWidget(this);
    font_size_controls_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    auto *layout = new QHBoxLayout(font_size_controls_);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(2);
    auto *smaller = createButton("\u2212", "Smaller text", &MainWindow::decreaseFontSize);
    auto *larger = createButton("+", "Larger text", &MainWindow::increaseFontSize);
    for (auto *button : {smaller, larger}) {
        button->setFixedSize(26, 26);
        button->setStyleSheet("font-size: 17px; padding: 0px;");
    }
    layout->addWidget(smaller);
    layout->addWidget(font_size_edit_);
    layout->addWidget(larger);

    const auto add_toggle = [this](const QString &text, const QString &tip, QKeySequence::StandardKey key, void (Canvas::*apply)(bool)) {
        auto *action = new QAction(text, this);
        action->setCheckable(true);
        action->setShortcut(key);
        action->setToolTip(tip);
        connect(action, &QAction::triggered, canvas_, apply);
        return action;
    };
    bold_action_ = add_toggle("B", "Bold", QKeySequence::Bold, &Canvas::setSelectionBold);
    italic_action_ = add_toggle("I", "Italic", QKeySequence::Italic, &Canvas::setSelectionItalic);
}

QAction *MainWindow::addFont(const QString &family) {
    QAction *action = fonts_->addAction(family);
    action->setCheckable(true);
    QFont font(family);  // Each font is listed in its own style
    font.setPixelSize(16);
    action->setFont(font);
    connect(action, &QAction::triggered, this, [this, family] { canvas_->setSelectionFontFamily(family); });
    font_button_->menu()->addAction(action);
    return action;
}

void MainWindow::decreaseFontSize() {
    const auto next = std::lower_bound(std::begin(kFontSizes), std::end(kFontSizes), canvas_->selectionFontSize());
    if (next != std::begin(kFontSizes)) canvas_->setSelectionFontSize(*std::prev(next));
}

void MainWindow::increaseFontSize() {
    const auto next = std::upper_bound(std::begin(kFontSizes), std::end(kFontSizes), canvas_->selectionFontSize());
    if (next != std::end(kFontSizes)) canvas_->setSelectionFontSize(*next);
}

void MainWindow::showFont(const QFont &font) {
    // The font that is really used, which an opened file may bring.
    const QString family = QFontInfo(font).family();
    QAction *action = nullptr;
    for (auto *candidate : fonts_->actions()) {
        if (candidate->text() == family) action = candidate;
    }
    // The system font has no proper name.
    const bool has_name = !QFontDatabase::isPrivateFamily(family);
    if (!action && has_name) action = addFont(family);
    if (action) action->setChecked(true);
    else if (fonts_->checkedAction()) fonts_->checkedAction()->setChecked(false);
    font_button_->ensurePolished();  // For the size of its own font
    const int room = kFontButtonWidth - 36;  // Next to the arrow
    const QString name = has_name ? family : QString("Default font");
    // The space keeps the name off the border: Qt ignores the padding of a button with a menu.
    font_button_->setText(" " + font_button_->fontMetrics().elidedText(name, Qt::ElideRight, room));
}

// Shows the style of the selection, or of the next shape if nothing is selected.
void MainWindow::updateStyleBar() {
    const QSignalBlocker blocks[] = {QSignalBlocker(stroke_width_slider_), QSignalBlocker(stroke_width_box_)};
    const bool can_fill = canvas_->canFillSelection();
    const bool can_stroke = canvas_->canStrokeSelection();
    const bool has_font = canvas_->canSetSelectionFont();
    fill_button_->setEnabled(can_fill);
    fill_button_->setIcon(Icons::swatch(can_fill ? canvas_->selectionFillColor() : Qt::transparent));
    no_fill_button_->setEnabled(canvas_->canRemoveSelectionFill());

    const double width = canvas_->selectionStrokeWidth();
    for (auto *action : stroke_controls_) action->setVisible(can_stroke);
    stroke_button_->setIcon(Icons::swatch(canvas_->selectionStrokeColor()));
    stroke_width_button_->setIcon(Icons::stroke(width, palette().color(QPalette::ButtonText), stroke_width_button_->iconSize()));
    stroke_width_button_->setText(widthText(width) + " \u25BE");
    stroke_width_slider_->setValue(qRound(width));
    stroke_width_box_->setValue(width);

    for (auto *action : font_controls_) action->setVisible(has_font);
    if (!has_font) return;
    const QFont font = canvas_->selectionFont();
    showFont(font);
    font_size_edit_->setText(QString::number(canvas_->selectionFontSize()));
    bold_action_->setChecked(font.bold());
    italic_action_->setChecked(font.italic());
}

void MainWindow::pickColor(const QString &name, const QColor &current, const QColor &fallback, void (Canvas::*apply)(const QColor &)) {
    const QColor color = QColorDialog::getColor(current.isValid() ? current : fallback, this, name + " Color");
    if (!color.isValid()) return;
    (canvas_->*apply)(color);
    showStatusAndUpdate(name + " color updated");
}
