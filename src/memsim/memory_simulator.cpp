// =============================================================================
// TEAM CONTRACT — src/memsim/memory_simulator.cpp
// -----------------------------------------------------------------------------
// IMPLEMENTATION of MemorySimulator: hole bookkeeping, First/Best fit, merge,
// atomic allocate with rollback, deallocate by process name.
//
// INCLUDE PATH: relative to this .cpp file → ../../include/memsim/ (see README / CMake).
//
// INVARIANTS (teammates: preserve or document changes):
//   - free_ is kept sorted by start after meaningful edits (sort_free_by_start).
//   - Adjacent or overlapping free regions are merged (merge_adjacent_free).
//   - allocate_process either completes all segments or restores free_/allocated_.
// =============================================================================

#include "../../include/memsim/memory_simulator.hpp"  // class MemorySimulator declaration

#include <algorithm>  // std::sort and std::max for hole ordering and merge
#include <set>  // std::set for sorted unique process names

namespace memsim {  // open memsim implementation namespace

namespace {  // file-local helpers not exported from this TU

bool interval_inside_total(int total, int start, int size) {  // validate hole inside [0,total)
    if (size <= 0 || start < 0) {  // reject non-positive size or negative start
        return false;  // invalid interval
    }  // end if
    const long long end = static_cast<long long>(start) + static_cast<long long>(size) - 1;  // inclusive end as 64-bit to avoid overflow
    return end < total;  // must fit strictly below total (addresses 0..total-1)
}  // end interval_inside_total

}  // end anonymous namespace

MemorySimulator::MemorySimulator(int total_memory) : total_memory_(total_memory) {}  // store total size; lists empty until set_initial_holes

void MemorySimulator::sort_free_by_start(std::vector<Partition>& holes) {  // ascending by start address
    std::sort(holes.begin(), holes.end(),  // sort entire hole vector in place
              [](const Partition& a, const Partition& b) { return a.start < b.start; });  // compare by start only
}  // end sort_free_by_start

bool MemorySimulator::holes_overlap_sorted(const std::vector<Partition>& holes) {  // detect overlap given sorted input
    for (std::size_t i = 1; i < holes.size(); ++i) {  // walk consecutive pairs
        const Partition& prev = holes[i - 1];  // earlier hole
        const Partition& cur = holes[i];  // next hole
        const int prev_end_excl = prev.start + prev.size;  // exclusive end of previous hole
        if (cur.start < prev_end_excl) {  // overlap if next starts before previous ends
            return true;  // overlap found
        }  // end if
    }  // end for
    return false;  // no overlaps
}  // end holes_overlap_sorted

void MemorySimulator::merge_adjacent_free(std::vector<Partition>& holes) {  // merge touching/overlapping holes
    sort_free_by_start(holes);  // ensure ascending order before linear merge
    std::vector<Partition> merged;  // output accumulator
    for (const Partition& h : holes) {  // scan each hole after sort
        if (h.size <= 0) {  // skip degenerate entries
            continue;  // next hole
        }  // end if
        if (!merged.empty()) {  // if we already have output holes
            Partition& last = merged.back();  // extend last merged region when possible
            const int last_end = last.start + last.size;  // exclusive end of last merged
            if (h.start <= last_end) {  // touching or overlapping following hole
                const int new_end = std::max(last_end, h.start + h.size);  // union extent
                last.size = new_end - last.start;  // grow last merged hole
                continue;  // skip pushing duplicate tail
            }  // end if
        }  // end if merged not empty
        merged.push_back(h);  // start new merged block
    }  // end for
    holes.swap(merged);  // replace input vector with merged result
}  // end merge_adjacent_free

bool MemorySimulator::set_initial_holes(const std::vector<Partition>& holes,  // user-supplied initial free list
                                        std::string& error_message) {  // out-parameter for validation errors
    free_.clear();  // reset holes table
    allocated_.clear();  // reset allocated table on fresh setup
    for (const Partition& h : holes) {  // validate each hole before accepting
        if (!interval_inside_total(total_memory_, h.start, h.size)) {  // bounds check
            error_message =  // build descriptive error string
                "Hole [" + std::to_string(h.start) + ", +" + std::to_string(h.size) +  // hole coordinates
                ") is invalid or exceeds memory bounds [0, " + std::to_string(total_memory_) +  // total bound
                ").";  // end string literal concatenation
            return false;  // abort setup
        }  // end if
    }  // end for
    std::vector<Partition> sorted = holes;  // working copy for overlap test
    sort_free_by_start(sorted);  // sort copy ascending
    if (holes_overlap_sorted(sorted)) {  // reject overlapping initial holes
        error_message = "Initial holes overlap; use disjoint intervals.";  // user-facing message
        return false;  // abort setup
    }  // end if
    free_ = std::move(sorted);  // commit sorted holes to member
    merge_adjacent_free(free_);  // merge any touching holes user provided separated
    return true;  // setup succeeded
}  // end set_initial_holes

int MemorySimulator::pick_first_fit(const std::vector<Partition>& holes, int need_size) {  // first hole with enough size
    if (need_size <= 0) {  // invalid request size
        return -1;  // sentinel: no fit
    }  // end if
    for (std::size_t i = 0; i < holes.size(); ++i) {  // scan in vector order (caller sorted by start)
        if (holes[i].size >= need_size) {  // first sufficiently large hole
            return static_cast<int>(i);  // return index as int
        }  // end if
    }  // end for
    return -1;  // no suitable hole
}  // end pick_first_fit

int MemorySimulator::pick_best_fit(const std::vector<Partition>& holes, int need_size) {  // minimize leftover slack
    if (need_size <= 0) {  // invalid request size
        return -1;  // sentinel: no fit
    }  // end if
    int best_idx = -1;  // index of best candidate so far
    int best_slack = 0;  // slack of best candidate (hole size minus need)
    for (std::size_t i = 0; i < holes.size(); ++i) {  // evaluate every hole
        if (holes[i].size < need_size) {  // too small to consider
            continue;  // next hole
        }  // end if
        const int slack = holes[i].size - need_size;  // leftover inside hole after placement
        if (best_idx < 0 || slack < best_slack ||  // first candidate or strictly better slack
            (slack == best_slack && holes[i].start < holes[static_cast<std::size_t>(best_idx)].start)) {  // tie-break by lower address
            best_idx = static_cast<int>(i);  // record this hole index
            best_slack = slack;  // record slack for future ties
        }  // end if
    }  // end for
    return best_idx;  // may remain -1 if none fit
}  // end pick_best_fit

bool MemorySimulator::take_from_hole(std::vector<Partition>& holes, int hole_index, int take_size,  // split or remove hole
                                     int& out_start) {  // output base address taken from hole
    if (hole_index < 0 || static_cast<std::size_t>(hole_index) >= holes.size() || take_size <= 0) {  // guard bad parameters
        return false;  // cannot take
    }  // end if
    Partition& h = holes[static_cast<std::size_t>(hole_index)];  // reference to chosen hole
    if (h.size < take_size) {  // defensive check against inconsistent state
        return false;  // cannot take more than hole has
    }  // end if
    out_start = h.start;  // allocation base is current hole start
    if (h.size == take_size) {  // entire hole consumed
        holes.erase(holes.begin() + hole_index);  // remove hole entry completely
    } else {  // partial consumption leaves remainder hole
        h.start += take_size;  // remainder starts after taken prefix
        h.size -= take_size;  // remainder is shorter
    }  // end if/else
    return true;  // take succeeded
}  // end take_from_hole

bool MemorySimulator::allocate_process(const std::string& process_name,  // owning process id
                                       const std::vector<SegmentDescriptor>& segments,  // ordered segment requests
                                       FitPolicy policy,  // fit policy enum
                                       std::string& error_message) {  // failure explanation
    for (const SegmentDescriptor& seg : segments) {  // pre-validate all positive sizes
        if (seg.size <= 0) {  // reject bad segment size early
            error_message = "Segment \"" + seg.name + "\" has invalid size.";  // name the bad segment
            return false;  // fail before mutating state
        }  // end if
    }  // end for

    for (const auto& a : allocated_) {  // one loaded instance per process name (multi-process runs use P1, P2, …)
        if (a.process_name == process_name) {  // name collision
            error_message = "Process \"" + process_name +  //
                "\" is already in memory. Use a different name for the next process (e.g. P2), or deallocate \"" +  //
                process_name + "\" first.";  //
            return false;  //
        }  //
    }  //

    std::vector<Partition> free_backup = free_;  // snapshot holes for rollback
    std::vector<AllocatedPartition> alloc_backup = allocated_;  // snapshot allocated rows for rollback

    for (const SegmentDescriptor& seg : segments) {  // place each segment in order
        sort_free_by_start(free_);  // ensure first-fit scans low addresses first
        const int idx = (policy == FitPolicy::FirstFit) ? pick_first_fit(free_, seg.size)  // choose index
                                                        : pick_best_fit(free_, seg.size);  // or best-fit index
        if (idx < 0) {  // no hole could satisfy this segment
            free_ = std::move(free_backup);  // restore holes snapshot
            allocated_ = std::move(alloc_backup);  // restore allocated snapshot
            error_message =  // explain which segment failed
                "Process \"" + process_name +  // process id
                "\" does not fit: no hole large enough for segment \"" + seg.name + "\" (" +  // segment name
                std::to_string(seg.size) + ").";  // requested size
            return false;  // atomic failure for whole process
        }  // end if
        int base = 0;  // will receive physical base from take_from_hole
        if (!take_from_hole(free_, idx, seg.size, base)) {  // should not happen if idx valid
            free_ = std::move(free_backup);  // rollback holes
            allocated_ = std::move(alloc_backup);  // rollback allocated rows
            error_message = "Internal error while allocating segment \"" + seg.name + "\".";  // defensive path
            return false;  // abort allocation
        }  // end if
        allocated_.push_back(  // record successful segment placement
            AllocatedPartition{process_name, seg.name, base, seg.size});  // one allocated partition row
    }  // end for

    merge_adjacent_free(free_);  // tidy adjacent free fragments after sequence of takes
    return true;  // entire process placed
}  // end allocate_process

bool MemorySimulator::deallocate_process(const std::string& process_name,  // which process to remove entirely
                                         std::string& error_message) {  // error if unknown process
    bool found = false;  // whether any row matched name
    for (const auto& a : allocated_) {  // scan allocated table
        if (a.process_name == process_name) {  // found at least one segment
            found = true;  // mark found
            break;  // early exit from search loop
        }  // end if
    }  // end for
    if (!found) {  // nothing to free
        error_message = "No allocated process named \"" + process_name + "\".";  // user-facing error
        return false;  // failure
    }  // end if

    std::vector<Partition> reclaimed;  // segments turned back into holes
    std::vector<AllocatedPartition> kept;  // rows belonging to other processes
    kept.reserve(allocated_.size());  // avoid reallocations in common case
    for (const auto& a : allocated_) {  // partition allocated vector
        if (a.process_name == process_name) {  // this row belongs to freed process
            reclaimed.push_back(Partition{a.start, a.size});  // convert to hole fragment
        } else {  // keep row for another process
            kept.push_back(a);  // retain allocation entry
        }  // end if/else
    }  // end for
    allocated_ = std::move(kept);  // replace allocated table with filtered list
    free_.insert(free_.end(), reclaimed.begin(), reclaimed.end());  // append reclaimed fragments as holes
    merge_adjacent_free(free_);  // merge neighbours including newly adjacent holes
    return true;  // deallocation succeeded
}  // end deallocate_process

std::vector<std::string> MemorySimulator::allocated_process_names() const {  // unique names for menus
    std::set<std::string> names;  // set keeps sorted unique strings
    for (const auto& a : allocated_) {  // collect from every allocated row
        names.insert(a.process_name);  // insert ignores duplicates automatically
    }  // end for
    return std::vector<std::string>(names.begin(), names.end());  // copy set into vector for caller
}  // end allocated_process_names

}  // namespace memsim
