#include <cstddef>
#include <iostream>

#include "bai_tap.h"


/*
CB_INDEX_MASK: bit masked để tính chỉ số xoay vòng, không cần phép chia modulo.
Nếu N là lũy thừa của 2 thì (x%N) tương đương với x & ( N - 1)
Nếu N không phải lũy thừa của 2 thì tính bằng phép chia modulo
*/
constexpr int CB_INDEX_MASK = CB_CAPACITY - 1;
constexpr bool CB_IS_POWER_OF_2 = ((CB_CAPACITY & CB_INDEX_MASK) == 0);

/*
@brief xoay vòng một chỉ số về trong khoảng [0, CB_CAPACITY)
@param[in] raw_index: chỉ số cần xoay vòng
@pre raw_index >= 0 
@return chỉ số sau khi xoay vòng
*/
static inline int wrap_index(int raw_index) {
    if constexpr (CB_IS_POWER_OF_2) {
        return (raw_index & CB_INDEX_MASK);
    }
    else {
        return (raw_index % CB_CAPACITY);
    }
}
/* =========================================================================
 * BÀI 1: BỘ ĐỆM VÒNG DÙNG MẢNG VÀ 2 CHỈ SỐ (ARRAY & 2 INDICES)
 * ========================================================================= */

/*
điều kiện: head >= 0, tail < CB_CAPACITY
rỗng khi head == tail; đầy khi ô kế tiếp của head == tail
-> bỏ trống 1 ô, chứa tối đa CB_CAPACITY -1 phần tử để kiểm tra đầy
*/

/*
@brief trả về chỉ số kế tiếp của index sau khi xoay vòng
@param[in] index chỉ số hiện tại 
@pre 0 <= index < CB_CAPACITY
@return chỉ số ô kế tiếp 
*/
static inline int index_next(int index){
    return wrap_index(index + 1);
}

void cb_index_init(IndexCircularBuffer& cb) {
    cb.head = 0;
    cb.tail = 0;
}

bool cb_index_is_empty(const IndexCircularBuffer& cb) {
    return (cb.head == cb.tail);
}

bool cb_index_is_full(const IndexCircularBuffer& cb) {
    const int next_head = index_next(cb.head);
    return (next_head == cb.tail);
}

/*
Trả về số phần tử trong khoảng [0, CB_CAPACITY-1]
Cộng CB_CAPACITY trước khi xoay vòng để toán hạng luôn >=0 khi head đã xoay vòng trước tail
*/
int cb_index_size(const IndexCircularBuffer& cb) {
    const int shifted_diff = (cb.head - cb.tail) + CB_CAPACITY;
    return wrap_index(shifted_diff);
}

// trả về false và giữ nguyên trạng thái nếu bộ đệm đầy
bool cb_index_write(IndexCircularBuffer& cb, int value) {
    if (cb_index_is_full(cb)) {
        return false;
    }

    cb.data[cb.head] = value;
    cb.head = index_next(cb.head);
    return true;
}

// trả về false, giữ nguyên out_value và trạng thái nếu bộ đệm rỗng
bool cb_index_read(IndexCircularBuffer& cb, int& out_value) {
    if (cb_index_is_empty(cb)){
        return false;
    }

    out_value = cb.data[cb.tail];
    cb.tail = index_next(cb.tail);
    return true;
}

/* =========================================================================
 * BÀI 2: BỘ ĐỆM VÒNG DÙNG MẢNG VÀ 2 CON TRỎ (ARRAY & 2 POINTERS)
 * ========================================================================= */

/*
Điều kiện: head, tail thuộc [cb.data, cb.data + CB_CAPACITY)
cb.data + CB_CAPACITY chỉ dùng để so sánh mốc xoay vòng, không giải tham chiếu
*/

/*
@brief trả về con trỏ ô kế tiếp của ptr, xoay vòng về start khi chạm mốc end = start+CB_CAPACITY.
Mẫu theo Element để dùng được cho cả cb const và cb không const (Element = const int/int)
@param[in] ptr con trỏ ô hiện tại
@param[in] start con trỏ phần tử nhớ đầu mảng
@pre ptr thuộc [start, end)
@return con trỏ ô kế tiếp, thuộc [start, end)
*/
template <typename Element>
static inline Element* ring_next(Element* ptr, Element* start) {
    Element* const end = start + CB_CAPACITY;
    Element* const next = ptr + 1;
    return (next == end) ? start : next;
}

