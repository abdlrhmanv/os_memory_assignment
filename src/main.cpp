// =============================================================================
// TEAM CONTRACT — READ BEFORE MODIFYING (CSE / OS — MEMORY SEGMENTATION LAB)
// -----------------------------------------------------------------------------
// THIS FILE IS THE ONLY SUPPORTED APPLICATION ENTRY POINT FOR THE CLI SIMULATOR.
//
// WHAT THIS PROGRAM DOES:
//   - Reads total memory size, initial holes, then drives allocate / deallocate
//     operations on memsim::MemorySimulator (First-Fit or Best-Fit per request).
//   - Prints free table, allocated table, ASCII memory map, and segment tables
//     after setup and after each successful or failed allocation / deallocation.
//
// BUILD / RUN (from project root, after CMake or g++ per README):
//   ./build/memory_sim < test_input.txt
//   ./build/memory_sim   # interactive stdin
//
// INCLUDES:
//   - Paths below are relative to this file (src/main.cpp → ../include/memsim/).
//   - For IDE/clangd, compile_flags.txt or CMake should also add -Iinclude so
//     angle-bracket includes work if you switch back to <memsim/...> style.
//
// INPUT MIXING (IMPORTANT FOR TEAMMATES):
//   - We mix std::cin >> (numbers) with std::getline (names). After any >> read,
//     call clear_line_remainder() before the next getline, or the leftover newline
//     will be consumed as an “empty” line.
//
// KEEP main() AS A THIN MENU DRIVER:
//   - Core algorithms live in src/memsim/* and include/memsim/* — do not grow
//     allocation logic here; add helpers in the anonymous namespace only for I/O.
//
// IF YOU CHANGE STARTUP, MENU FLOW, OR INPUT ORDER → UPDATE README “Run / test”.
// =============================================================================

// Public API: simulator, types, and text reporters (tables + ASCII map).
#include "../include/memsim/memory_reporter.hpp"  // print_* / print_full_state
#include "../include/memsim/memory_simulator.hpp"  // MemorySimulator
#include "../include/memsim/types.hpp"  // Partition, SegmentDescriptor, FitPolicy

#include <iostream>  // std::cin, std::cout, std::cerr for console I/O
#include <limits>  // std::numeric_limits for ignore() up to end-of-line
#include <sstream>  // std::istringstream to parse one line as an integer
#include <string>  // std::string for process names, errors, prompts
#include <vector>  // std::vector<Partition> / SegmentDescriptor for input batches

namespace {  // helpers visible only in this translation unit

// Drop the rest of the current line after a formatted extraction (operator>>).
void clear_line_remainder() {  // flush stdin through next newline
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // discard until \n or EOF
}  // end clear_line_remainder

// Read one line as a single integer (safer than >> when mixing with getline later).
bool read_int_line(const std::string& label, int& out) {  // prompt then parse whole line as int
    std::cout << label;  // show prompt (may or may not end with newline)
    std::string line;  // buffer one line of user input
    if (!std::getline(std::cin, line)) {  // read line or detect EOF
        return false;  // EOF or input failure
    }  // end if
    std::istringstream iss(line);  // wrap line in stream for formatted parse
    if (!(iss >> out)) {  // extract single int
        return false;  // non-numeric or empty line
    }  // end if
    return true;  // success
}  // end read_int_line

// Read one integer with >> (used only where the next token is known to be numeric).
bool read_int_stream(const std::string& label, int& out) {  // prompt then std::cin >> out
    std::cout << label;  // prompt
    if (!(std::cin >> out)) {  // formatted extract
        return false;  // parse failure
    }  // end if
    return true;  // success
}  // end read_int_stream

// Map menu choice to allocation policy enum used by MemorySimulator::allocate_process.
memsim::FitPolicy read_fit_policy() {  // ask user for first vs best fit
    int choice = 1;  // default first-fit
    if (!read_int_line("Allocation method (1 = First-Fit, 2 = Best-Fit): ", choice)) {  // read choice line
        return memsim::FitPolicy::FirstFit;  // default on bad/EOF input
    }  // end if
    return choice == 2 ? memsim::FitPolicy::BestFit : memsim::FitPolicy::FirstFit;  // map 2 to BestFit else FirstFit
}  // end read_fit_policy

}  // namespace

