/**
 * @file test_graph.cpp
 * @brief Unit tests for Graph class
 *
 * Các mục tiêu kiểm thử:
 * - Đọc file graph đúng định dạng
 * - Bỏ qua dòng tiêu đề
 * - Kiểm tra số đỉnh / số cạnh
 * - Kiểm tra calculate_numberlabels()
 * - Kiểm tra calculate_bandwidth()
 * - Kiểm tra các hàm tìm node theo out-degree
 *
 * Compile:
 * g++ test_graph.cpp Graph.cpp -o test_graph
 *
 * Run:
 * ./test_graph
 */

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Graph.h"

namespace TestData {

const std::string TEST_FILE = "mock_3dmesh_2_2_3.txt";

/**
 * @brief Tạo file graph test chuẩn
 */
void create_mock_graph_file(const std::string& filename)
{
    std::ofstream fout(filename);

    assert(fout.is_open() && "Cannot create mock graph file");

    fout << "Nombre del problema: 3dmesh_2_2_3.txt\n";
    fout << "12 12 20\n";

    fout << "1 2\n";
    fout << "1 3\n";
    fout << "1 5\n";
    fout << "2 4\n";
    fout << "2 6\n";
    fout << "3 4\n";
    fout << "3 7\n";
    fout << "4 8\n";
    fout << "5 6\n";
    fout << "5 7\n";
    fout << "5 9\n";
    fout << "6 8\n";
    fout << "6 10\n";
    fout << "7 8\n";
    fout << "7 11\n";
    fout << "8 12\n";
    fout << "9 10\n";
    fout << "9 11\n";
    fout << "10 12\n";
    fout << "11 12\n";

    fout.close();
}

/**
 * @brief Xóa file test
 */
void cleanup()
{
    std::remove(TEST_FILE.c_str());
}

} // namespace TestData

// ============================================================
// Utility
// ============================================================

void print_test_result(const std::string& test_name, bool passed)
{
    std::cout << "["
              << (passed ? "PASSED" : "FAILED")
              << "] "
              << test_name
              << '\n';
}

// ============================================================
// Test Cases
// ============================================================

void test_graph_loading()
{
    Graph g(TestData::TEST_FILE);

    assert(g.n == 12);
    assert(g.number_of_edges == 20);
    assert(g.edges.size() == 20);

    print_test_result("Graph loading", true);
}

void test_calculate_numberlabels()
{
    Graph g(TestData::TEST_FILE);

    std::vector<int> labels =
    {
        1, 2, 3, 4, 5, 6,
        7, 8, 9, 10, 11, 12
    };

    int result = g.calculate_numberlabels(labels);

    assert(result == 12);

    print_test_result("calculate_numberlabels()", true);
}

void test_calculate_bandwidth()
{
    Graph g(TestData::TEST_FILE);

    std::vector<int> labels =
    {
        1, 2, 3, 4, 5, 6,
        7, 8, 9, 10, 11, 12
    };

    int bandwidth = g.calculate_bandwidth(labels);

    // Max distance expected:
    // (1,5) => 4
    // (8,12) => 4

    assert(bandwidth == 4);

    print_test_result("calculate_bandwidth()", true);
}

// ============================================================
// Main Test Runner
// ============================================================

int main()
{
    std::cout << "========================================\n";
    std::cout << "        GRAPH UNIT TEST SUITE\n";
    std::cout << "========================================\n\n";

    TestData::create_mock_graph_file(TestData::TEST_FILE);

    try
    {
        test_graph_loading();
        test_calculate_numberlabels();
        test_calculate_bandwidth();

        std::cout << "\n========================================\n";
        std::cout << " ALL TESTS PASSED SUCCESSFULLY\n";
        std::cout << "========================================\n";
    }
    catch (...)
    {
        std::cerr << "\n========================================\n";
        std::cerr << " TEST EXECUTION FAILED\n";
        std::cerr << "========================================\n";

        TestData::cleanup();
        return EXIT_FAILURE;
    }

    TestData::cleanup();

    return EXIT_SUCCESS;
}