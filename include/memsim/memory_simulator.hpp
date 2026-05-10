// =============================================================================
// TEAM CONTRACT — include/memsim/memory_simulator.hpp
// -----------------------------------------------------------------------------
// CORE SIMULATOR CLASS — holes list + allocated list; First/Best fit; atomic alloc.
//
// IMPLEMENTATION lives in src/memsim/memory_simulator.cpp.
// DO NOT put I/O here — printing is in memory_reporter.* / GUI.
//
// INCLUDES: "types.hpp" is same-directory (clang-friendly); public API still memsim::.
// =============================================================================

#pragma once  // include guard

#include "types.hpp"  // Partition, AllocatedPartition, SegmentDescriptor, FitPolicy

#include <string>  // std::string parameters and error_message out-parameter
#include <vector>  // std::vector for holes and segments

namespace memsim {  // simulator core namespace

class MemorySimulator {  // owns free list and allocated list for one address space
public:  // public API used by CLI and GUI
    explicit MemorySimulator(int total_memory);  // construct with total size [0..total-1]

    [[nodiscard]] bool set_initial_holes(const std::vector<Partition>& holes,  // load initial holes
                                         std::string& error_message);  // validation error text

    [[nodiscard]] bool allocate_process(const std::string& process_name,  // process id
                                         const std::vector<SegmentDescriptor>& segments,  // ordered segments
                                         FitPolicy policy,  // first-fit or best-fit
                                         std::string& error_message);  // failure reason if false

    [[nodiscard]] bool deallocate_process(const std::string& process_name,  // which process to remove
                                          std::string& error_message);  // error if not found

    [[nodiscard]] int total_memory() const { return total_memory_; }  // configured address space size

    [[nodiscard]] const std::vector<Partition>& free_partitions() const { return free_; }  // holes table view
    [[nodiscard]] const std::vector<AllocatedPartition>& allocated_partitions() const {  // allocated table view
        return allocated_;  // return reference to internal allocated vector
    }  // end allocated_partitions

    [[nodiscard]] std::vector<std::string> allocated_process_names() const;  // unique names for UI

private:  // internal helpers and state
    static void sort_free_by_start(std::vector<Partition>& holes);  // sort holes by start address
    static bool holes_overlap_sorted(const std::vector<Partition>& holes);  // overlap test after sort
    static void merge_adjacent_free(std::vector<Partition>& holes);  // coalesce touching holes

    static int pick_first_fit(const std::vector<Partition>& holes, int need_size);  // first hole that fits
    static int pick_best_fit(const std::vector<Partition>& holes, int need_size);  // tightest hole that fits

    static bool take_from_hole(std::vector<Partition>& holes, int hole_index, int take_size,  // consume from hole
                               int& out_start);  // output physical base allocated from that hole

    int total_memory_{};  // upper bound of simulated memory indices
    std::vector<Partition> free_;  // current holes (free partitions table)
    std::vector<AllocatedPartition> allocated_;  // current allocated partitions table
};  // end class MemorySimulator

}  // namespace memsim
