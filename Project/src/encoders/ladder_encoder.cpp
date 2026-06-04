#include "ladder_encoder.h"
#include "../global_data.h"
#include "instance_data.h"
#include <iostream>
#include <algorithm>
#include <numeric>
#include <cmath>

LadderEncoder::LadderEncoder() {}
LadderEncoder::~LadderEncoder() {}

void LadderEncoder::encode_minimize_makespan_labeling()
{
    if (InstanceData::width < 1 || InstanceData::width > GlobalData::g->n)
    {
        std::cout << "c Non-valid value of w, nothing to encode.\n";
        return;
    }
    do_encode_antibandwidth();
}

void LadderEncoder::do_encode_antibandwidth()
{
    aux_vars.clear();
    obj_k_aux_vars.clear();
    encode_vertices();
    encode_obj_k();
}


/**
 * @brief Hàm lấy biến phụ của bài toán obj_k, được xác định bởi giá trị đầu tiên và cuối cùng của chuỗi
 * @param firstVar là giá trị đầu tiên của chuỗi
 * @param lastVar là giá trị cuối cùng của chuỗi
 * @return Giả về biến phụ tương ứng với chuỗi có firstVar và lastVar
 */

int LadderEncoder::get_obj_k_aux_var(int first, int last)
{
    auto pair = obj_k_aux_vars.find({first, last});

    if (pair != obj_k_aux_vars.end())
    {
        return pair->second;
    }
    if (first == last)
    {
        return first;
    }
    int new_obj_k_aux_var = InstanceData::vh->get_new_var();
    obj_k_aux_vars.insert({{first, last}, new_obj_k_aux_var});
    return new_obj_k_aux_var;
}

/**
 * @brief Mã hóa các ràng buộc gán nhãn cho đỉnh (Vertex Constraints).
 *
 * Đảm bảo rằng mỗi đỉnh trong đồ thị được gán chính xác một nhãn duy nhất
 * (Exactly-One Constraint).
 *
 * @details
 * Giả sử đồ thị có:
 *   - N đỉnh
 *   - N nhãn
 *
 * Sử dụng ma trận biến Boolean:
 *
 *      X[i][j]
 *
 * với ý nghĩa:
 *
 *      X[i][j] = TRUE
 *
 * nếu đỉnh i được gán nhãn j.
 *
 * Trong mô hình toán học, các chỉ số đỉnh và nhãn được đánh số từ 1:
 *
 *      i ∈ {1, ..., N}
 *      j ∈ {1, ..., N}
 *
 * Tuy nhiên, trong quá trình mã hóa SAT, các chỉ số được lưu trữ theo
 * chuẩn C/C++ bắt đầu từ 0:
 *
 *      i ∈ {0, ..., N-1}
 *      j ∈ {0, ..., N-1}
 *
 * Mỗi biến X[i][j] được ánh xạ thành một biến SAT duy nhất theo công thức:
 *
 *      var(i, j) = j * N + i + 1
 *
 * Nhờ đó:
 *   - Các biến của cùng một nhãn được lưu liên tiếp.
 *   - Mỗi cặp (i, j) tương ứng với đúng một ID SAT.
 *   - ID luôn dương và bắt đầu từ 1 theo chuẩn DIMACS.
 *
 * Sau khi tạo các biến, hàm áp dụng ràng buộc Exactly-One cho tập:
 *
 *      {X[i][0], X[i][1], ..., X[i][N-1]}
 *
 * của từng đỉnh i để đảm bảo mỗi đỉnh nhận đúng một nhãn.
 * 
 * @see encode_exactly_one_product
 */
void LadderEncoder::encode_vertices()
{
    for (int i = 0; i < GlobalData::g->n; i++)
    {
        std::vector<int> node_vertices_eo(GlobalData::g->n);
        int j = 0;
        for (auto &x : node_vertices_eo)
            {
                x = j * GlobalData::g->n + i + 1;
                ++j;
            }
        encode_exactly_one_product(node_vertices_eo);
    }
}


