// =============================================================================
// TEAM CONTRACT — gui/main_window.cpp
// -----------------------------------------------------------------------------
// BUILDS the Qt UI and wires buttons to memsim::MemorySimulator + print_full_state.
//
// INCLUDE PATH: ../include/memsim/ from gui/ (one level up to project root).
//
// TABLE PARSING: invalid / empty rows are skipped when building vectors for the sim.
// DEMO ROWS: ctor seeds two holes + three segment rows — safe to remove for blank UI.
//
// IF YOU CHANGE LAYOUT OR SLOT BEHAVIOR → UPDATE README “GUI” + screenshots.
// =============================================================================

#include "main_window.hpp"  // MainWindow class declaration

#include "output_window.hpp"  // second top-level transcript + bar window

#include "../include/memsim/memory_reporter.hpp"  // print_full_state to string stream
#include "../include/memsim/memory_simulator.hpp"  // MemorySimulator core
#include "../include/memsim/types.hpp"  // Partition, SegmentDescriptor, FitPolicy

#include <QAbstractItemView>  // SelectRows, keyboard nav on tables
#include <QComboBox>  // policy and deallocate dropdowns
#include <QFrame>  // NoFrame on QScrollArea
#include <QFormLayout>  // label+control rows for total spin
#include <QGroupBox>  // titled sections for setup/allocate/dealloc
#include <QHBoxLayout>  // horizontal button rows
#include <QHeaderView>  // table header stretch
#include <QAction>  // View menu show/hide output
#include <QKeySequence>  // keyboard shortcuts
#include <QLabel>  // static text labels
#include <QLineEdit>  // process name single-line edit
#include <QMessageBox>  // modal warnings and info
#include <QPushButton>  // clickable actions
#include <QMenuBar>  // View → output window
#include <QScrollArea>  // scrollable form column (small screens)
#include <QShortcut>  // Ctrl+Enter allocate, F5 refresh
#include <QSizePolicy>  // table growth rules
#include <QStatusBar>  // persistent hints + transient feedback
#include <QString>  // Qt string type for UI text
#include <QSpinBox>  // integer spin for total memory
#include <QTableWidget>  // grid for holes and segments
#include <QTableWidgetItem>  // cell contents for tables
#include <QTextCursor>  // move cursor to end of log
#include <QTextEdit>  // multiline read-only log
#include <QVBoxLayout>  // vertical stack of groups

#include <QApplication>  // applyMemsimApplicationStyle + application-wide shortcuts
#include <QRegularExpression>  // P1 → P2 suggestion after each successful allocate
#include <QScreen>  // availableGeometry for placing OutputWindow
#include <QTimer>  // position output window after main window lays out
#include <algorithm>  // std::sort for stable descending row removal
#include <functional>  // std::greater
#include <sstream>  // std::ostringstream for print_full_state capture
#include <string>  // std::string for simulator errors
#include <vector>  // std::vector<Partition> / SegmentDescriptor builders

#include <QModelIndex>  // selectionModel()->selectedRows()