void cb_ptr_init(PointerCircularBuffer& cb) {
    cb.head = cb.data;
    cb.tail = cb.data;
}

bool cb_ptr_is_empty(const PointerCircularBuffer& cb) {
    return (cb.head == cb.tail);
}

bool cb_ptr_is_full(const PointerCircularBuffer& cb) {
    const int* const next_head = ring_next<const int>(cb.head, cb.data);
    return (next_head == cb.tail);
}

/*
Trả về số phần tử trong khoảng [0, CB_CAPACITY - 1]
hiệu hai con trỏ <0 khi head đã xoay vòng trước tail -> cộng CB_CAPACITY để ra số phần tử thật
*/
int cb_ptr_size(const PointerCircularBuffer& cb) {
    const std::ptrdiff_t head_minus_tail = cb.head - cb.tail;
    return static_cast<int>((head_minus_tail < 0) ? (head_minus_tail + CB_CAPACITY) : head_minus_tail);
}

// trả về falce và giữ nguyên trạng thái nếu bộ đệm đầy
bool cb_ptr_write(PointerCircularBuffer& cb, int value) {
    if (cb_ptr_is_full(cb)) {
        return false;
    }

    *cb.head = value;
    cb.head = ring_next<int>(cb.head, cb.data);
    return true;
}

// trả về false, giữ nguyên out_value và trạng thái nếu bộ đệm rỗng
bool cb_ptr_read(PointerCircularBuffer& cb, int& out_value) {
    if (cb_ptr_is_empty(cb)) {
        return false;
    }

    out_value = *cb.tail;
    cb.tail = ring_next<int>(cb.tail, cb.data);
    return true;
}

/* =========================================================================
 * KHUNG MÔ PHỎNG KỊCH BẢN GHI - ĐỌC (WRITER - READER SCENARIO)
 *
 * Sinh viên biên dịch và chạy trực tiếp tệp bai_tap.cpp này để kiểm thử:
 *   c++ -std=c++20 -Wall -Wextra -Wpedantic bai_tap.cpp -o bai_tap
 *   ./bai_tap
 *
 * Khi nộp bài: Giữ nguyên hàm main() bên dưới; nén riêng bai_tap.cpp ở thư mục
 * gốc của assignment3_{student_id}.zip, thay {student_id} bằng mã số sinh viên.
 * Ví dụ: assignment3_20241234.zip (không ghi dấu ngoặc nhọn trong tên tệp).
 * ========================================================================= */

static void print_index_buffer_state(const IndexCircularBuffer& cb, const char* step_title) {
    std::cout << "  [" << step_title << "] "
              << "head=" << cb.head
              << ", tail=" << cb.tail
              << ", size=" << cb_index_size(cb)
              << ", empty=" << (cb_index_is_empty(cb) ? "true" : "false")
              << ", full=" << (cb_index_is_full(cb) ? "true" : "false")
              << "\n";
}

static void print_ptr_buffer_state(const PointerCircularBuffer& cb, const char* step_title) {
    long head_offset = (cb.head != nullptr) ? (cb.head - cb.data) : -1;
    long tail_offset = (cb.tail != nullptr) ? (cb.tail - cb.data) : -1;
    std::cout << "  [" << step_title << "] "
              << "head=&data[" << head_offset << "]"
              << ", tail=&data[" << tail_offset << "]"
              << ", size=" << cb_ptr_size(cb)
              << ", empty=" << (cb_ptr_is_empty(cb) ? "true" : "false")
              << ", full=" << (cb_ptr_is_full(cb) ? "true" : "false")
              << "\n";
}