/**
 * @brief Mã hóa ràng buộc Exactly-One (EO) bằng Product Encoding.
 *
 * Đảm bảo rằng trong tập biến đầu vào `vars`, có đúng một biến được
 * gán giá trị TRUE.
 *
 * @details
 * Product Encoding giảm số lượng mệnh đề và biến phụ so với các phương
 * pháp EO trực tiếp bằng cách ánh xạ tập biến vào một lưới ảo kích thước
 * p × q, trong đó:
 *
 *      p · q ≥ |vars|
 *
 * Hai tập biến phụ được tạo ra:
 *
 *      U = {u₀, u₁, ..., uₚ₋₁}
 *      V = {v₀, v₁, ..., v_ₚ₋₁}
 *
 * Mỗi biến gốc xₖ được ánh xạ tới một ô (i, j) trên lưới và thỏa:
 *
 *      xₖ → (uᵢ ∧ vⱼ)
 *
 * Tương đương với hai mệnh đề CNF:
 *
 *      (¬xₖ ∨ uᵢ)
 *      (¬xₖ ∨ vⱼ)
 *
 * Thuật toán gồm các bước:
 *
 * 1. Tạo hai tập biến phụ U và V.
 *
 * 2. Liên kết mỗi biến gốc với một cặp biến phụ tương ứng
 *    theo vị trí (hàng, cột) trên lưới.
 *
 * 3. Thêm ràng buộc At-Least-One trên tập biến gốc:
 *
 *      (x₀ ∨ x₁ ∨ ... ∨ xₙ₋₁)
 *
 * 4. Thêm ràng buộc At-Most-One trên U và V
 *    bằng Sequential Encoding.
 *
 * Vì mỗi biến TRUE kích hoạt đồng thời một hàng và một cột,
 * trong khi U và V đều bị ràng buộc AMO, nên không thể tồn tại
 * hai biến gốc cùng TRUE. Kết hợp với ràng buộc At-Least-One,
 * ta thu được ràng buộc Exactly-One.
 *
 * Complexity:
 *   - Auxiliary variables : O(√N)
 *   - Clauses            : O(N)
 *
 * Đây là một trong những phương pháp EO hiệu quả cho các bài toán SAT
 * có số lượng biến lớn.
 *
 * @param vars Danh sách các biến SAT cần áp dụng ràng buộc Exactly-One.
 * @see encode_amo_seq
 */
void LadderEncoder::encode_exactly_one_product(const std::vector<int> &vars)
{
    if (vars.size() < 2)
    {
        return;
    }
    if (vars.size() == 2)
    {
        InstanceData::cc->add_clause({vars[0], vars[1]});
        InstanceData::cc->add_clause({-1 * vars[0], -1 * vars[1]});
    }

    int len = vars.size();
    int p = std::ceil(std::sqrt(len));
    int q = std::ceil((float)len / (float)p);
    
    std::vector<int> u_vars;
    std::vector<int> v_vars;
    for (int i = 1; i <= p; i++)
    {
        int new_var = InstanceData::vh->get_new_var();
        u_vars.push_back(new_var);
        aux_vars.insert({new_var, new_var});
    }
    for (int j = 1; j <= q; ++j)
    {
        int new_var = InstanceData::vh->get_new_var();
        v_vars.push_back(new_var);
        aux_vars.insert({new_var, new_var});
    }
    int i, j;
    std::vector<int> or_clause = std::vector<int>();
    for (int idx = 0; idx < (int)vars.size(); idx++)
    {
        i = std::floor(idx/p);
        j = idx % p;

        InstanceData::cc->add_clause({-1 * vars[idx], v_vars[i]});
        InstanceData::cc->add_clause({-1 * vars[idx], u_vars[i]});

        or_clause.push_back(vars[idx]);
    }
    InstanceData::cc->add_clause(or_clause);
    
    encode_amo_seq(u_vars);
    encode_amo_seq(v_vars);
}


