#ifndef MML_INSTANCE_H
#define MML_INSTANCE_H

#include "../graph/graph.h"
#include "../enum/encode_type.h"
#include "instance_encoder.h"
#include "clause_container.h"
#include "sat_solver.h"

#include <string>

class MMLInstance
{
public:
    MMLInstance(int width);
    virtual ~MMLInstance();

    int encode_and_solve_mml();
    void encode_and_print_dimacs();

private:
    int SAT_res = 0;

    int verify_solution();
    bool extract_node_labels(std::vector<int> &node_labels);
};

#endif // MML_INSTANCE_H