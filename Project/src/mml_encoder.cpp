#include "global_data.h"
#include "mml_encoder.h"

#include <iostream>

MinimizeMakespanLabelingEncoder::MinimizeMakespanLabelingEncoder(){};

MinimizeMakespanLabelingEncoder::~MinimizeMakespanLabelingEncoder(){};

void MinimizeMakespanLabelingEncoder::encode_and_solve()
{
    std::cout << "c [Main] Encoding and solving for graph: " << GlobalData::g->graph_name << ".\n";
    //TODO: Encode
};

void MinimizeMakespanLabelingEncoder::encode_and_print_dimacs()
{
    std::cout << "c [Main] Encoding and printing DIMACS for graph: " << GlobalData::g->graph_name << ".\n";
    //TODO: Encode
};