void applyMemsimApplicationStyle(QApplication* app) {  // one-time global Qt theme
    if (app == nullptr) {  // guard null
        return;  // nothing to style
    }  // end if
    app->setStyleSheet(QStringLiteral(R"(
        QWidget { color: #d2dce8; font-size: 13px; }
        QMainWindow { background: #141824; }
        QWidget#memsimCentral {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #1a2030, stop:1 #12161f);
        }
        QGroupBox {
            background-color: rgba(35, 42, 58, 0.92);
            border: 1px solid #3a4a63;
            border-radius: 10px;
            margin-top: 14px;
            padding: 14px 12px 12px 12px;
            font-weight: 600;
            color: #8ec9bc;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 8px;
            color: #6ee0c8;
        }
        QLabel { color: #c5d2e3; background: transparent; }
        QLineEdit, QSpinBox, QComboBox {
            background-color: #1e2636;
            border: 1px solid #3d4d66;
            border-radius: 6px;
            padding: 6px 10px;
            min-height: 20px;
            selection-background-color: #2d6a5c;
            selection-color: #f0fff8;
        }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
            border: 1px solid #4abf9c;
        }
        QComboBox::drop-down { border: none; width: 28px; }
        QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
            background: #2a3548; border: none; width: 22px; border-radius: 3px;
        }
        QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {
            background: #364458;
        }
        QTableWidget {
            background-color: #161b26;
            alternate-background-color: #1c2332;
            gridline-color: #2c3548;
            border: 1px solid #323d52;
            border-radius: 8px;
        }
        QTableWidget::item { padding: 6px; }
        QTableWidget::item:selected {
            background-color: #2d5a4e; color: #ecfff8;
        }
        QHeaderView::section {
            background-color: #252e3f;
            color: #9ecff0;
            padding: 8px;
            border: none;
            border-bottom: 2px solid #3a6b5c;
            font-weight: 600;
        }
        QTextEdit {
            background-color: #0d1017;
            color: #a8d9c6;
            border: 1px solid #2a3345;
            border-radius: 8px;
            padding: 8px;
            selection-background-color: #2d6a5c;
        }
        QPushButton {
            min-height: 34px;
            min-width: 96px;
            padding: 8px 18px;
            border-radius: 8px;
            font-weight: 600;
            border: 1px solid #4a5870;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #2c3648, stop:1 #232b3a);
            color: #e2eaf5;
        }
        QPushButton:hover {
            border-color: #5ec9a8;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #37475c, stop:1 #2c384a);
        }
        QPushButton:pressed {
            background-color: #1a222e;
            padding-top: 9px;
            padding-bottom: 7px;
        }
        QPushButton:disabled {
            background-color: #252a34;
            color: #6a7280;
            border-color: #353b48;
        }
        QPushButton#memsimBtnPrimary {
            border: 1px solid #4acf9a;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #2a8a70, stop:1 #1f6b56);
            color: #f2fff9;
        }
        QPushButton#memsimBtnPrimary:hover {
            border-color: #6ee0bc;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #349876, stop:1 #287a61);
        }
        QPushButton#memsimBtnSecondary {
            border: 1px solid #556688;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #343f54, stop:1 #2a3244);
            color: #dbe4f2;
        }
        QPushButton#memsimBtnDanger {
            border: 1px solid #c06060;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #9a3a3a, stop:1 #722a2a);
            color: #ffecec;
        }
        QPushButton#memsimBtnDanger:hover {
            border-color: #e88888;
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #b04848, stop:1 #863434);
        }
        QScrollBar:vertical { width: 12px; background: #1a1f2a; border-radius: 6px; }
        QScrollBar::handle:vertical { background: #3d4d66; border-radius: 6px; min-height: 24px; }
        QScrollBar::handle:vertical:hover { background: #4f6080; }
        QScrollBar:horizontal { height: 12px; background: #1a1f2a; }
        QScrollBar::handle:horizontal { background: #3d4d66; border-radius: 6px; min-width: 24px; }
        QMessageBox { background-color: #1e2636; }
        QMessageBox QLabel { color: #d2dce8; }
        QSplitter::handle {
            background-color: #2d3a4d;
        }
        QSplitter::handle:horizontal { width: 5px; }
        QSplitter::handle:vertical { height: 6px; }
    )"));  // end setStyleSheet
}  // end applyMemsimApplicationStyle

namespace {  // file-local helper

// Append text at end of read-only log (moveCursor avoids append’s extra paragraph quirks).
void append_log(QTextEdit* log, const QString& text) {  // insert plain text at document end
    log->moveCursor(QTextCursor::End);  // position caret at end
    log->insertPlainText(text);  // append without replacing
}  // end append_log

// After allocating "P1", set field to "P2"; otherwise clear so the user types the next id.
void suggest_next_process_name(QLineEdit* procField, const QString& allocatedName) {  //
    if (procField == nullptr) {  //
        return;  //
    }  //
    const QRegularExpression re(QStringLiteral("^P\\s*(\\d+)$"), QRegularExpression::CaseInsensitiveOption);  //
    const QRegularExpressionMatch m = re.match(allocatedName.trimmed());  //
    if (m.hasMatch()) {  //
        procField->setText(QStringLiteral("P%1").arg(m.captured(1).toInt() + 1));  //
    } else {  //
        procField->clear();  //
    }  //
    procField->setFocus(Qt::OtherFocusReason);  // ready for the next process
}  // end suggest_next_process_name

}  // namespace

MainWindow::MainWindow() {  // construct and lay out all widgets
    setWindowTitle(QStringLiteral("memsim — controls"));  // main window: forms only
    setMinimumSize(720, 580);  // usable minimum without clipping tables

    auto* central = new QWidget(this);  // central widget host
    central->setObjectName(QStringLiteral("memsimCentral"));  // gradient background via QSS
    auto* root = new QVBoxLayout(central);  // outer layout: status is separate bar
    root->setContentsMargins(16, 4, 16, 16);  // top margin small: status bar sits below menu area
    root->setSpacing(0);  // splitter owns inner spacing

    setStatusBar(new QStatusBar(this));  // hints + transient messages (non-modal feedback)
    setStatusMessage(QStringLiteral("Controls here — transcript & map in the Output window. View → Output (Ctrl+Shift+O). F5 refreshes."),  //
                       0);  //

    auto* topPanel = new QWidget;  // scrollable column: steps 1–3
    auto* topLay = new QVBoxLayout(topPanel);  // stack group boxes vertically
    topLay->setContentsMargins(0, 0, 4, 0);  // slight right pad vs scrollbar
    topLay->setSpacing(12);  // between group boxes

    // --- Group 1: total size + hole table + Apply --------------------------------
    auto* setup = new QGroupBox(QStringLiteral("1) Initial memory & holes"), topPanel);  // setup group box
    auto* setupLay = new QVBoxLayout(setup);  // vertical layout inside group
    auto* form = new QFormLayout();  // form for labeled spin
    total_spin_ = new QSpinBox(setup);  // create spin on setup as parent
    total_spin_->setRange(1, 1'000'000'000);  // allow large address spaces
    total_spin_->setValue(1000);  // default demo total
    total_spin_->setToolTip(QStringLiteral("Total size of the simulated address space (same units everywhere)."));  // help
    total_spin_->setAccessibleName(QStringLiteral("Total memory size"));  // screen readers
    form->addRow(QStringLiteral("Total memory size (units)"), total_spin_);  // label + spin row

    holes_table_ = new QTableWidget(0, 2, setup);  // dynamic rows, two columns
    holes_table_->setAlternatingRowColors(true);  // zebra rows (styled via QSS)
    holes_table_->setSelectionBehavior(QAbstractItemView::SelectRows);  // row-wise selection
    holes_table_->setSelectionMode(QAbstractItemView::ExtendedSelection);  // shift+arrows / shift+click
    holes_table_->setMinimumHeight(130);  // always show a few rows without cramping
    holes_table_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);  // grow with splitter
    holes_table_->setHorizontalHeaderLabels({QStringLiteral("Start"), QStringLiteral("Size")});  // column titles
    holes_table_->horizontalHeader()->setStretchLastSection(true);  // size column fills width
    holes_table_->setToolTip(QStringLiteral("Each row is one free hole (start address and length). Must not overlap."));  //

    auto* holeBtns = new QHBoxLayout();  // row for hole actions
    auto* addHole = new QPushButton(QStringLiteral("Add hole row"), setup);  // add row button
    addHole->setObjectName(QStringLiteral("memsimBtnSecondary"));  // outlined style
    addHole->setToolTip(QStringLiteral("Append another start/size row to the hole list."));  //
    auto* removeHole = new QPushButton(QStringLiteral("Remove selected"), setup);  // delete row(s)
    removeHole->setObjectName(QStringLiteral("memsimBtnSecondary"));  //
    removeHole->setToolTip(QStringLiteral("Delete highlighted hole row(s). Shift+click or drag to select multiple."));  //
    auto* apply = new QPushButton(QStringLiteral("Apply setup"), setup);  // commit holes button
    apply->setObjectName(QStringLiteral("memsimBtnPrimary"));  // teal accent
    apply->setToolTip(QStringLiteral("Validate holes and lock memory — required before allocation."));  //
    holeBtns->addWidget(addHole);  //
    holeBtns->addWidget(removeHole);  //
    holeBtns->addWidget(apply);  // primary commit
    holeBtns->addStretch();  // push buttons left

    setupLay->addLayout(form);  // total spin form
    setupLay->addWidget(new QLabel(
        QStringLiteral("Enter each free hole (non-overlapping). Select row(s), then Remove selected — or Add row. "
                       "Re-apply setup after changing holes if you already clicked Apply."),
        setup));  // helper caption
    setupLay->addWidget(holes_table_);  // hole grid
    setupLay->addLayout(holeBtns);  // buttons under table

    connect(addHole, &QPushButton::clicked, this, &MainWindow::onAddHoleRow);  // wire add row
    connect(removeHole, &QPushButton::clicked, this, &MainWindow::onRemoveHoleRows);  // wire remove
    connect(apply, &QPushButton::clicked, this, &MainWindow::onApplySetup);  // wire apply

    // --- Group 2: process name + segments + policy + Allocate --------------------
    auto* alloc = new QGroupBox(QStringLiteral("2) Allocate process"), topPanel);  // allocate group
    auto* allocLay = new QVBoxLayout(alloc);  // vertical inside allocate group
    proc_name_ = new QLineEdit(alloc);  // process name field
    proc_name_->setPlaceholderText(QStringLiteral("e.g. P1"));  // hint text
    proc_name_->setToolTip(QStringLiteral("Process id for the next allocation (must be unique among running processes)."));  //
    proc_name_->setClearButtonEnabled(true);  // quick clear (Qt 5.2+)
    proc_name_->setAccessibleName(QStringLiteral("Process name"));  //
    allocLay->addWidget(new QLabel(QStringLiteral("Process name (unique per load):"), alloc));  // label
    allocLay->addWidget(proc_name_);  // name editor
    {
        auto* hint = new QLabel(
            QStringLiteral("Each Allocate places one process. Use P1, then P2, P3, … — or any distinct names. "
                           "Click Allocate again for the next process (memory permitting)."),
            alloc);  //
        hint->setWordWrap(true);  //
        hint->setStyleSheet(QStringLiteral("color: #9aa8bc; font-size: 12px;"));  // secondary caption
        allocLay->addWidget(hint);  //
    }  //

    seg_table_ = new QTableWidget(0, 2, alloc);  // segment rows grid
    seg_table_->setAlternatingRowColors(true);  //
    seg_table_->setSelectionBehavior(QAbstractItemView::SelectRows);  //
    seg_table_->setSelectionMode(QAbstractItemView::ExtendedSelection);  //
    seg_table_->setMinimumHeight(130);  //
    seg_table_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);  //
    seg_table_->setHorizontalHeaderLabels({QStringLiteral("Segment"), QStringLiteral("Size")});  // headers
    seg_table_->horizontalHeader()->setStretchLastSection(true);  // stretch size column
    seg_table_->setToolTip(QStringLiteral("Segment name (e.g. Code) and size. All segments allocate together; failure rolls back."));  //

    auto* segBtns = new QHBoxLayout();  // segment table buttons row
    auto* addSeg = new QPushButton(QStringLiteral("Add segment row"), alloc);  // add segment row
    addSeg->setObjectName(QStringLiteral("memsimBtnSecondary"));  //
    addSeg->setToolTip(QStringLiteral("Add another segment row to this allocation request."));  //
    auto* removeSeg = new QPushButton(QStringLiteral("Remove segment"), alloc);  // delete selected rows
    removeSeg->setObjectName(QStringLiteral("memsimBtnSecondary"));  //
    removeSeg->setToolTip(QStringLiteral("Delete highlighted segment row(s). Shift+click to select multiple."));  //
    alloc_btn_ = new QPushButton(QStringLiteral("Allocate"), alloc);  // run allocation
    alloc_btn_->setObjectName(QStringLiteral("memsimBtnPrimary"));  //
    alloc_btn_->setToolTip(QStringLiteral("Place all segments using the chosen policy (Ctrl+Enter). Requires setup first."));  //
    alloc_btn_->setDefault(true);  // Enter key triggers when focus in dialog group (where supported)
    segBtns->addWidget(addSeg);  // add row
    segBtns->addWidget(removeSeg);  // remove selected segment rows
    segBtns->addWidget(alloc_btn_);  // allocate
    segBtns->addStretch();  // align buttons left, avoid stretching primary action oddly

    policy_ = new QComboBox(alloc);  // fit policy picker
    policy_->addItem(QStringLiteral("First-Fit"));  // index 0
    policy_->addItem(QStringLiteral("Best-Fit"));  // index 1
    policy_->setToolTip(QStringLiteral("Which hole to pick when multiple fit — affects fragmentation."));  //

    allocLay->addWidget(new QLabel(QStringLiteral("Segments:"), alloc));  // segments label
    allocLay->addWidget(seg_table_);  // segment grid
    allocLay->addLayout(segBtns);  // buttons under segments
    allocLay->addWidget(new QLabel(QStringLiteral("Allocation policy:"), alloc));  // policy label
    allocLay->addWidget(policy_);  // policy combo

    connect(addSeg, &QPushButton::clicked, this, &MainWindow::onAddSegmentRow);  // wire add segment
    connect(removeSeg, &QPushButton::clicked, this, &MainWindow::onRemoveSegmentRows);  // wire remove segments
    connect(alloc_btn_, &QPushButton::clicked, this, &MainWindow::onAllocate);  // wire allocate

    // --- Group 3: deallocate by process name -------------------------------------
    auto* deallocBox = new QGroupBox(QStringLiteral("3) Deallocate process"), topPanel);  // dealloc group
    auto* deLay = new QHBoxLayout(deallocBox);  // horizontal combo + button
    dealloc_ = new QComboBox(deallocBox);  // process name dropdown
    dealloc_->setToolTip(QStringLiteral("Choose a running process to remove entirely (frees all its segments)."));  //
    dealloc_btn_ = new QPushButton(QStringLiteral("Deallocate"), deallocBox);  // dealloc action
    dealloc_btn_->setObjectName(QStringLiteral("memsimBtnDanger"));  // destructive action
    dealloc_btn_->setToolTip(QStringLiteral("Free every segment of the selected process (asks for confirmation)."));  //
    deLay->addWidget(dealloc_, 1);  // combo stretches
    deLay->addWidget(dealloc_btn_);  // fixed-width button
    connect(dealloc_btn_, &QPushButton::clicked, this, &MainWindow::onDeallocate);  // wire deallocate

    topLay->addWidget(setup);  // stack setup group
    topLay->addWidget(alloc);  // allocate group
    topLay->addWidget(deallocBox);  // deallocate group
    topLay->addStretch();  // keep cards top-aligned in scroll area

    auto* scroll = new QScrollArea;  // vertical scroll for small laptop screens
    scroll->setWidgetResizable(true);  // let topPanel shrink width-wise
    scroll->setFrameShape(QFrame::NoFrame);  // flat; splitter provides separation
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // form stays full width
    scroll->setWidget(topPanel);  // owns scroll content

    root->addWidget(scroll, 1);  // forms-only main area — output lives in OutputWindow

    setCentralWidget(central);  // install layout root on main window
    resize(640, 760);  // controls-only window; output is separate

    // --- Menu: show/hide second window --------------------------------------------
    auto* viewMenu = menuBar()->addMenu(QStringLiteral("&View"));  //
    act_show_output_ = viewMenu->addAction(QStringLiteral("&Output window"));  //
    act_show_output_->setCheckable(true);  //
    act_show_output_->setChecked(true);  //
    act_show_output_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));  //
    act_show_output_->setStatusTip(QStringLiteral("Show or hide the transcript and memory map window."));  //

    output_win_ = new OutputWindow();  // second top-level window (not a child QMainWindow)
    connect(act_show_output_, &QAction::toggled, this, [this](bool visible) {  //
        if (output_win_ == nullptr) {  //
            return;  //
        }  //
        if (visible) {  //
            output_win_->show();  //
            output_win_->raise();  //
            output_win_->activateWindow();  //
        } else {  //
            output_win_->hide();  //
        }  //
    });  //
    connect(output_win_, &OutputWindow::hiddenByUser, this, [this]() {  //
        if (act_show_output_ != nullptr) {  //
            act_show_output_->setChecked(false);  // sync menu when user closes via ✕
        }  //
    });  //

    output_win_->show();  //
    QTimer::singleShot(0, this, [this]() {  // after first layout pass — tuck output beside main
        if (output_win_ == nullptr) {  //
            return;  //
        }  //
        const QRect gr = geometry();  // main window on-screen rect
        int nx = gr.right() + 12;  // default: to the right of main
        if (QScreen* scr = screen()) {  // stay inside the same screen’s work area
            const QRect avail = scr->availableGeometry();  //
            if (nx + output_win_->width() > avail.right()) {  // would clip right
                nx = gr.left() - output_win_->width() - 12;  // try left of main
            }  //
            if (nx < avail.left()) {  // still bad — gentle offset
                nx = gr.x() + 40;  //
            }  //
        }  //
        output_win_->move(nx, gr.y() + 24);  //
    });  //

    // Keyboard shortcuts: allocate focused on main; F5 works from any app window
    auto* scAllocMain = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), this);  //
    QObject::connect(scAllocMain, &QShortcut::activated, this, &MainWindow::onAllocate);  //
    auto* scAllocKeypad = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Enter), this);  //
    QObject::connect(scAllocKeypad, &QShortcut::activated, this, &MainWindow::onAllocate);  //
    auto* scRefresh = new QShortcut(QKeySequence(Qt::Key_F5), this);  //
    scRefresh->setContext(Qt::ApplicationShortcut);  // works while output window has focus too
    QObject::connect(scRefresh, &QShortcut::activated, this, &MainWindow::onRefreshState);  //

    // Starter data for quick demos (same spirit as assignment two-hole example).
    onAddHoleRow();  // first demo hole row
    onAddHoleRow();  // second demo hole row
    holes_table_->item(0, 0)->setText(QStringLiteral("100"));  // demo start
    holes_table_->item(0, 1)->setText(QStringLiteral("400"));  // demo size
    holes_table_->item(1, 0)->setText(QStringLiteral("550"));  // demo start 2
    holes_table_->item(1, 1)->setText(QStringLiteral("450"));  // demo size 2

    onAddSegmentRow();  // first placeholder segment row
    onAddSegmentRow();  // second placeholder segment row
    onAddSegmentRow();  // third placeholder segment row

    refreshChrome();  // initial bar/combo state (sim still null until Apply)
    updateActionStates();  // grey out allocate until setup succeeds
}  // end MainWindow ctor

