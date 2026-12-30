# Project 1 – Đề tài 17. So sánh FIFO và LRU

**Nguyễn Tuấn Dũng · Đại học Bách khoa Hà Nội**

Dự án khảo sát ảnh hưởng của kiểu truy cập, dung lượng cache và tần suất đổi nhóm ưu tiên đến hiệu quả của FIFO và LRU. Chương trình C++17 mô phỏng mỗi ô cache bằng một khóa nguyên. Python tổng hợp số liệu và vẽ biểu đồ.

## Môi trường và cách chạy

Môi trường thí nghiệm gồm Windows, MinGW-w64 GCC 12.1.0 và Python 3. Các biểu đồ sử dụng phông Arial. Chạy các lệnh sau từ thư mục gốc trong PowerShell.

```powershell
g++ --version
python --version
.\run.cmd test
.\demo.cmd
```

`run.cmd test` biên dịch và chạy chuỗi 12 yêu cầu. `demo.cmd` chạy lại bài kiểm thử rồi in một số kết quả Belady và đổi nhóm đã lưu trong `reference/`.

Để chạy lại toàn bộ thí nghiệm, cài các thư viện Python và chạy lệnh sau.

```powershell
python -m pip install -r requirements.txt
.\run.cmd all
```

Thí nghiệm đầy đủ sinh 1,72 tỷ lượt truy cập ở phần cuối. Thư mục `build/` chứa tệp thực thi, dữ liệu và kết quả mới. Các lần chạy lại ghi đè đầu ra của phép thử tương ứng trong thư mục này.

## Các phép thử

| Lệnh | Nội dung | Kết quả |
|---|---|---|
| `.\run.cmd test` | Đối chiếu chuỗi mẫu với cache 3 ô | 12 trạng thái và kết quả kiểm tra trên màn hình |
| `.\run.cmd baseline` | Sinh 9 chuỗi và chạy 72 cấu hình | `build/data/`, `build/results/workload_summary.csv`, `layer1_results.csv` |
| `.\run.cmd benchmark` | Đo 168 cấu hình, mỗi cấu hình lặp 5 lần. Tự chạy baseline nếu cần | `build/results/results.csv`, `summary.csv`, `belady.csv` và 3 biểu đồ |
| `.\run.cmd shift` | Đổi nhóm một lần sau 500.000 yêu cầu | `build/shift/windows.csv`, `summary.csv`, biểu đồ cache 100 và 500 ô |
| `.\run.cmd cycles` | Đổi nhóm theo chu kỳ, thay dung lượng, xác suất và số khóa chung | `build/cycles/runs.csv`, `events.csv`, `summary.csv`, `paired.csv` và 4 biểu đồ |

## Cấu trúc mã nguồn

- `include/` chứa giao diện `ICachePolicy`, bộ đếm `CacheStats`, FIFO dùng hàng đợi liên kết đơn, LRU dùng danh sách liên kết đôi và bộ sinh dữ liệu.
- `src/ground_truth.cpp` in trạng thái từng bước. Các lệnh `assert` kiểm tra số đếm và trạng thái cuối.
- `src/baseline.cpp` kiểm tra phân bố đầu vào và chạy mô phỏng cơ sở.
- `src/benchmark.cpp` đo thời gian bằng `steady_clock` và kiểm tra nghịch lý Belady.
- `src/shift.cpp` và `src/experiment.cpp` thực hiện hai thí nghiệm đổi nhóm. Bản mở rộng dùng mảng theo miền khóa và đối chiếu với hai lớp cache ban đầu.
- `analysis/` chứa ba chương trình kiểm tra CSV, tính chỉ số và vẽ biểu đồ.
- `archive/early/` lưu phiên bản bộ sinh và chương trình cơ sở đầu tiên. Bản này dùng cùng các lớp cache trong `include/`.
- `reference/` lưu các bảng tổng hợp, vết Belady và biểu đồ của lần chạy dùng trong báo cáo.

## Kết quả thực nghiệm

Với cache rỗng, mỗi yêu cầu là một hit hoặc một miss. Tỷ lệ trúng bằng số hit chia cho tổng số yêu cầu, nhân 100%. Số lần thay thế bằng `max(0, misses - capacity)` trên toàn lượt.

| Điều kiện | FIFO | LRU |
|---|---:|---:|
| Chuỗi mẫu, cache 3 ô | 3 hit, 9 miss | 2 hit, 10 miss |
| Cùng chuỗi, cache 4 ô | 10 miss | 8 miss |
| Một triệu yêu cầu 80/20, cache 500 ô, seed 42 | 59,7229% hit | 68,4734% hit |
| Trung vị 5 lần đo trên chuỗi 80/20 đó | 88,33 ms | 98,41 ms |
| Đổi nhóm mỗi 1.000 yêu cầu, cache 500 ô, trung bình 10 seed | 49,93% hit | 50,21% hit |
| Tỷ lệ đạt ngưỡng phục hồi trong cùng thí nghiệm | 94,92% | 42,93% |

Thời gian benchmark chỉ đo vòng lặp truy cập cache trong RAM. Kết quả thời gian thay đổi theo máy và tải hệ thống. Chuỗi ngẫu nhiên có thể khác giữa các thư viện chuẩn C++ dù dùng cùng seed.

Trong thí nghiệm đổi nhóm nhiều lần, `period=0` nghĩa là nhóm cố định. Với `period=1000`, mỗi thuật toán có 999 lần đổi trên một triệu yêu cầu. Một lần đổi được tính là phục hồi nếu có ba cửa sổ 100 yêu cầu liên tiếp đạt ít nhất 95% số hit của cửa sổ đối chứng cùng vị trí, cùng thuật toán và seed. Tỷ lệ phục hồi tính trên số lần đổi.

## Kiểm thử với tham số tùy chọn

`quick.cmd` nhận lần lượt số ô cache, số yêu cầu và kiểu truy cập. Hai thuật toán dùng cùng chuỗi, bắt đầu với cache rỗng.

```powershell
.\quick.cmd 3 6 sample
.\quick.cmd 500 10000 locality
.\quick.cmd 100 10000 locality
.\quick.cmd 100 100000 locality
```

Dung lượng từ 1 đến 2.000 ô. Kiểu `sample` lấy từ 1 đến 12 yêu cầu đầu trong chuỗi mẫu. Các kiểu `locality`, `uniform` và `sequential` nhận từ 1 đến 1.000.000 yêu cầu. Hai kiểu ngẫu nhiên dùng seed 42.

[Báo cáo tổng kết](docs/Project_1_Tong_ket_7_tuan.docx) trình bày kết quả kiểm thử tùy chọn ở Bảng 18.