/**
 * @brief Mã hóa ràng buộc At-Most-One (AMO) bằng Sequential Encoding.
 *
 * Đảm bảo rằng trong tập biến đầu vào `vars`, nhiều nhất chỉ có một biến
 * được gán giá trị TRUE.
 *
 * @details
 * Với các biến đầu vào:
 *   x₀, x₁, ..., xₙ₋₁
 *
 * Sinh thêm các biến phụ:
 *   s₁, s₂, ..., sₙ₋₂
 *
 * Trong đó sᵢ biểu diễn trạng thái:
 *   "Đã tồn tại ít nhất một biến TRUE trong đoạn x₀ ... xᵢ".
 *
 * Với mỗi bước, ta thêm các mệnh đề CNF:
 *
 * 1. Lan truyền trạng thái:
 *      sᵢ₋₁ → sᵢ
 *      xᵢ   → sᵢ
 *
 *    CNF:
 *      (¬sᵢ₋₁ ∨ sᵢ)
 *      (¬xᵢ   ∨ sᵢ)
 *
 * 2. Ngăn hai biến cùng TRUE:
 *      ¬(sᵢ₋₁ ∧ xᵢ)
 *
 *    CNF:
 *      (¬sᵢ₋₁ ∨ ¬xᵢ)
 *
 * Nhờ đó, nếu đã xuất hiện một biến TRUE trước đó thì mọi biến phía sau
 * buộc phải FALSE.
 *
 * Complexity:
 *   - Auxiliary variables : N - 2
 *   - Clauses            : 3N - 4
 *
 * @param vars Danh sách các biến SAT cần áp dụng ràng buộc AMO.
 */
void LadderEncoder::encode_amo_seq(const std::vector<int> &vars)
{
    if (vars.size() < 2)
        return;

    int prev = vars[0];

    for (int idx = 1; idx < (int)vars.size() - 1; ++idx)
    {
        int curr = vars[idx];
        int next = InstanceData::vh->get_new_var();
        aux_vars.insert({next, next});
        InstanceData::cc->add_clause({-1 * prev, -1 * curr});
        InstanceData::cc->add_clause({-1 * prev, next});
        InstanceData::cc->add_clause({-1 * curr, next});

        prev = next;
    }
    InstanceData::cc->add_clause({-1 * prev, -1 * vars[vars.size() - 1]});
};


/**
 * @brief Encode the objective-K constraints.
 * 
 * @details
 * Đây là hàm điều phối chính chịu trách nhiệm xây dựng toàn bộ mô hình SAT
 * Cho một giá trị mục tiêu K, hiệu 2 nhãn liền kề K nhỏ nhất là lớn nhất
 * 
 * Quá trình mã hóa gồm hai giai đoạn
 * 
 * 1. Stair Generation
 *    - Duyệt qua toàn bộ các đỉnh của đồ thị.
 *    - Xây dựng cấu trúc các tầng (stairs/windows).
 *    - Thêm các ràng buộc nội bộ cho từng tầng.
 * 
 * 2. Edge Gluing
 *    - Duyệt qua tất cả các cạnh của đồ thị.
 *    - Liên kết các tầng tương ứng với hai đầu mút của mỗi cạnh.
 *    - Thêm các ràng buộc bảo đảm tính nhất quán giữa các tầng.
 * 
 * @see encode_stair
 * @see glue_stair
 * 
 * @note Danh sách cạnh trong `GlobalData::g->edges` sử dụng chỉ số
 *       1-based, trong khi các hàm mã hóa nội bộ sử dụng 0-based.
 *       Vì vậy cần chuyển đổi:
 *
 *           u = edge.first  - 1;
 *           v = edge.second - 1;
 */
void LadderEncoder::encode_obj_k()
{
    for (int i = 0; i < GlobalData::g->n; i++)
    {
        encode_stair(i);
    }
    for (auto edge : GlobalData::g->edges)
    {
        glue_stair(edge.first - 1, edge.second - 1);
    }
}