void MainWindow::setStatusMessage(const QString& message, int timeoutMs) {  // status bar helper
    statusBar()->showMessage(message, timeoutMs);  // 0 = until next message
}  // end setStatusMessage

void MainWindow::updateActionStates() {  // reflect whether simulator is ready
    const bool ready = static_cast<bool>(sim_);  // setup completed successfully
    if (alloc_btn_ != nullptr) {  //
        alloc_btn_->setEnabled(ready);  // cannot allocate without address space
    }  //
    const bool canDealloc = ready && dealloc_ != nullptr && dealloc_->count() > 0;  // processes exist
    if (dealloc_btn_ != nullptr) {  //
        dealloc_btn_->setEnabled(canDealloc);  // nothing to pick → disable
    }  //
    if (dealloc_ != nullptr) {  //
        dealloc_->setEnabled(ready);  // combo meaningless without sim
    }  //
}  // end updateActionStates

void MainWindow::onRefreshState() {  // F5 — append another full dump (exam / debugging)
    if (sim_ == nullptr) {  // guard
        setStatusMessage(  //
            QStringLiteral("Nothing to refresh — click “Apply setup” first."), 5000);  // transient hint
        return;  //
    }  //
    if (output_win_ == nullptr) {  //
        return;  //
    }  //
    append_log(output_win_->logEdit(), QStringLiteral("\n--- Refresh (F5) ---\n"));  // separator
    appendStateToLog();  // full tables + map again
    setStatusMessage(QStringLiteral("Current state appended to output."), 4000);  //
}  // end onRefreshState

