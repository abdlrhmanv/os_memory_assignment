// =============================================================================
// TEAM CONTRACT — gui/main_window.hpp
// -----------------------------------------------------------------------------
// Qt MAIN WINDOW — forms + log + memory bar; owns std::unique_ptr<MemorySimulator>.
//
// MOC: Q_OBJECT requires this header to be processed by Qt’s meta-object compiler.
// SLOTS: onApplySetup, onAllocate, onDeallocate, row adders — keep names stable for connects.
//
// IMPLEMENTATION: gui/main_window.cpp
// =============================================================================

#pragma once  // include guard

#include <QMainWindow>  // base class for main application window
#include <memory>  // std::unique_ptr for lazy-owned MemorySimulator

class QApplication;  // forward declare for global theme helper

/** Applies dark Fusion + QSS theme to the whole app (call once after QApplication). */
void applyMemsimApplicationStyle(QApplication* app);  //

namespace memsim {  // forward declare to avoid heavy includes in header
class MemorySimulator;  // core simulator type (defined in memory_simulator.hpp)
}  // namespace memsim

class QAction;  // View menu toggle
class OutputWindow;  // second top-level: log + memory bar
class QComboBox;  // policy + deallocate pickers
class QLineEdit;  // process name field
class QPushButton;  // Allocate / Deallocate (enable state reflects setup / processes)
class QSpinBox;  // total memory spin box
class QTableWidget;  // holes and segments grids

class MainWindow final : public QMainWindow {  // application main window
    Q_OBJECT  // enable Qt meta-object: signals/slots/MOC

public:  // construction API
    MainWindow();  // builds widgets and demo rows
    ~MainWindow() override;  // closes secondary output window

private slots:  // Qt slots connected from UI buttons
    void onApplySetup();  // parse holes table → set_initial_holes
    void onAddHoleRow();  // append empty hole row
    void onRemoveHoleRows();  // delete selected hole table row(s)
    void onAddSegmentRow();  // append empty segment row
    void onRemoveSegmentRows();  // delete selected segment table row(s) before allocate
    void onAllocate();  // read form → allocate_process
    void onDeallocate();  // combo selection → deallocate_process
    void onRefreshState();  // shortcut: re-dump state to log (F5)

private:  // helpers and child widget pointers
    void appendStateToLog();  // run print_full_state into log_
    void refreshChrome();  // repaint bar and refill deallocate combo
    void updateActionStates();  // enable/disable controls after sim / process list changes
    void setStatusMessage(const QString& message, int timeoutMs = 0);  // status bar feedback

    std::unique_ptr<memsim::MemorySimulator> sim_;  // null until successful setup

    QSpinBox* total_spin_{nullptr};  // total memory size control
    QTableWidget* holes_table_{nullptr};  // start/size columns for holes
    QLineEdit* proc_name_{nullptr};  // allocate process name
    QTableWidget* seg_table_{nullptr};  // segment name/size rows
    QComboBox* policy_{nullptr};  // first-fit vs best-fit
    QComboBox* dealloc_{nullptr};  // pick process to remove
    OutputWindow* output_win_{nullptr};  // separate window for transcript + bar
    QAction* act_show_output_{nullptr};  // View menu: show/hide output window
    QPushButton* alloc_btn_{nullptr};  // Allocate (disabled until setup)
    QPushButton* dealloc_btn_{nullptr};  // Deallocate (disabled when list empty)
};  // end class MainWindow