/**
 * @brief Mã hóa ràng buộc Ladder AMO
 * 
 * @details
 * Mỗi Ladder thì được chia ra thành các windows có kích thước w, windows cuối có thể có kích thước khác w
 * 
 * 1. Encode window
 *      - Số window là làm tròn lên của n/w
 *      - Chỉ số của window bắt đầu từ 0 (1-based)
 * 
 * 2. Glue window
 *      - Kết nối window hiện tại với window ngay sau đó
 *          Minh họa
 *          Stair với n=10, width=4:
 *          Window 0      Window 1      Window 2
 *          [1-4]         [5-8]         [9-10]
 *          1   2   3   4   
 *              2   3   4   5
 *                  3   4   5   6
 *                      4   5   6   7
 *                          5   6   7   8  ← glue_window(0, stair)
 *                              6   7   8   9
 *                                  7   8   9   10
 *                                      8   9   10  
 *                                          9   10     
 *                                              10
 * 3. Ràng buộc EO cho window
 *      - Vì mỗi đỉnh chỉ được gán 1 nhãn mà nhãn được chọn chỉ làm trong 1 cửa sổ nên chỉ chọn chính xác 1 cửa sổ
 *      - Dù đã có vertice constraint ở trên nhưng các làm như này giúp tối ưu hơn
 * 
 * @param stair Chỉ số stair tương ứng với chỉ số đỉnh trong đồ thị (0-based)
 *              VD: stair=0 → đỉnh 0, stair=1 → đỉnh 1, ...
 *              Dùng để tính offset biến SAT: offset = stair * GlobalData::g->n
 *
 * @see encode_window()     
 * @see glue_window()        
 * @see get_obj_k_aux_var() 
 * @see encode_vertices()    
 * @see glue_stair()       
 *
 * @note Comment: "Embedded labels into encode_stair" - nhãn constraint được tích hợp
 *       trong cấu trúc window để tối ưu hơn so với encode_labels() riêng lẻ
 */
void LadderEncoder::encode_stair(int stair)
{
    if (is_debug_mode)
        std::cout << "Encode stair " << stair << " with width " << InstanceData::width << ".\n";

    for (int gw = 0; gw < ceil((float)(GlobalData::g->n) / InstanceData::width); gw++)
    {
        if (is_debug_mode)
            std::cout << "Encode window " << gw << ".\n";
        encode_window(gw, stair);
    }

    for (int gw = 0; gw < ceil((float)(GlobalData::g->n) / InstanceData::width) - 1; gw++)
    {
        if (is_debug_mode)
            std::cout << "Glue window " << gw << " with window " << gw + 1 << ".\n";
        glue_window(gw, stair);
    }


    // Embedded labels using constructed windows
    std::vector<std::pair<int, int>> windows = {};
    int number_windows = ceil((float)GlobalData::g->n / InstanceData::width);

    for (int i = 0; i < number_windows; i++)
    {
        int stair_anchor = stair * GlobalData::g->n;
        int window_anchor = i * InstanceData::width;
        if (window_anchor + InstanceData::width > GlobalData::g->n)
            windows.push_back({stair_anchor + window_anchor + 1, stair_anchor + GlobalData::g->n});
        else
            windows.push_back({stair_anchor + window_anchor + 1, stair_anchor + window_anchor + InstanceData::width});
    }

    std::vector<int> alo_clause = {};
    for (int i = 0; i < number_windows; i++)
    {
        int first_window_aux_var = get_obj_k_aux_var(windows[i].first, windows[i].second);
        alo_clause.push_back(first_window_aux_var);
        for (int j = i + 1; j < number_windows; j++)
        {
            int second_window_aux_var = get_obj_k_aux_var(windows[j].first, windows[j].second);
            InstanceData::cc->add_clause({-first_window_aux_var, -second_window_aux_var});
        }
    }
    InstanceData::cc->add_clause(alo_clause);
}