void MainWindow::onAddHoleRow() {  // append one hole row with zero defaults
    const int r = holes_table_->rowCount();  // next row index
    holes_table_->insertRow(r);  // grow table
    holes_table_->setItem(r, 0, new QTableWidgetItem(QStringLiteral("0")));  // start cell
    holes_table_->setItem(r, 1, new QTableWidgetItem(QStringLiteral("0")));  // size cell
}  // end onAddHoleRow

void MainWindow::onRemoveHoleRows() {  // remove selected rows (descending indices — stable delete)
    if (holes_table_ == nullptr) {  //
        return;  //
    }  //
    const QModelIndexList selected = holes_table_->selectionModel()->selectedRows();  // full row selection
    if (selected.isEmpty()) {  // nothing highlighted
        setStatusMessage(QStringLiteral("Select one or more hole rows first (click the row number)."), 5000);  //
        return;  //
    }  //
    QList<int> rows;  // row indices to remove
    rows.reserve(selected.size());  //
    for (const QModelIndex& ix : selected) {  //
        rows.append(ix.row());  //
    }  //
    std::sort(rows.begin(), rows.end(), std::greater<int>());  // remove from bottom up
    for (int r : rows) {  //
        holes_table_->removeRow(r);  //
    }  //
    setStatusMessage(QStringLiteral("Removed %1 hole row(s). Apply setup again if the simulator was already configured.")
                         .arg(selected.size()),  //
                     7000);  //
}  // end onRemoveHoleRows

