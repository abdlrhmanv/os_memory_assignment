// =============================================================================
// TEAM CONTRACT — src/memsim/memory_reporter.cpp
// -----------------------------------------------------------------------------
// TEXT RENDERING of simulator state: holes table, allocated table, ASCII map,
// segment tables. No allocation logic — read-only via const MemorySimulator&.
//
// print_memory_layout builds a synthetic “timeline” (holes + alloc + gaps) for
// the assignment’s “memory drawing” output.
// =============================================================================

#include "../../include/memsim/memory_reporter.hpp"  // declarations for print_* overloads
#include "../../include/memsim/memory_simulator.hpp"  // MemorySimulator for state queries

#include <algorithm>  // std::sort for timeline ordering
#include <iostream>  // default stream std::cout for overloads without ostream
#include <map>  // std::map to group segment rows by process name
#include <ostream>  // std::ostream parameter type
#include <tuple>  // std::tuple for (start,end,kind,label) intermediate items
#include <vector>  // std::vector for timeline and item lists

namespace memsim {  // reporter functions live in memsim namespace

namespace {  // file-local types/constants for ASCII map rendering

// One row for the ASCII map: inclusive [start,end], kind, human-readable label.
struct MapRegion {  // describes one contiguous span on the linear address line
    int start{};  // inclusive start address
    int end{};  // inclusive end address
    enum class Kind { Unavailable, Free, Allocated } kind{};  // how to draw / label span
    std::string label;  // text shown beside the span in layout output
};  // end struct MapRegion

// Max width of the horizontal ASCII bar (ruler) for very large memories.
constexpr int kLayoutBarWidth = 80;  // cap ruler character width for readability

}  // end anonymous namespace

void print_free_table(const MemorySimulator& sim) {  // convenience: print to cout
    print_free_table(sim, std::cout);  // delegate to ostream overload
}  // end print_free_table

void print_free_table(const MemorySimulator& sim, std::ostream& out) {  // holes table to any stream
    const auto& free_ = sim.free_partitions();  // read holes from simulator
    out << "--- Free partitions (holes) ---\n";  // section header
    if (free_.empty()) {  // no holes configured
        out << "  (none)\n";  // placeholder row
        return;  // nothing more to print
    }  // end if
    out << "  Start\tSize\tEnd\n";  // column headers tab-separated
    for (const auto& h : free_) {  // one line per hole
        const int end = h.start + h.size - 1;  // inclusive end from start+size
        out << "  " << h.start << '\t' << h.size << '\t' << end << '\n';  // data row
    }  // end for
}  // end print_free_table

void print_allocated_table(const MemorySimulator& sim) {  // convenience: print to cout
    print_allocated_table(sim, std::cout);  // delegate to ostream overload
}  // end print_allocated_table

void print_allocated_table(const MemorySimulator& sim, std::ostream& out) {  // allocated table
    const auto& allocated_ = sim.allocated_partitions();  // read allocated rows
    out << "--- Allocated partitions ---\n";  // section header
    if (allocated_.empty()) {  // nothing allocated yet
        out << "  (none)\n";  // placeholder
        return;  // done
    }  // end if
    out << "  Process\tSegment\tStart\tSize\tEnd\n";  // column headers
    for (const auto& a : allocated_) {  // one row per allocated segment
        const int end = a.start + a.size - 1;  // inclusive end address
        out << "  " << a.process_name << '\t' << a.segment_name << '\t' << a.start << '\t'  // ids and start
            << a.size << '\t' << end << '\n';  // size and end on continuation
    }  // end for
}  // end print_allocated_table

void print_memory_layout(const MemorySimulator& sim) {  // convenience: layout to cout
    print_memory_layout(sim, std::cout);  // delegate
}  // end print_memory_layout

void print_memory_layout(const MemorySimulator& sim, std::ostream& out) {  // ASCII map + ruler
    const int total_memory_ = sim.total_memory();  // simulated memory size
    const auto& free_ = sim.free_partitions();  // holes for map
    const auto& allocated_ = sim.allocated_partitions();  // allocated spans for map

    out << "--- Memory layout [0 .. " << (total_memory_ - 1) << "] ---\n";  // title with index range

    // Collect free and allocated spans, then sort by start for a left-to-right sweep.
    std::vector<std::tuple<int, int, MapRegion::Kind, std::string>> items;  // unsorted span list
    items.reserve(free_.size() + allocated_.size());  // preallocate capacity
    for (const auto& h : free_) {  // each hole becomes a Free span
        const int end = h.start + h.size - 1;  // inclusive end
        items.emplace_back(h.start, end, MapRegion::Kind::Free, "FREE (hole)");  // tuple row
    }  // end for
    for (const auto& a : allocated_) {  // each allocated partition becomes Allocated span
        const int end = a.start + a.size - 1;  // inclusive end
        items.emplace_back(a.start, end, MapRegion::Kind::Allocated,  // kind Allocated
                           a.process_name + ":" + a.segment_name);  // composite label
    }  // end for
    std::sort(items.begin(), items.end(),  // order by start ascending
              [](const auto& x, const auto& y) { return std::get<0>(x) < std::get<0>(y); });  // compare first tuple field

    // Fill gaps between holes/alloc and tail as UNAVAILABLE (not part of initial holes).
    std::vector<MapRegion> timeline;  // ordered non-overlapping regions covering [0,total)
    int cursor = 0;  // next address not yet covered in timeline
    for (const auto& tup : items) {  // walk sorted holes+alloc
        const int s = std::get<0>(tup);  // span start
        const int e = std::get<1>(tup);  // span end inclusive
        const auto kind = std::get<2>(tup);  // Free or Allocated
        const std::string& label = std::get<3>(tup);  // label string
        if (cursor < s) {  // gap before this span
            timeline.push_back(MapRegion{cursor, s - 1, MapRegion::Kind::Unavailable,  // gap region
                                         "UNAVAILABLE (not an initial hole)"});  // explanatory label
        }  // end if
        timeline.push_back(MapRegion{s, e, kind, label});  // actual hole or alloc span
        cursor = e + 1;  // advance past this span
    }  // end for
    if (cursor < total_memory_) {  // tail gap after last known span
        timeline.push_back(MapRegion{cursor, total_memory_ - 1, MapRegion::Kind::Unavailable,  // tail unavailable
                                     "UNAVAILABLE (not an initial hole)"});  // label
    }  // end if

    // Ruler: compress [0, total) into `scale` character cells for a fixed-width bar.
    const int scale = std::max(1, total_memory_ <= kLayoutBarWidth ? total_memory_ : kLayoutBarWidth);  // bar width in chars
    const double units_per_cell =  // average memory units represented per ruler cell
        total_memory_ > 0 ? static_cast<double>(total_memory_) / static_cast<double>(scale) : 1.0;  // avoid div by zero

    out << "Linear ruler (each cell ~ " << units_per_cell  // explain compression
        << " unit(s); dots + decade marks):\n";  // finish header line
    out << '0';  // left mark at address zero
    for (int col = 1; col < scale; ++col) {  // fill middle ruler chars
        out << static_cast<char>(col % 10 == 0 ? '|' : '.');  // decade tick or dot
    }  // end for
    out << ' ' << total_memory_ << "\n";  // right end shows total size boundary

    for (const auto& tr : timeline) {  // print each timeline region with mini-bar
        char symbol = '?';  // default unknown symbol
        switch (tr.kind) {  // pick ASCII symbol per kind
            case MapRegion::Kind::Free:  // free hole
                symbol = '.';  // dot for hole
                break;  // done Free case
            case MapRegion::Kind::Allocated:  // used memory
                symbol = '#';  // hash for allocated
                break;  // done Allocated case
            case MapRegion::Kind::Unavailable:  // outside initial holes
                symbol = 'X';  // X for unavailable
                break;  // done Unavailable case
        }  // end switch
        const int span = tr.end - tr.start + 1;  // inclusive span length in units
        out << "[" << tr.start << " - " << tr.end << "] (" << span << ")\t" << tr.label << "\n  ";  // human line + indent for bar

        // Map this region’s address span onto character indices [0, scale-1].
        auto clamp_index = [&](int v) {  // clamp logical cell index into bar range
            if (v < 0) {  // below bar
                return 0;  // clamp to left
            }  // end if
            if (v > scale - 1) {  // above bar
                return scale - 1;  // clamp to right
            }  // end if
            return v;  // in range
        };  // end lambda
        const int cell0 =  // left cell index for region start
            clamp_index(static_cast<int>(static_cast<double>(tr.start) / units_per_cell));  // scale start
        const int cell1 = clamp_index(  // right cell index for region end
            static_cast<int>(static_cast<double>(tr.end + 1) / units_per_cell) - 1);  // scale end exclusive minus one
        const int from = std::min(cell0, cell1);  // ensure from <= to
        const int to = std::max(cell0, cell1);  // inclusive right cell
        for (int i = 0; i < scale; ++i) {  // paint one char per ruler column
            out << (i >= from && i <= to ? symbol : ' ');  // symbol inside span else space
        }  // end for
        out << '\n';  // end region block
    }  // end for timeline
}  // end print_memory_layout

void print_segment_tables(const MemorySimulator& sim) {  // convenience: segment tables to cout
    print_segment_tables(sim, std::cout);  // delegate
}  // end print_segment_tables

void print_segment_tables(const MemorySimulator& sim, std::ostream& out) {  // per-process segment table view
    const auto& allocated_ = sim.allocated_partitions();  // source rows
    out << "--- Segment tables (per process) ---\n";  // section header
    if (allocated_.empty()) {  // no processes
        out << "  (no processes allocated)\n";  // message
        return;  // done
    }  // end if

    std::map<std::string, std::vector<AllocatedPartition>> by_process;  // group rows by process name
    for (const auto& a : allocated_) {  // accumulate
        by_process[a.process_name].push_back(a);  // append row under process key
    }  // end for

    for (const auto& [pname, rows] : by_process) {  // one block per process
        out << "Process: " << pname << "\n";  // process heading
        out << "  Segment\tSize\tBase\tLimit\n";  // table header per assignment style
        for (const auto& a : rows) {  // each segment row for this process
            const int limit = a.start + a.size - 1;  // limit register = last address in segment
            out << "  " << a.segment_name << '\t' << a.size << '\t' << a.start << '\t' << limit  // print row
                << '\n';  // newline after limit
        }  // end for rows
    }  // end for processes
}  // end print_segment_tables

void print_full_state(const MemorySimulator& sim) {  // convenience: full dump to cout
    print_full_state(sim, std::cout);  // delegate
}  // end print_full_state

void print_full_state(const MemorySimulator& sim, std::ostream& out) {  // all sections in order
    print_free_table(sim, out);  // holes first
    print_allocated_table(sim, out);  // then allocated list
    print_memory_layout(sim, out);  // then linear map
    print_segment_tables(sim, out);  // finally per-process tables
}  // end print_full_state

}  // namespace memsim