/**
 * @brief Mã hóa các ràng buộc SAT cho một cửa sổ (window) trong cấu trúc Ladder.
 *
 * @details
 * Mỗi tầng (stair) được chia thành nhiều cửa sổ có kích thước cố định
 * `InstanceData::width`. Hàm này sinh các mệnh đề CNF tương ứng với một cửa sổ nhằm mô tả các ràng buộc cục bộ của bài toán.
 *
 * Tùy theo vị trí của cửa sổ trong tầng, cấu trúc mã hóa sẽ khác nhau:
 *
 * 1. Cửa sổ đầu tiên
 *    - Chỉ chứa nhánh dưới (lower path).
 *    - Sinh các ràng buộc đơn điệu trên các khoảng nhãn bắt đầu từ đầu miền nhãn.
 *
 * 2. Cửa sổ trung gian
 *    - Chứa đồng thời nhánh trên (upper path) và nhánh dưới (lower path).
 *    - Sinh các ràng buộc lan truyền giữa các khoảng nhãn liên tiếp.
 *    - Liên kết các biến phụ biểu diễn những khoảng nhãn chồng lấp nhau.
 *
 * 3. Cửa sổ cuối cùng
 *    - Chỉ chứa nhánh trên (upper path).
 *    - Hỗ trợ trường hợp số lượng nhãn còn lại nhỏ hơn kích thước chuẩn
 *      của một cửa sổ.
 *
 * Các biến phụ được tạo bởi `get_obj_k_aux_var(a, b)` dùng để biểu diễn
 * thông tin của khoảng nhãn [a, b]. Những biến này được tái sử dụng khi
 * cùng một khoảng xuất hiện nhiều lần nhằm giảm số lượng biến và mệnh đề
 * được sinh ra.
 *
 *
 * @param window Chỉ số cửa sổ trong tầng hiện tại (0-based).
 * @param stair  Chỉ số tầng đang được mã hóa (0-based).
 *
 * @see encode_stair()
 * @see glue_window()
 * @see get_obj_k_aux_var()
 */