static void run_writer_reader_scenario_index() {
    std::cout << "=================================================================\n";
    std::cout << "MO PHONG WRITER - READER: BAI 1 (ARRAY & 2 INDICES)\n";
    std::cout << "=================================================================\n";

    IndexCircularBuffer cb;
    cb_index_init(cb);
    print_index_buffer_state(cb, "Khoi tao");

    // Pha 1: Writer đẩy đợt 1 gồm 5 mẫu dữ liệu cảm biến {10, 20, 30, 40, 50}
    std::cout << "\n-> Pha 1 (Writer): Ghi 5 mau {10, 20, 30, 40, 50}\n";
    int batch1[5] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        bool ok = cb_index_write(cb, batch1[i]);
        std::cout << "   Writer ghi " << batch1[i] << " -> " << (ok ? "THANH CONG" : "THAT BAI (DAY)") << "\n";
    }
    print_index_buffer_state(cb, "Sau Pha 1");

    // Pha 2: Reader xử lý 3 mẫu đầu tiên (kỳ vọng: 10, 20, 30)
    std::cout << "\n-> Pha 2 (Reader): Doc ra 3 mau\n";
    for (int i = 0; i < 3; ++i) {
        int val = -1;
        bool ok = cb_index_read(cb, val);
        if (ok) {
            std::cout << "   Reader doc duoc: " << val << "\n";
        } else {
            std::cout << "   Reader doc THAT BAI (RONG)\n";
        }
    }
    print_index_buffer_state(cb, "Sau Pha 2");

    // Pha 3: Writer đẩy đợt 2 gồm 6 mẫu {60, 70, 80, 90, 100, 110}
    // Lúc này bộ đệm đang có 2 mẫu (40, 50), chỉ còn 5 chỗ trống (sức chứa tối đa là 7).
    // Chỉ số head sẽ đi qua cuối mảng và xoay vòng (wrap-around) về đầu mảng.
    // Mẫu cuối cùng (110) sẽ bị từ chối vì bộ đệm đầy!
    std::cout << "\n-> Pha 3 (Writer): Ghi tiep 6 mau {60, 70, 80, 90, 100, 110} (kiem tra xoay vong & tran)\n";
    int batch2[6] = {60, 70, 80, 90, 100, 110};
    for (int i = 0; i < 6; ++i) {
        bool ok = cb_index_write(cb, batch2[i]);
        std::cout << "   Writer ghi " << batch2[i] << " -> " << (ok ? "THANH CONG" : "TU CHOI (BO DEM DAY)") << "\n";
    }
    print_index_buffer_state(cb, "Sau Pha 3");

    // Pha 4: Reader đọc cạn toàn bộ dữ liệu trong bộ đệm (8 lần gọi read, lần thứ 8 phải báo rỗng)
    std::cout << "\n-> Pha 4 (Reader): Doc can toan bo du lieu (8 lan goi read)\n";
    for (int i = 0; i < 8; ++i) {
        int val = -1;
        bool ok = cb_index_read(cb, val);
        if (ok) {
            std::cout << "   Reader doc duoc: " << val << "\n";
        } else {
            std::cout << "   Reader doc lan " << (i + 1) << " -> TU CHOI (BO DEM RONG)\n";
        }
    }
    print_index_buffer_state(cb, "Sau Pha 4");
}

static void run_writer_reader_scenario_pointer() {
    std::cout << "\n=================================================================\n";
    std::cout << "MO PHONG WRITER - READER: BAI 2 (ARRAY & 2 POINTERS)\n";
    std::cout << "=================================================================\n";

    PointerCircularBuffer cb;
    cb_ptr_init(cb);
    print_ptr_buffer_state(cb, "Khoi tao");

    // Pha 1: Writer đẩy 5 mẫu {10, 20, 30, 40, 50}
    std::cout << "\n-> Pha 1 (Writer): Ghi 5 mau {10, 20, 30, 40, 50}\n";
    int batch1[5] = {10, 20, 30, 40, 50};
    for (int i = 0; i < 5; ++i) {
        bool ok = cb_ptr_write(cb, batch1[i]);
        std::cout << "   Writer ghi " << batch1[i] << " -> " << (ok ? "THANH CONG" : "THAT BAI (DAY)") << "\n";
    }
    print_ptr_buffer_state(cb, "Sau Pha 1");

    // Pha 2: Reader đọc 3 mẫu
    std::cout << "\n-> Pha 2 (Reader): Doc ra 3 mau\n";
    for (int i = 0; i < 3; ++i) {
        int val = -1;
        bool ok = cb_ptr_read(cb, val);
        if (ok) {
            std::cout << "   Reader doc duoc: " << val << "\n";
        } else {
            std::cout << "   Reader doc THAT BAI (RONG)\n";
        }
    }
    print_ptr_buffer_state(cb, "Sau Pha 2");

    // Pha 3: Writer ghi tiếp 6 mẫu (con trỏ head xoay vòng qua cuối mảng)
    std::cout << "\n-> Pha 3 (Writer): Ghi tiep 6 mau {60, 70, 80, 90, 100, 110}\n";
    int batch2[6] = {60, 70, 80, 90, 100, 110};
    for (int i = 0; i < 6; ++i) {
        bool ok = cb_ptr_write(cb, batch2[i]);
        std::cout << "   Writer ghi " << batch2[i] << " -> " << (ok ? "THANH CONG" : "TU CHOI (BO DEM DAY)") << "\n";
    }
    print_ptr_buffer_state(cb, "Sau Pha 3");

    // Pha 4: Reader đọc cạn
    std::cout << "\n-> Pha 4 (Reader): Doc can toan bo du lieu (8 lan goi read)\n";
    for (int i = 0; i < 8; ++i) {
        int val = -1;
        bool ok = cb_ptr_read(cb, val);
        if (ok) {
            std::cout << "   Reader doc duoc: " << val << "\n";
        } else {
            std::cout << "   Reader doc lan " << (i + 1) << " -> TU CHOI (BO DEM RONG)\n";
        }
    }
    print_ptr_buffer_state(cb, "Sau Pha 4");
}

