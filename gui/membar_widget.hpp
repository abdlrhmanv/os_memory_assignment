// =============================================================================
// TEAM CONTRACT — gui/membar_widget.hpp
// -----------------------------------------------------------------------------
// CUSTOM QWidget: horizontal colored bar proportional to MemorySimulator address space.
// READ-ONLY view — bind() takes const MemorySimulator*; no Qt ownership of sim.
//
// IMPLEMENTATION: gui/membar_widget.cpp
// =============================================================================

#pragma once  // include guard

#include <QWidget>  // base for custom paint widget

namespace memsim {  // forward declare simulator
class MemorySimulator;  // defined in memory_simulator.hpp
}  // namespace memsim

class MemoryBarWidget final : public QWidget {  // paints memory timeline strip
public:  // widget API
    explicit MemoryBarWidget(QWidget* parent = nullptr);  // construct with optional parent

    void bind(const memsim::MemorySimulator* sim);  // attach sim pointer; schedules repaint

protected:  // Qt overrides
    void paintEvent(QPaintEvent* event) override;  // draw bar from bound simulator

private:  // state
    const memsim::MemorySimulator* sim_{nullptr};  // non-owning observer; may be null
};  // end class MemoryBarWidget