void LadderEncoder::encode_window(int window, int stair)
{
    int offset = stair * GlobalData::g->n;

    if (window == 0)
    {
        int lastVar = window * InstanceData::width + InstanceData::width;
        for (int i = InstanceData::width - 1; i >= 1; i--)
        {
            int var = window + InstanceData::width + i;
            InstanceData::cc->add_clause({-(offset + var),
                                        get_obj_k_aux_var(offset + var, offset + lastVar)});
        }

        for (int i = InstanceData::width; i >= 2; i--)
        {
            int var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + var, offset + lastVar),
                                        get_obj_k_aux_var(offset + var - 1, offset + lastVar)});
        }
        
        for (int i = 1; i < InstanceData::width; i++)
        {
            int var = window * InstanceData::width + i;
            int main = get_obj_k_aux_var(offset + var, offset + lastVar);
            int sub = get_obj_k_aux_var(offset + var + 1, offset + lastVar);
            InstanceData::cc->add_clause({offset + var, sub, -main});
        }

        for (int i = 1; i < InstanceData::width; i++)
        {
            int var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-(offset + var),
                                        -get_obj_k_aux_var(offset + var + 1, offset + lastVar)});
        }
    }
    
    /*
    tổng số window là:
    number of window = làm tròn lên 
    */
    else if (window == ceil((float)(GlobalData::g->n) / InstanceData::width) - 1)
    {
        int firstVar = window * InstanceData::width + 1;

        if ((window + 1) * InstanceData::width > GlobalData::g->n)
        {
            int real_w = GlobalData::g->n % InstanceData::width;
            if (real_w == 0)
                real_w = InstanceData::width;
            
            for (int i = 2; i <= real_w; i++)
            {
                int reverse_var = window * InstanceData::width + i;
                InstanceData::cc->add_clause({-(offset + reverse_var),
                                            get_obj_k_aux_var(offset + firstVar, offset + reverse_var)}); 
            }
            
            for (int i = real_w - 1; i > 0; i--)
            {
                int reverse_var = window * InstanceData::width + real_w - i;
                InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + firstVar, offset + reverse_var),
                                            get_obj_k_aux_var(offset + firstVar, offset + reverse_var + 1)});
            }
            
            for (int i = 0; i < real_w - 1; i++)
            {
                int var = window * InstanceData::width + real_w - i;
                int main = get_obj_k_aux_var(offset + firstVar, offset + var);
                int sub = get_obj_k_aux_var(offset + firstVar, offset + var - 1);
                InstanceData::cc->add_clause({offset + var, sub, -main});
            }

            for (int i = real_w; i > 1; i--)
            {
                int reverse_var = window * InstanceData::width + i;
                InstanceData::cc->add_clause({-(offset + reverse_var), 
                                            -get_obj_k_aux_var(offset + firstVar, offset + reverse_var - 1)});
            }
        }
        
        else
        {
            for (int i = 2; i <= InstanceData::width; i++)
            {
                int reverse_var = window * InstanceData::width + i;
                InstanceData::cc->add_clause({-(offset + reverse_var), 
                                            get_obj_k_aux_var(offset +  firstVar, offset + reverse_var)});
            }

            for (int i = InstanceData::width - 1; i >= 1; i--)
            {
                int reverse_var = window * InstanceData::width + InstanceData::width - i;
                InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + firstVar, offset + reverse_var),
                                            get_obj_k_aux_var(offset + firstVar, offset + reverse_var + 1)});
            }

            for (int i = 0; i < InstanceData::width - 1; i++)
            {
                int var = window * InstanceData::width + InstanceData::width - i;
                int main = get_obj_k_aux_var(offset + firstVar, offset + var);
                int sub = get_obj_k_aux_var(offset + firstVar, offset + var - 1);
                InstanceData::cc->add_clause({offset + var, sub, -main});
            }

            for (int i = InstanceData::width; i > 1; i--)
            {
                int reverse_var = window * InstanceData::width + i;
                InstanceData::cc->add_clause({-(offset + reverse_var), 
                                            -get_obj_k_aux_var(offset + firstVar, offset + reverse_var - 1)});
            }
        }
    }

    else
    {
        int firstVar = window * InstanceData::width + 1;
        for (int i = 2; i <= InstanceData::width; i++)
        {
            int reverse_var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-(offset + reverse_var),
                                          get_obj_k_aux_var(offset + firstVar, offset + reverse_var)});
        }
        
        for (int i = InstanceData::width - 1; i >= 1; i--)
        {
            int reverse_var = window * InstanceData::width + InstanceData::width - i;
            InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + firstVar, offset + reverse_var),
                                          get_obj_k_aux_var(offset + firstVar, offset + reverse_var)});
        }

        for (int i = 0; i < InstanceData::width - 1; i++)
        {
            int var = window * InstanceData::width + InstanceData::width - i;
            int main = get_obj_k_aux_var(offset + firstVar, offset + var);
            int sub = get_obj_k_aux_var(offset + firstVar, offset + var - 1);
            InstanceData::cc->add_clause({offset + var, sub, -main});
        }

        for (int i = InstanceData::width; i > 1; i--)
        {
            int reverse_var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-(offset + reverse_var),
                                          -get_obj_k_aux_var(offset + firstVar, offset + reverse_var - 1)});
        }



        int lastVar = window * InstanceData::width + InstanceData::width;
        for (int i = InstanceData::width - 1; i >= 1; i--)
        {
            int var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-(offset + var),
                                          get_obj_k_aux_var(offset + var, offset + lastVar)});
        }

        for (int i = InstanceData::width; i >= 2; i--)
        {
            int var = window * InstanceData::width + i;
            InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + var, offset + lastVar),
                                          get_obj_k_aux_var(offset + var - 1, offset + lastVar)});
        }

        for (int i = 1; i < InstanceData::width; i++)
        {
            int var = window * InstanceData::width + i;
            int main = get_obj_k_aux_var(offset + var, offset + lastVar);
            int sub = get_obj_k_aux_var(offset + var + 1, offset + lastVar);
            InstanceData::cc->add_clause({offset + var, sub, -main});
        }
    }
}