/*
TESTPLAN: Như trong DE_BAI.md
Gọi hàm write/read (có side effects) nằm trên câu lệnh riêng và kết quả lưu vào biến const bool
biểu thức logic && / || / ! chỉ ghép các giá trị đã tính sẵn hoặc gọi hàm truy vấn không đổi trạng thái
Mỗi expect kiểm tra đúng một điều kiện -> [FAIL] chỉ thẳng vào điều kiện sai
*/

// Interface đóng gói các con trỏ hàm thao tác với bộ đệm
// mục đích: Viết kịch bản test 1 lần, tái sử dụng được cho bài 1,2
template <typename Buffer>
struct BufferOps{
    using InitFn = void (*)(Buffer&);
    using CheckFn = bool (*)(const Buffer&);
    using SizeFn = int(*) (const Buffer&);
    using WriteFn = bool (*)(Buffer&, int);
    using ReadFn = bool (*)(Buffer&, int&);
    using OffsetFn = int(*)(const Buffer&);

    InitFn init;
    CheckFn is_empty;
    CheckFn is_full;
    SizeFn size;
    WriteFn write;
    ReadFn read;
    OffsetFn head_offset;   // vị trí ô head tính từ data[0]
    OffsetFn tail_offset;   // vị trí ô tail tính từ data[0]
};

// kết quả thống kê các testcases
struct TestReport{
    int passed;
    int failed;
};

// số phần tử đối đa bộ đệm chứa được (bỏ 1 ô trống)
constexpr int CB_MAX_ITEMS = CB_CAPACITY - 1;

/*
Để nhận diện trạng thái bộ nhớ:
- OUT_VALUE_SENTINEL: Biến chờ. Giữ nguyên nếu đọc thất bại (chống lỗi hàm read ghi giá trị rác)
- SINGLE_TEST_VALUE: Dữ liệu mốc độc lập để test luồng đọc/ghi 1 phần tử
- OVERFLOW_TEST_VALUE: Giá trị bị từ chối khi cố nhét vào mảng đã đầy
*/
constexpr int OUT_VALUE_SENTINEL = -1;
constexpr int SINGLE_TEST_VALUE = 50;
constexpr int OVERFLOW_TEST_VALUE = 99;

// dãy có đủ số âm, 0, dương và không chứa OUT_VALUE_SENTINEL. Sử dụng cho testcase 4 trong debai.md
constexpr std::size_t FIFO_SAMPLE_COUNT = 5;
static constexpr int FIFO_SAMPLES[FIFO_SAMPLE_COUNT] = {6, -29, 14, 0, -72};

/*
Testcase 7, 8: ghi 5 số, đọc 4 số và ghi tiếp 5 số
5+5 > 8 nên head đi qua ô cuối của mảng, (5-4) + 5 = 6 <= 7 nên không tràn
*/
constexpr int WRAP_FIRST_WRITE = 5;
constexpr int WRAP_READ = 4;
constexpr int WRAP_SECOND_WRITE = 5;

// Testcase 9: tail ở giữa mảng
constexpr int MIDDLE_TAIL_INDEX = CB_CAPACITY / 2;