void MainWindow::onAddSegmentRow() {  // append one segment row
    const int r = seg_table_->rowCount();  // next row index
    seg_table_->insertRow(r);  // grow segment table
    seg_table_->setItem(r, 0, new QTableWidgetItem(QString()));  // empty name
    seg_table_->setItem(r, 1, new QTableWidgetItem(QStringLiteral("0")));  // zero size default
}  // end onAddSegmentRow

void MainWindow::onRemoveSegmentRows() {  // remove segment rows (editing next allocation request only)
    if (seg_table_ == nullptr) {  //
        return;  //
    }  //
    const QModelIndexList selected = seg_table_->selectionModel()->selectedRows();  //
    if (selected.isEmpty()) {  //
        setStatusMessage(QStringLiteral("Select one or more segment rows (click the row number on the left)."), 5000);  //
        return;  //
    }  //
    QList<int> rows;  //
    rows.reserve(selected.size());  //
    for (const QModelIndex& ix : selected) {  //
        rows.append(ix.row());  //
    }  //
    std::sort(rows.begin(), rows.end(), std::greater<int>());  // delete bottom-up
    for (int r : rows) {  //
        seg_table_->removeRow(r);  //
    }  //
    setStatusMessage(QStringLiteral("Removed %1 segment row(s).").arg(selected.size()), 4000);  //
}  // end onRemoveSegmentRows

