#ifndef MML_ENCODER_H
#define MML_ENCODER_H

class MinimizeMakespanLabelingEncoder
{
public:
    MinimizeMakespanLabelingEncoder();
    ~MinimizeMakespanLabelingEncoder();

    void encode_and_solve();
    void encode_and_print_dimacs();
};
#endif // CABW_ENCODER_H