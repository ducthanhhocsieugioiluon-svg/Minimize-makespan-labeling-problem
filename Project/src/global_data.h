#ifndef GLOBAL_DATA_H
#define GLOBAL_DATA_H

#include "graph/graph.h"
#include "enum/encode_type.h"
#include "enum/sat_solver_type.h"
#include <unordered_map>
#include <limits>

class GlobalData
{
public:
    GlobalData();
    ~GlobalData();

    static Graph *g;

    static EncodeType encode_type;
    //static SearchStrategy search_strategy;
    //static SymmetryBreakingType symmetry_break_strategy;
    static SATSolverType sat_solver_type;

    static bool just_print_dimacs;
    static std::string dimacs_directory;

    static bool enable_solution_verification;
    static int split_limit;

    static int sample_rate; // Interval of sampler, in microseconds
    static int report_rate; // Interval of report, in number of sampler

    static float memory_limit;       // bound of total memory consumed by all the processes, in megabyte
    static float real_time_limit;    // bound of time consumed by main process, in seconds
    static float elapsed_time_limit; // bound of total time consumed by all the process, in seconds

    static void read_graph(std::string graph_file_name);

};

#endif // GLOBAL_DATA_H