/*
Testcase 10: ghi từng đợt 3 phần tử, đọc 2 phần tử
Mỗi vòng, tail tiến  STRESS_READ_BATCH ô (Mảng ko rỗng vì mỗi vòng ghi 3 phần tử > 2)
để tial quay đủ STRESS_MIN_LAPS vòng mảng cần (STRESS_MIN_LAPS * CB_CAPACITY) / STRESS_READ_BATCH vòng
*/
constexpr int STRESS_WRITE_BATCH = 3;
constexpr int STRESS_READ_BATCH = 2;
constexpr int STRESS_MIN_LAPS = 10;
constexpr int STRESS_ROUNDS = (STRESS_MIN_LAPS * CB_CAPACITY) / STRESS_READ_BATCH;

// giá trị của first_failed_round khi không vòng nào lỗi
constexpr int NO_FAILED_ROUND = -1;

// đếm số testcase pass/fail
static void expect(TestReport& report, bool condition, const char* title) {
    if (condition) {
        ++report.passed;
    }
    else {
        ++report.failed;
        std::cout << "FAIL " << title << "\n";
    }
}

// kiểm tra giá trị thực tế sinh ra = giá trị lý thuyết. In chi tiết nếu sai
static void expect_equal(TestReport& report, int actual, int expected, const char* title) {
    const bool equal = (actual == expected);
    expect(report, equal, title);
    if (!equal) {
        std::cout << "gia tri thuc te = " << actual << "gia tri ky vong = "  << expected << "\n";
    }
}

// đẩy tự động dãy số liên tiếp vào bộ đệm 
template <typename Buffer>
static bool write_sequence(const BufferOps<Buffer>& ops, Buffer& cb, int first_value, int count) {
    bool all_written = true;
    for (int step = 0; step < count; ++step) {
        const bool write_ok = ops.write(cb, first_value + step);
        all_written = all_written && write_ok;
    }
    return all_written;
}

// Kiểm tra giá trị đọc ra đúng thứ tự first_value, first_value +1;...
// bằng cách kiểm tra xem giá trị đọc có đúng thứ tự tăng dần không
template <typename Buffer>
static bool read_sequence(const BufferOps<Buffer>& ops, Buffer& cb, int first_value, int count) {
    bool all_match = true;
    for (int step = 0; step < count; ++step) {
        int value = OUT_VALUE_SENTINEL;
        const bool read_ok = ops.read(cb, value);
        all_match = all_match && read_ok && (value == (first_value + step));
    }
    return all_match;
}

// testcase 1: khởi tạo xong bộ đệm báo is_empty() == true, is_full() == false, size() == 0.
template <typename Buffer>
static void check_initial_state(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    expect(report, ops.is_empty(cb), "1. khoi tao: is_empty");
    expect(report, !ops.is_full(cb), "1. khoi tao: khong day");
    expect_equal(report, ops.size(cb), 0, "1. khoi tao: size");
}
 
// testcase 2: đọc khi bộ đệm rỗng -> ko cho phép đọc. biến truyền vào giữ nguyên giá trị, head/tail không di chuyển
template <typename Buffer>
static void check_underflow(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    int out_value = OUT_VALUE_SENTINEL;
    const bool read_ok = ops.read(cb, out_value);
    expect(report, !read_ok, "2. doc khi rong: tra ve false");
    expect_equal(report, out_value, OUT_VALUE_SENTINEL, "2. doc khi rong: out_value khong doi");
    expect_equal(report, ops.head_offset(cb), 0, "2. doc khi rong: head khong doi");
    expect_equal(report, ops.tail_offset(cb), 0, "2. doc khi rong: tail khong doi");
}

// Testcase 3: ghi đọc 1 phần tử 
template <typename Buffer>
static void check_single_element(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    const bool write_ok = ops.write(cb, SINGLE_TEST_VALUE);
    int value = OUT_VALUE_SENTINEL;
    const bool read_ok = ops.read(cb, value);
    expect(report, write_ok, "3. ghi 1 phan tu: thanh cong");
    expect(report, read_ok, "3. doc 1 phan tu: thanh cong");
    expect_equal(report, value, SINGLE_TEST_VALUE, "3. gia tri doc ra");
    expect(report, ops.is_empty(cb), "3. ve rong sau khi doc");
    expect_equal(report, ops.head_offset(cb), 1, "3. head o o 1");
    expect_equal(report, ops.tail_offset(cb), 1, "3. tail o o 1");
}
 