void MainWindow::onApplySetup() {  // read UI → construct simulator and load holes
    const int total = total_spin_->value();  // total memory from spin
    std::vector<memsim::Partition> holes;  // build hole list
    for (int r = 0; r < holes_table_->rowCount(); ++r) {  // scan all rows
        QTableWidgetItem* is = holes_table_->item(r, 0);  // start cell ptr
        QTableWidgetItem* iz = holes_table_->item(r, 1);  // size cell ptr
        if (is == nullptr || iz == nullptr) {  // skip incomplete rows
            continue;  // next row
        }  // end if
        bool ok1 = false;  // parse flag start
        bool ok2 = false;  // parse flag size
        const int start = is->text().trimmed().toInt(&ok1);  // parse start int
        const int size = iz->text().trimmed().toInt(&ok2);  // parse size int
        if (!ok1 || !ok2) {  // invalid numbers
            continue;  // skip row
        }  // end if
        if (size <= 0) {  // skip non-positive holes
            continue;  // skip
        }  // end if
        holes.push_back(memsim::Partition{start, size});  // accept hole
    }  // end for rows

    sim_ = std::make_unique<memsim::MemorySimulator>(total);  // new simulator instance
    std::string err;  // validation error buffer
    if (!sim_->set_initial_holes(holes, err)) {  // validate disjoint in-bounds holes
        QMessageBox::warning(this, QStringLiteral("Setup failed"),  // modal dialog title
                             QString::fromStdString(err));  // show simulator error
        sim_.reset();  // discard failed simulator
        setStatusMessage(QStringLiteral("Setup failed — fix holes and try again."), 8000);  //
    } else {  // setup ok
        output_win_->logEdit()->clear();  // fresh log
        append_log(output_win_->logEdit(), QStringLiteral("Setup applied.\n"));  // user-visible note
        appendStateToLog();  // dump tables and map
        setStatusMessage(QStringLiteral("Ready — %1 units, %2 hole(s). Use Ctrl+Enter to allocate.")
                             .arg(total)  //
                             .arg(holes.size()),  // hole count
                         10000);  // long hint while learning the UI
    }  // end if/else
    refreshChrome();  // update bar binding and dealloc combo
}  // end onApplySetup

