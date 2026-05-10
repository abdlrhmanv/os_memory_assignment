// =============================================================================
// TEAM CONTRACT — include/memsim/memory_reporter.hpp
// -----------------------------------------------------------------------------
// TEXT OUTPUT for tables + ASCII memory map + segment tables.
//
// Two overloads per function: (sim) → std::cout, (sim, out) → any std::ostream
// (GUI uses ostringstream). Keep free of Qt — only standard streams.
//
// IMPLEMENTATION: src/memsim/memory_reporter.cpp
// =============================================================================

#pragma once  // include guard

#include <iosfwd>  // forward-declare std::ostream without pulling full <ostream> into every TU

namespace memsim {  // reporting helpers live in memsim namespace

class MemorySimulator;  // incomplete type: only pointers/refs in declarations here

void print_free_table(const MemorySimulator& sim);  // print holes to std::cout
void print_free_table(const MemorySimulator& sim, std::ostream& out);  // print holes to out

void print_allocated_table(const MemorySimulator& sim);  // print allocated rows to cout
void print_allocated_table(const MemorySimulator& sim, std::ostream& out);  // print to out

void print_memory_layout(const MemorySimulator& sim);  // ASCII map to cout
void print_memory_layout(const MemorySimulator& sim, std::ostream& out);  // ASCII map to out

void print_segment_tables(const MemorySimulator& sim);  // per-process segment tables to cout
void print_segment_tables(const MemorySimulator& sim, std::ostream& out);  // tables to out

void print_full_state(const MemorySimulator& sim);  // all four sections to cout
void print_full_state(const MemorySimulator& sim, std::ostream& out);  // all four to out

}  // namespace memsim