int main() {  // CLI entry point
    std::cout << "=== Segmentation memory simulator (First-Fit / Best-Fit) ===\n\n";  // banner

    // --- Phase 1: total address space size (upper bound for validation in simulator)
    int total_memory = 0;  // will hold configured memory size
    if (!read_int_stream("Total memory size (bytes/units): ", total_memory)) {  // read total
        std::cerr << "Invalid input.\n";  // complain
        return 1;  // exit error
    }  // end if
    clear_line_remainder();  // consume newline after the number
    if (total_memory <= 0) {  // reject non-positive
        std::cerr << "Total memory must be positive.\n";  // error message
        return 1;  // exit error
    }  // end if

    memsim::MemorySimulator sim(total_memory);  // construct simulator; holes empty until set_initial_holes

    // --- Phase 2: initial free partitions (holes); only these regions are allocatable
    int num_holes = 0;  // count of hole rows user will enter
    if (!read_int_stream("Number of initial holes (free partitions): ", num_holes)) {  // read count
        std::cerr << "Invalid input.\n";  // error
        return 1;  // exit
    }  // end if
    clear_line_remainder();  // newline after count
    if (num_holes < 0) {  // reject negative count
        std::cerr << "Number of holes cannot be negative.\n";  // error
        return 1;  // exit
    }  // end if

    std::vector<memsim::Partition> initial_holes;  // accumulate hole structs
    initial_holes.reserve(static_cast<std::size_t>(num_holes));  // avoid realloc if count known
    for (int i = 0; i < num_holes; ++i) {  // read each hole
        int start = 0;  // hole base address
        int size = 0;  // hole length
        std::cout << "Hole " << (i + 1) << " — starting address: ";  // prompt start
        if (!(std::cin >> start)) {  // read start
            std::cerr << "Invalid input.\n";  // error
            return 1;  // exit
        }  // end if
        std::cout << "Hole " << (i + 1) << " — size: ";  // prompt size
        if (!(std::cin >> size)) {  // read size
            std::cerr << "Invalid input.\n";  // error
            return 1;  // exit
        }  // end if
        initial_holes.push_back(memsim::Partition{start, size});  // store hole
    }  // end for
    clear_line_remainder();  // before first getline-driven menu / allocate

    std::string err;  // reused error string for setup / allocate / deallocate
    if (!sim.set_initial_holes(initial_holes, err)) {  // validate and load holes
        std::cerr << err << '\n';  // print validation failure
        return 1;  // exit
    }  // end if

    std::cout << "\nInitial configuration loaded.\n\n";  // confirm setup
    memsim::print_full_state(sim);  // print all tables and map

    // --- Phase 3: interactive menu until EOF or Quit
    for (;;) {  // main menu loop
        std::cout
            << "\n--- Menu ---\n"
               "1) Allocate a process\n"
               "2) Deallocate a process\n"
               "3) Show tables & memory layout\n"
               "4) Quit\n"
               "Choice: ";  // menu text
        int cmd = 0;  // user command number
        if (!(std::cin >> cmd)) {  // read command or hit EOF
            break;  // EOF — exit loop
        }  // end if
        clear_line_remainder();  // newline after cmd

        if (cmd == 4) {  // quit
            break;  // leave loop
        }  // end if
        if (cmd == 3) {  // show state
            memsim::print_full_state(sim);  // dump tables
            continue;  // next iteration
        }  // end if
        if (cmd == 2) {  // deallocate branch
            const auto names = sim.allocated_process_names();  // list names for user
            if (names.empty()) {  // nothing allocated
                std::cout << "No processes to deallocate.\n";  // inform user
                continue;  // back to menu
            }  // end if
            std::cout << "Allocated processes:\n";  // heading
            for (std::size_t i = 0; i < names.size(); ++i) {  // enumerate
                std::cout << "  " << (i + 1) << ") " << names[i] << '\n';  // numbered list
            }  // end for
            std::cout << "Enter process name to deallocate: ";  // prompt
            std::string pname;  // name to free
            if (!std::getline(std::cin, pname)) {  // read line
                break;  // EOF
            }  // end if
            if (!sim.deallocate_process(pname, err)) {  // attempt dealloc
                std::cout << err << '\n';  // show error
            } else {  // success
                std::cout << "Deallocated \"" << pname << "\".\n";  // confirm
                memsim::print_full_state(sim);  // refreshed state
            }  // end if/else
            continue;  // next menu
        }  // end if cmd==2
        if (cmd != 1) {  // unknown command
            std::cout << "Unknown choice.\n";  // warn
            continue;  // menu again
        }  // end if

        // --- Allocate one process: name, segment list, policy (atomic in simulator)
        std::cout << "Process name (e.g. P1): ";  // prompt process id
        std::string process_name;  // owning process name
        if (!std::getline(std::cin, process_name)) {  // read name
            break;  // EOF
        }  // end if

        int num_segments = 0;  // how many segments
        if (!read_int_line("Number of segments: ", num_segments)) {  // read count line
            std::cerr << "Invalid input.\n";  // error
            break;  // leave loop on hard failure
        }  // end if
        if (num_segments <= 0) {  // reject
            std::cout << "Number of segments must be positive.\n";  // message
            continue;  // menu
        }  // end if

        std::vector<memsim::SegmentDescriptor> segments;  // build request list
        segments.reserve(static_cast<std::size_t>(num_segments));  // capacity hint
        for (int s = 0; s < num_segments; ++s) {  // each segment
            std::cout << "Segment " << (s + 1) << " name: ";  // prompt segment name
            std::string seg_name;  // segment id string
            if (!std::getline(std::cin, seg_name)) {  // read name
                return 1;  // abort program on EOF mid-allocation
            }  // end if
            int seg_size = 0;  // segment size
            if (!read_int_line("Segment " + std::to_string(s + 1) + " size: ", seg_size)) {  // read size
                std::cerr << "Invalid input.\n";  // error
                return 1;  // abort
            }  // end if
            segments.push_back(memsim::SegmentDescriptor{std::move(seg_name), seg_size});  // append descriptor
        }  // end for

        const memsim::FitPolicy policy = read_fit_policy();  // ask fit algorithm

        if (!sim.allocate_process(process_name, segments, policy, err)) {  // try atomic allocate
            std::cout << err << '\n';  // failure message (state rolled back in sim)
            memsim::print_full_state(sim);  // show consistent post-failure state
        } else {  // success
            std::cout << "Allocated process \"" << process_name << "\".\n";  // confirm
            memsim::print_full_state(sim);  // show new state
        }  // end if/else
    }  // end for menu

    std::cout << "Goodbye.\n";  // polite exit
    return 0;  // success to OS
}  // end main