void MainWindow::appendStateToLog() {  // append print_full_state output to log_
    if (!sim_ || output_win_ == nullptr) {  // guard
        return;  // nothing to print
    }  // end if
    QTextEdit* const log = output_win_->logEdit();  // transcript in second window
    std::ostringstream oss;  // capture text in memory
    memsim::print_full_state(*sim_, oss);  // render all sections to stream
    log->moveCursor(QTextCursor::End);  // append at end
    log->insertPlainText(QString::fromStdString(oss.str()));  // insert captured string
    log->insertPlainText(QStringLiteral("\n"));  // trailing newline for readability
    log->ensureCursorVisible();  // scroll to bottom
}  // end appendStateToLog

void MainWindow::refreshChrome() {  // sync auxiliary views to current sim_
    if (output_win_ != nullptr) {  //
        output_win_->refreshMemoryBar(sim_.get());  // repaint bar from sim or null
    }  //

    dealloc_->clear();  // reset process list
    if (sim_) {  // if simulator exists
        for (const std::string& n : sim_->allocated_process_names()) {  // each unique process
            dealloc_->addItem(QString::fromStdString(n));  // add combo entry
        }  // end for
    }  // end if
    updateActionStates();  // keep buttons in sync with sim / process list
}  // end refreshChrome

void MainWindow::onAllocate() {  // read allocate form and call simulator
    if (!sim_) {  // require prior setup (button disabled; shortcut can still fire)
        setStatusMessage(QStringLiteral("Apply setup before allocating."), 5000);  // non-blocking hint
        return;  // abort
    }  // end if
    const QString pname = proc_name_->text().trimmed();  // process name from line edit
    if (pname.isEmpty()) {  // reject blank name
        QMessageBox::warning(this, QStringLiteral("Allocate"),  // title
                             QStringLiteral("Enter a process name."));  // message
        return;  // abort
    }  // end if

    std::vector<memsim::SegmentDescriptor> segments;  // build segment list
    for (int r = 0; r < seg_table_->rowCount(); ++r) {  // scan segment rows
        QTableWidgetItem* iname = seg_table_->item(r, 0);  // name cell
        QTableWidgetItem* isize = seg_table_->item(r, 1);  // size cell
        if (iname == nullptr || isize == nullptr) {  // incomplete row
            continue;  // skip
        }  // end if
        const std::string name = iname->text().trimmed().toStdString();  // UTF-8 segment name
        bool ok = false;  // parse flag
        const int sz = isize->text().trimmed().toInt(&ok);  // parse size
        if (name.empty() || !ok || sz <= 0) {  // skip invalid rows
            continue;  // next
        }  // end if
        segments.push_back(memsim::SegmentDescriptor{name, sz});  // append valid segment
    }  // end for
    if (segments.empty()) {  // need at least one good row
        QMessageBox::warning(this, QStringLiteral("Allocate"),  // title
                             QStringLiteral("Add at least one segment with a name and positive size."));  // msg
        return;  // abort
    }  // end if

    const memsim::FitPolicy pol =  // map combo index to enum
        policy_->currentIndex() == 1 ? memsim::FitPolicy::BestFit : memsim::FitPolicy::FirstFit;  // 1 => BestFit

    std::string err;  // error from allocate_process
    if (!sim_->allocate_process(pname.toStdString(), segments, pol, err)) {  // atomic try
        append_log(output_win_->logEdit(), QString::fromStdString(err + "\n"));  // show failure in log
        appendStateToLog();  // show rolled-back consistent state
        setStatusMessage(QStringLiteral("Allocation failed — see output for details."), 6000);  //
    } else {  // success path
        append_log(output_win_->logEdit(), QStringLiteral("Allocated \"") + pname + QStringLiteral("\".\n"));  // confirm line
        appendStateToLog();  // dump new state
        suggest_next_process_name(proc_name_, pname);  // P1→P2 so the next Allocate is obvious
        setStatusMessage(QStringLiteral("Allocated \"%1\" (%2). Edit segments if needed, then Allocate the next process.")
                             .arg(pname, policy_->currentText()),
                         8000);  //
    }  // end if/else
    refreshChrome();  // update bar and dealloc names
}  // end onAllocate

