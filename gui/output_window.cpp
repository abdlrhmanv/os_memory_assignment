// =============================================================================
// TEAM CONTRACT — gui/output_window.cpp
// -----------------------------------------------------------------------------
// Builds the output-only QMainWindow (same look as app stylesheet via QApplication).
// =============================================================================

#include "output_window.hpp"  //

#include "membar_widget.hpp"  //

#include "../include/memsim/memory_simulator.hpp"  // bind() uses const MemorySimulator*

#include <QCloseEvent>  // intercept close button
#include <QFont>  // monospace log
#include <QLabel>  // section captions
#include <QTextEdit>  // transcript
#include <QVBoxLayout>  // central layout
#include <QWidget>  // central host

OutputWindow::OutputWindow(QWidget* parent) : QMainWindow(parent) {  // independent if parent null
    setWindowTitle(QStringLiteral("Simulator output — tables & map"));  //
    setMinimumSize(520, 400);  //
    resize(740, 580);  //

    auto* central = new QWidget(this);  //
    central->setObjectName(QStringLiteral("memsimCentral"));  // reuse global QSS panel style
    auto* lay = new QVBoxLayout(central);  //
    lay->setContentsMargins(12, 12, 12, 12);  //
    lay->setSpacing(8);  //

    lay->addWidget(new QLabel(QStringLiteral("Output — tables & ASCII map (read-only)")));  //
    log_ = new QTextEdit(central);  //
    log_->setReadOnly(true);  //
    log_->setLineWrapMode(QTextEdit::NoWrap);  // keep columns aligned
    log_->setUndoRedoEnabled(false);  //
    log_->setPlaceholderText(QStringLiteral("Run Apply setup in the main window to print state here."));  //
    {
        QFont mono = log_->font();  //
        mono.setFamily(QStringLiteral("monospace"));  //
        log_->setFont(mono);  //
    }  //
    lay->addWidget(log_, 1);  //

    lay->addWidget(new QLabel(QStringLiteral("Visual memory map")));  //
    bar_ = new MemoryBarWidget(central);  //
    lay->addWidget(bar_);  //

    setCentralWidget(central);  //
}  // ctor

void OutputWindow::refreshMemoryBar(const memsim::MemorySimulator* sim) {  // sync bar snapshot
    if (bar_ != nullptr) {  //
        bar_->bind(sim);  //
    }  //
}  //

void OutputWindow::closeEvent(QCloseEvent* event) {  // user clicked ✕ — hide, do not quit app
    hide();  //
    event->ignore();  // keep widget alive for View → show again
    emit hiddenByUser();  // uncheck menu in MainWindow
}  //
