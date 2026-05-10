// =============================================================================
// TEAM CONTRACT — include/memsim/types.hpp (CSE / OS — MEMORY SEGMENTATION Assignment)
// -----------------------------------------------------------------------------
// SHARED DATA SHAPES for the simulator API (holes, allocated rows, segment input).
//
// RULES:
//   - Keep these structs plain POD-style aggregates — no behavior here.
//   - If you rename fields, update memory_simulator.cpp, memory_reporter.cpp, GUI,
//     and any assignment screenshots / test scripts.
// =============================================================================

#pragma once  // include guard: translation unit sees this header at most once

#include <string>  // std::string members on allocated rows and segment descriptors

namespace memsim {  // public type definitions for the segmentation memory lab

struct Partition {  // describes one contiguous free hole in simulated physical memory
    int start{};  // inclusive base address of the hole
    int size{};  // length of hole in same units as total memory size
};  // end struct Partition

struct AllocatedPartition {  // one placed segment belonging to a process
    std::string process_name;  // owning process id e.g. P1
    std::string segment_name;  // logical segment name e.g. Code
    int start{};  // physical base where this segment was placed
    int size{};  // length of this segment
};  // end struct AllocatedPartition

struct SegmentDescriptor {  // user-supplied segment before allocation attempt
    std::string name;  // segment label
    int size{};  // requested size; must be positive for allocation
};  // end struct SegmentDescriptor

enum class FitPolicy { FirstFit, BestFit };  // hole search policy for allocate_process

}  // namespace memsim