// testcase 4: ghi một dãy số bất kỳ (gồm cả số dương, số âm và số 0) rồi đọc ra tuần tự, kết quả phải đúng thứ tự đã ghi.
template <typename Buffer>
static void check_fifo_order(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    for (std::size_t i = 0; i < FIFO_SAMPLE_COUNT; ++i) {
        const bool write_ok = ops.write(cb, FIFO_SAMPLES[i]);
        expect(report, write_ok, "4. FIFO: ghi thanh cong");
    }
    for (std::size_t i = 0; i < FIFO_SAMPLE_COUNT; ++i) {
        int value = OUT_VALUE_SENTINEL;
        const bool read_ok = ops.read(cb, value);
        expect(report, read_ok, "4. FIFO: doc thanh cong");
        expect_equal(report, value, FIFO_SAMPLES[i], "4. FIFO: dung thu tu");
    }
    expect(report, ops.is_empty(cb), "4. FIFO: ve rong");
}

// testcase 5 và 6: ghi đủ CB_CAPACITY - 1 phần tử và tiếp tục ghi khi bộ đệm đã đầy
template <typename Buffer>
static void check_full_and_overflow(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    const bool filled = write_sequence(ops, cb, 1, CB_MAX_ITEMS);
    expect(report, filled, "5. ghi du CB_MAX_ITEMS phan tu deu thanh cong");
    expect(report, ops.is_full(cb), "5. is_full sau khi ghi du");
    expect_equal(report, ops.size(cb), CB_MAX_ITEMS, "5. size khi day");
 
    const bool extra_write_ok = ops.write(cb, OVERFLOW_TEST_VALUE);
    expect(report, !extra_write_ok, "6. ghi khi day: bi tu choi");
    expect_equal(report, ops.size(cb), CB_MAX_ITEMS, "6. ghi khi day: size khong doi");
 
    const bool data_intact = read_sequence(ops, cb, 1, CB_MAX_ITEMS);
    expect(report, data_intact, "6. ghi khi day: du lieu cu con nguyen");
}

// Tetscase 7 và 8: Xoay vòng qua ranh giới cuối mảng và tính số phần tử trong mảng khi head nằm trước tail
template <typename Buffer>
static void check_wrap_around(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    const bool first_written = write_sequence(ops, cb, 1, WRAP_FIRST_WRITE);
    const bool first_read = read_sequence(ops, cb, 1, WRAP_READ);
    const bool second_written = write_sequence(ops, cb, WRAP_FIRST_WRITE + 1, WRAP_SECOND_WRITE);
    expect(report, first_written && first_read && second_written, "7. ghi 5, doc 4, ghi tiep 5 deu thanh cong");
 
    const int expected_head = (WRAP_FIRST_WRITE + WRAP_SECOND_WRITE) % CB_CAPACITY;
    expect_equal(report, ops.head_offset(cb), expected_head, "7. head xoay vong qua cuoi mang");
 
    const int expected_size = (WRAP_FIRST_WRITE - WRAP_READ) + WRAP_SECOND_WRITE;
    expect(report, ops.head_offset(cb) < ops.tail_offset(cb), "8. head nam truoc tail");
    expect_equal(report, ops.size(cb), expected_size, "8. size khi head truoc tail");
 
    const bool drained = read_sequence(ops, cb, WRAP_READ + 1, expected_size);
    expect(report, drained, "7b. doc het du lieu dung thu tu");
    expect(report, ops.is_empty(cb), "7b. ve rong sau khi doc het");
}

// tetscase 9:  Đầy và rỗng tại vị trí bất kỳ giữa mảng
template <typename Buffer>
static void check_full_and_empty_in_middle(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    const bool pre_written = write_sequence(ops, cb, 1, MIDDLE_TAIL_INDEX);
    const bool pre_read = read_sequence(ops, cb, 1, MIDDLE_TAIL_INDEX);
    const bool filled = write_sequence(ops, cb, 1, CB_MAX_ITEMS);
    expect(report, pre_written && pre_read && filled, "9a. dua tail ra giua mang roi ghi day");
    expect(report, ops.is_full(cb), "9a. is_full khi tail o giua mang");
    expect_equal(report, ops.tail_offset(cb), MIDDLE_TAIL_INDEX, "9a. tail o giua mang");
 
    const int expected_head = (MIDDLE_TAIL_INDEX + CB_MAX_ITEMS) % CB_CAPACITY;
    expect_equal(report, ops.head_offset(cb), expected_head, "9a. head bam sat sau tail");
 
    const bool drained = read_sequence(ops, cb, 1, CB_MAX_ITEMS);
    expect(report, drained, "9b. doc het du lieu dung thu tu");
    expect(report, ops.is_empty(cb), "9b. is_empty khi tail dua kip head");
    expect_equal(report, ops.tail_offset(cb), ops.head_offset(cb), "9b. tail trung head");
}

