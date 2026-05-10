// =============================================================================
// TEAM CONTRACT — gui/output_window.hpp
// -----------------------------------------------------------------------------
// Second top-level window: monospace transcript + visual memory bar (read-only).
// Main window owns controls; this window mirrors simulator output for side-by-side use.
//
// IMPLEMENTATION: gui/output_window.cpp
// =============================================================================

#pragma once  // include guard

#include <QMainWindow>  // independent top-level window

namespace memsim {  // forward declare
class MemorySimulator;  //
}  //

class MemoryBarWidget;  // custom paint widget
class QTextEdit;  // transcript

/** Log + memory bar in a separate window (multi-monitor / tiled workflow). */
class OutputWindow final : public QMainWindow {  //
    Q_OBJECT  // MOC: signals for close→hide sync with View menu

public:  //
    explicit OutputWindow(QWidget* parent = nullptr);  //

    [[nodiscard]] QTextEdit* logEdit() const { return log_; }  // MainWindow appends here

    void refreshMemoryBar(const memsim::MemorySimulator* sim);  // bind bar to current sim (or null)

signals:  //
    void hiddenByUser();  // title-bar close — we hide instead of destroying

protected:  //
    void closeEvent(QCloseEvent* event) override;  // hide + ignore; keep window alive

private:  //
    QTextEdit* log_{nullptr};  // ASCII tables + layout
    MemoryBarWidget* bar_{nullptr};  //
};  // class OutputWindow