/**
 * @brief Kết nối hai windows liền kề trong một stair bằng ràng buộc distance.
 *
 * @details
 * Hàm này tạo các CNF clause để kết nối window hiện tại với window tiếp theo.
 * Mục đích là đảm bảo tính nhất quán của các ràng buộc distance giữa các regions
 * liền kề, cứng chắc rằng SAT solver không chọn các kết hợp nhãn vi phạm
 * antibandwidth constraint giữa hai windows.
 *
 * **Ý tưởng kết nối (Gluing):**
 * - Mỗi window được mã hóa độc lập với upper path và lower path
 * - Giữa hai windows liền kề, có vùng overlap (vùng giao nhau)
 * - Phải đảm bảo ràng buộc distance ở vùng overlap được maintain
 *
 * @param window Chỉ số window hiện tại (0-based).
 *               Glue sẽ kết nối window này với window (window + 1).
 *               Ví dụ: window=0 sẽ glue window 0 với window 1.
 *
 * @param stair  Chỉ số stair (0-based), tương ứng với đỉnh của đồ thị.
 *               Dùng để tính offset biến SAT: offset = stair * n
 *               Tất cả các biến trong glue sẽ dùng offset này.
 *
 * @see encode_window()      
 * @see encode_stair()       
 * @see get_obj_k_aux_var() 
 * @see glue_stair()         
 * @see get_circle_variable() 
 *
 * @note Không tạo auxiliary variable mới, chỉ reuse từ encode_window()
 */
void LadderEncoder::glue_window(int window, int stair)
{
    int offset = stair * GlobalData::g->n;
    if ((window + 2) * InstanceData::width > GlobalData::g->n)
    {
        int real_w = GlobalData::g->n % InstanceData::width;
        for (int i =1; i <= real_w; i++)
        {
            int first_reverse_var = (window + 1) * InstanceData::width + 1;
            int last_var = window * InstanceData::width + InstanceData::width;

            int reverse_var = (window + 1) * InstanceData::width + i;
            int var = window * InstanceData::width + i + 1;

            InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + var, offset + last_var),
                                          -get_obj_k_aux_var(offset + first_reverse_var, offset + reverse_var)});
        }
    }

    else
    {
        for (int i = 1; i < InstanceData::width; i++)
        {
            int first_reverse_var = (window + 1) * InstanceData::width + 1;
            int last_var = window * InstanceData::width + InstanceData::width;

            int reverse_var = (window + 1) * InstanceData::width + i;
            int var = window * InstanceData::width + i + 1;

            InstanceData::cc->add_clause({-get_obj_k_aux_var(offset + var, offset + last_var),
                                          -get_obj_k_aux_var(offset + first_reverse_var, offset + reverse_var)});
        }
    }
}

void LadderEncoder::glue_stair(int stair1, int stair2)
{
    if (is_debug_mode)
        std::cout << "Glue stair " << stair1 << " with stair " << stair2 << ".\n";
    int number_step = GlobalData::g->n;
    for (int i = 0; i < number_step; i++)
    {
        int mod = i % InstanceData::width;
        int subset = i / InstanceData::width;
        int stair1_offset = stair1 * GlobalData::g->n;
        int stair2_offset = stair2 * GlobalData::g->n;
        if (mod == 0)
        {
            int firstVar = get_obj_k_aux_var(stair1_offset + (subset * InstanceData::width + 1), stair1_offset + (subset * InstanceData::width + InstanceData::width));
            int secondVar = get_obj_k_aux_var(stair2_offset + (subset * InstanceData::width + 1), stair2_offset + (subset * InstanceData::width + InstanceData::width));
            InstanceData::cc->add_clause({-firstVar, -secondVar});
        }
        else
        {
            int firstVar = get_obj_k_aux_var(stair1_offset + (subset * InstanceData::width + 1 + mod), stair1_offset + (subset * InstanceData::width + InstanceData::width));
            int secondVar = get_obj_k_aux_var(stair1_offset + (subset * InstanceData::width + InstanceData::width + 1), stair1_offset + (subset * InstanceData::width + InstanceData::width + mod));
            int thirdVar = get_obj_k_aux_var(stair2_offset + (subset * InstanceData::width + 1 + mod), stair2_offset + (subset * InstanceData::width + InstanceData::width));
            int forthVar = get_obj_k_aux_var(stair2_offset + (subset * InstanceData::width + InstanceData::width + 1), stair2_offset + (subset * InstanceData::width + InstanceData::width + mod));
            InstanceData::cc->add_clause({-firstVar, -thirdVar});
            InstanceData::cc->add_clause({-firstVar, -forthVar});
            InstanceData::cc->add_clause({-secondVar, -thirdVar});
            InstanceData::cc->add_clause({-secondVar, -forthVar});
        }
    }
}