/*
Testcase 10: Chu kỳ ghi – đọc liên tục nhiều vòng 
Mô hình tham chiếu là hai bộ đếm tăng dần: next_to_write và next_to_read.
Chỉ ghi lại vòng lỗi đầu tiên
*/
template <typename Buffer>
static void check_multi_cycle(const BufferOps<Buffer>& ops, TestReport& report) {
    Buffer cb{};
    ops.init(cb);
 
    int next_to_write = 0;
    int next_to_read = 0;
    int first_failed_round = NO_FAILED_ROUND;

    for (int round_index = 0; round_index < STRESS_ROUNDS; ++round_index) {
        bool round_ok = true;
 
        for (int i = 0; i < STRESS_WRITE_BATCH; ++i) {
            const bool write_ok = ops.write(cb, next_to_write);
            if (write_ok) {
                ++next_to_write;
            }
        }
        for (int i = 0; i < STRESS_READ_BATCH; ++i) {
            int value = OUT_VALUE_SENTINEL;
            const bool read_ok = ops.read(cb, value);
            if (read_ok) {
                round_ok = round_ok && (value == next_to_read);
                ++next_to_read;
            }
        }
        
        const int head_index = ops.head_offset(cb);
        const int tail_index = ops.tail_offset(cb);
        const bool indices_in_range = (head_index >= 0) && (head_index < CB_CAPACITY)
                                      && (tail_index >= 0) && (tail_index < CB_CAPACITY);
        const bool size_matches = (ops.size(cb) == (next_to_write - next_to_read));
        round_ok = round_ok && indices_in_range && size_matches;
 
        if (!round_ok && (first_failed_round == NO_FAILED_ROUND)) {
            first_failed_round = round_index;
        }
    }
    expect_equal(report, first_failed_round, NO_FAILED_ROUND, "10. nhieu chu ky ghi - doc: vong loi dau tien");
}
 
// tổng hợp chạy lần lượt 10 testcased
template <typename Buffer>
static void run_edge_cases(const BufferOps<Buffer>& ops, const char* title) {
    TestReport report = {.passed = 0, .failed = 0};
 
    check_initial_state(ops, report);
    check_underflow(ops, report);
    check_single_element(ops, report);
    check_fifo_order(ops, report);
    check_full_and_overflow(ops, report);
    check_wrap_around(ops, report);
    check_full_and_empty_in_middle(ops, report);
    check_multi_cycle(ops, report);
 
    std::cout << " [" << title << "] dat " << report.passed << "/" << (report.passed + report.failed)
              << " kiem tra\n";
}


static void student_custom_tests() {
    const BufferOps<IndexCircularBuffer> index_ops = {
        .init = cb_index_init, 
        .is_empty = cb_index_is_empty,
        .is_full = cb_index_is_full,
        .size = cb_index_size,
        .write = cb_index_write,
        .read = cb_index_read,
        .head_offset = [](const IndexCircularBuffer& cb) { return cb.head; },
        .tail_offset = [](const IndexCircularBuffer& cb) { return cb.tail; },
    };
    const BufferOps<PointerCircularBuffer> ptr_ops = {
        .init = cb_ptr_init,
        .is_empty = cb_ptr_is_empty,
        .is_full = cb_ptr_is_full,
        .size = cb_ptr_size,
        .write = cb_ptr_write,
        .read = cb_ptr_read,
        // ép hiệu hai con trỏ về int để cùng kiểu với chỉ số bài 1
        .head_offset = [](const PointerCircularBuffer& cb) { return static_cast<int>(cb.head - cb.data); },
        .tail_offset = [](const PointerCircularBuffer& cb) { return static_cast<int>(cb.tail - cb.data); },
    };

    std::cout << " Testing\n";
    run_edge_cases(index_ops, "Bai 1");
    run_edge_cases(ptr_ops, "Bai 2");
}

int main() {
    run_writer_reader_scenario_index();
    run_writer_reader_scenario_pointer();
    student_custom_tests();
    return 0;
}