void MainWindow::onDeallocate() {  // remove selected process entirely
    if (!sim_) {  // need setup
        setStatusMessage(QStringLiteral("Apply setup first."), 4000);  //
        return;  // abort
    }  // end if
    const QString pname = dealloc_->currentText().trimmed();  // selected process name
    if (pname.isEmpty()) {  // no selection
        setStatusMessage(QStringLiteral("Select a process in the list."), 4000);  //
        return;  // abort
    }  // end if
    const int confirm = QMessageBox::question(  // destructive: explicit confirm (best practice)
        this, QStringLiteral("Deallocate process"),  //
        QStringLiteral("Remove all segments for process \"%1\" and return their memory to the free list?")  //
            .arg(pname),  //
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);  // default No — safer
    if (confirm != QMessageBox::Yes) {  // user cancelled
        setStatusMessage(QStringLiteral("Deallocate cancelled."), 3000);  //
        return;  //
    }  //
    std::string err;  // error buffer
    if (!sim_->deallocate_process(pname.toStdString(), err)) {  // attempt removal
        QMessageBox::warning(this, QStringLiteral("Deallocate"), QString::fromStdString(err));  // show error
        return;  // leave state unchanged on failure
    }  // end if
    append_log(output_win_->logEdit(), QStringLiteral("Deallocated \"") + pname + QStringLiteral("\".\n"));  // log success
    appendStateToLog();  // refreshed holes after merge
    setStatusMessage(QStringLiteral("Deallocated \"%1\".").arg(pname), 5000);  //
    refreshChrome();  // update UI chrome
}  // end onDeallocate

MainWindow::~MainWindow() {  //
    delete output_win_;  // not parented to MainWindow — free second window explicitly
    output_win_ = nullptr;  //
}  //
