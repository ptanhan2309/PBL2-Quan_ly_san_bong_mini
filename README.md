# Quản lý sân bóng mini (PBL2)

Ứng dụng desktop C++17 dùng Dear ImGui, GLFW và OpenGL 3. Đồ án áp dụng lập trình hướng đối tượng và cấu trúc dữ liệu tự cài đặt vào quản lý cơ sở sân bóng, đặt ca và xử lý trùng lịch. Ứng dụng lưu dữ liệu cục bộ trong các tệp văn bản.

## Chức năng

| Người dùng | Chức năng |
| --- | --- |
| Chủ sân | Đăng ký và đăng nhập, cấu hình cơ sở, quản lý sân 5/7/11 người, giờ hoạt động và bảng giá. Xem lịch sân, xác nhận hoàn thành ca, theo dõi doanh thu, khách hàng và đánh giá. Duyệt hoặc từ chối yêu cầu tổ chức giải. |
| Người thuê | Đăng ký, đăng nhập, sửa hồ sơ và đổi mật khẩu. Chọn cơ sở, sân, ngày và một hoặc nhiều ca liên tiếp. Xem gợi ý khi ca kín, xem lịch sử và hủy đơn theo quy tắc. Gửi yêu cầu tổ chức giải, gửi hoặc sửa đánh giá sau khi đã hoàn tất ca thuê tại sân. |

## Build, chạy và kiểm thử

Mở terminal tại thư mục gốc của repo. Ứng dụng và các test dùng đường dẫn tương đối `data/` tính từ thư mục làm việc. Hãy sao lưu `data/` ra ngoài repo trước khi chạy test và khôi phục sau khi chạy xong nếu muốn giữ nguyên dữ liệu. Một số test tích hợp ghi trực tiếp vào thư mục này.

### Windows với MinGW

Cần `g++` hỗ trợ C++17 và `mingw32-make` trong `PATH`. Makefile dùng thư viện GLFW đi kèm repo và liên kết OpenGL của Windows.

```powershell
mingw32-make clean
mingw32-make gui
.\build\QuanLySanBong_GUI.exe
mingw32-make test
```

### Linux với GNU Make

Cần GNU Make, `g++` hỗ trợ C++17, các gói phát triển GLFW và OpenGL, cùng phiên đồ họa để mở GUI. Trên Debian/Ubuntu, các gói tương ứng thường là `build-essential`, `libglfw3-dev` và `libgl-dev`.

```sh
make clean
make gui
./build/QuanLySanBong_GUI
make test
```

`make test` chạy các nhóm cấu trúc dữ liệu cơ bản, AVL, kiểm tra chỉ mục và quy tắc lịch, booking, hồ sơ và chỉ mục khách, gợi ý, domain, Facade, lưu trữ, ảnh sân, giải đấu, và các nhóm kiểm tra validation cùng cách truyền phụ thuộc. Có thể chạy riêng ba nhóm kiểm tra AVL và lịch bằng lệnh dưới đây.

```sh
make test-avl-tree test-schedule-index test-schedule-regression
```

Trên Windows, dùng `mingw32-make` với cùng tên target. Target `clean` dọn object, `.exe` và response file trong `build/`. Binary Linux không có đuôi nên nằm ngoài các mẫu mà target này xóa.

### Kiểm tra thủ công trên giao diện

1. Đăng nhập bằng tài khoản mẫu của từng vai trò. Thử điều hướng bằng bàn phím, mục hiện/ẩn mật khẩu và thông báo nhập sai.
2. Với tài khoản chủ sân, xem lịch, cấu hình giá và mở form quản lý sân. Với tài khoản người thuê, thử ca đã kín để mở popup gợi ý, chọn ca trống, xác nhận và kiểm tra Lịch đặt. Thử tiếp thao tác hủy hoặc gửi đánh giá đối với ca đã hoàn tất.
3. Mở lại ứng dụng để kiểm tra dữ liệu đã lưu. Thử với cửa sổ hẹp để kiểm tra bảng, form và lưới giờ. Lưới khung giờ đổi số cột theo chiều rộng và bộ chọn ngày giới hạn chiều rộng 420 px.

## Cấu trúc thư mục

| Đường dẫn | Vai trò |
| --- | --- |
| `src/main_gui.cpp` | Điểm vào ứng dụng desktop. |
| `include/GUI/`, `src/GUI/` | Vòng đời ứng dụng, điều phối màn hình, giao diện, widget và Facade. |
| `include/features/`, `src/features/` | Entity tài khoản, sân, booking, review, giải đấu và lớp lưu trữ `FileManager`. |
| `include/Service/`, `src/Service/` | Quy tắc nghiệp vụ và điều phối thao tác giữa các repository. |
| `include/Repository/`, `src/Repository/` | Đọc, ghi, chuyển đổi bản ghi và lập chỉ mục. |
| `include/Core/`, `src/Core/` | Cấu trúc dữ liệu tự cài đặt và tiện ích ngày giờ, mã định danh. |
| `tests/` | Các chương trình kiểm thử C++ độc lập. |
| `assets/`, `third_party/` | Font, tài nguyên giao diện và phụ thuộc được đưa kèm repo. |
| `data/`, `build/` | Dữ liệu mẫu và dữ liệu làm việc ở `data/`. Đầu ra biên dịch ở `build/`. |

## Thiết kế OOP

```text
Màn hình Dear ImGui → Facade → Service → Repository → FileManager → data/
```

- **Trừu tượng và đa hình.** `User` định nghĩa các hàm ảo như `canManageVenue()` và `canUseRenterServices()`. Facade kiểm tra quyền qua kiểu `User` kết hợp với mã chủ sân, mã khách hoặc số điện thoại theo thao tác. `ScreenManager` gọi `onEnter()`, `render()` và `onExit()` qua lớp cơ sở `Screen`.
- **Kế thừa.** `Owner` và `Customer` kế thừa `User`. `AccountService` giữ tài khoản dưới dạng `shared_ptr<User>`. Hai vai trò thực thi quyền khác nhau qua cùng giao diện.
- **Đóng gói và kết hợp đối tượng.** `Booking` giữ trạng thái và danh sách `BookingDetail` nội bộ, đồng thời cung cấp phương thức kiểm tra và chuyển trạng thái. `Owner` chứa `FacilityConfig` để giữ cấu hình cơ sở cùng tài khoản.
- **Phân tầng.** `Application` quản lý vòng đời GLFW, OpenGL và ImGui. Facade lấy dữ liệu từ service và chuyển thành dữ liệu hiển thị. `BookingService` nhận `BookingRepository`, `CustomerService` và `VenueService` qua constructor. `AccountRepository` vẫn gọi hàm tĩnh tương thích của `FileManager` khi đọc và ghi tài khoản.

## Cấu trúc dữ liệu

| Cấu trúc | Nơi dùng và lý do | Độ phức tạp |
| --- | --- | --- |
| `LinkedList<T>` | Danh sách bản ghi repository và chi tiết booking. Phù hợp với luồng nạp, duyệt tuần tự và nối bản ghi. | Thêm đầu/cuối O(1). Tìm, xóa theo điều kiện, bỏ phần tử cuối và sao chép O(N). |
| `HashTable<K,V>` | `CustomerRepository` lập chỉ mục theo mã người dùng và số điện thoại. `ScheduleIndex` ánh xạ cặp sân/ngày tới cây lịch. Xử lý va chạm bằng danh sách liên kết. | Tra cứu, thêm, xóa trung bình O(1), xấu nhất O(N). Mở rộng bảng và phân phối lại khóa O(N) trung bình. Đọc và dựng chỉ mục lần đầu là chi phí riêng. |
| `Queue<T>` | `TournamentService::buildMatchScheduleQueue` phát các cặp trận theo thứ tự FIFO. Hàm này có test riêng. | Thêm, lấy và xem phần tử đầu O(1). Sao chép O(N). |
| `AVLTree<K,V>` | `ScheduleIndex` giữ các khoảng bận theo giờ bắt đầu trong từng sân/ngày. `SuggestionService` giữ một phương án tốt nhất cho mỗi giờ bắt đầu. `VenueService::getFacilitySlots` lấy các giờ bắt đầu đã khử trùng theo thứ tự. | Tìm, chèn, xóa và tìm khóa ngay trước một mốc O(log N). Duyệt có thứ tự O(N). |
| `TopK<T,K,Better>` | `SuggestionService` giữ tối đa ba gợi ý bằng heap có phương án kém nhất đang giữ ở gốc. | Mỗi lần đưa ứng viên vào tốn tối đa O(log K), trích kết quả O(K log K), bộ nhớ O(K). |

Với `ScheduleIndex` đã dựng, kiểm tra giao nhau dùng mục gần nhất bắt đầu trước giờ kết thúc của ca. Cặp sân/ngày được tra trên bảng băm trước khi tìm trong AVL. Với gợi ý, hàm duyệt tiến trên danh sách khoảng bận, còn tra giá theo từng ứng viên vẫn duyệt danh sách giá.

## Đặt sân và gợi ý khung giờ

### Đặt sân

1. Facade kiểm tra người đang đăng nhập là khách thuê sở hữu yêu cầu. `BookingService` đối chiếu thông tin khách. Nếu đặt nhiều ca, các ca phải cùng khách, sân, ngày và thời lượng, theo đúng thứ tự liên tiếp.
2. `VenueService` kiểm tra sân hoạt động, ca 60 hoặc 90 phút được cơ sở hỗ trợ, ngày và giờ hợp lệ, giờ hoạt động và giá. Chỉ mục lịch xét cả đơn đang giữ chỗ và giải đấu giữ lịch sân.
3. Dịch vụ chuẩn bị toàn bộ nhóm ca trong bộ nhớ. Repository kiểm tra và ghi một lần danh sách booking qua tệp tạm. Các ca được tạo ở trạng thái `CONFIRMED`. Facade làm mới dữ liệu hiển thị để đơn xuất hiện trong Lịch đặt.
4. Khách sở hữu đơn có thể hủy theo quy tắc trạng thái. Chủ sân quản lý đơn có thể xác nhận hoàn thành sau khi ca kết thúc. Hệ thống cập nhật thống kê khách theo mã đơn để tránh ghi nhận lặp.

### Gợi ý khi ca đã kín

1. Khi khách bấm vào ca đã giữ chỗ, giao diện gửi cơ sở, sân ưu tiên, ngày, loại sân, giờ và thời lượng đã chọn.
2. Dịch vụ xét các sân đang hoạt động cùng cơ sở và loại sân, theo bước 30 phút từ giờ mở cửa. Ứng viên phải còn trống, chưa qua, nằm trong giờ hoạt động, có giá và lệch tối đa 120 phút.
3. Với mỗi giờ bắt đầu chỉ giữ phương án tốt nhất. Ưu tiên lần lượt theo chênh lệch giờ nhỏ nhất, đúng sân ưu tiên, giá thấp hơn, giờ bắt đầu sớm hơn và mã sân. Heap chọn tối đa ba kết quả.
4. Khi khách chọn gợi ý, màn hình tải lại lịch và kiểm tra ca còn trống trước khi chuyển sang xác nhận.

## Định dạng dữ liệu

Mỗi dòng thường là một bản ghi. Các trường cách nhau bằng dấu `|`. Thứ tự trường dưới đây theo bộ ghi hiện tại. Một số bộ đọc có hỗ trợ cấu trúc cũ.

| Tệp trong `data/` | Trường theo thứ tự |
| --- | --- |
| `accounts.txt` | Tiền tố `CUSTOMER` hoặc `OWNER`, mã người dùng, tên đăng nhập, mật khẩu, họ tên, số điện thoại. Sau đó là lượt đặt/lượt hủy với khách, hoặc tên cơ sở, địa chỉ, nội quy, giờ mở/đóng, tên chủ sân và hai cờ ca 60/90 phút với chủ sân. |
| `customers.txt` | Mã người dùng, tên đăng nhập, mật khẩu, họ tên, số điện thoại, lượt đặt, lượt hủy. Hồ sơ đọc kết hợp thông tin tài khoản mới nhất từ `accounts.txt` với thống kê theo mã người dùng. |
| `fields.txt` | Mã sân, mã chủ sân, tên sân, kích cỡ, trạng thái `ACTIVE` / `INACTIVE` / `MAINTENANCE`, nội quy. |
| `prices.txt` | Mã chủ sân, kích cỡ, thời lượng phút, giờ bắt đầu, giá VND. |
| `bookings.txt` | Mã đơn, mã sân, mã chủ sân, mã khách, tên khách, số điện thoại, ngày, giờ bắt đầu, giờ kết thúc, thời lượng phút, giá VND, trạng thái. |
| `tournaments.txt` | Mã giải, tên giải, tên người yêu cầu, mã người yêu cầu, ngày bắt đầu, ngày kết thúc, mã sân, khung giờ, ghi chú, lý do từ chối, mã trạng thái. |
| `reviews.txt` | Mã đánh giá, tên khách, mã khách, mã sân, số sao, ngày tạo, nội dung, mã đơn đã hoàn tất (có thể trống ở bản ghi cũ). |
| `recorded_bookings.txt` | Mã đơn, mã người dùng, loại sự kiện thống kê. |
| `field_images.txt` | Mã sân, đường dẫn ảnh. |
| `venue_seeded.txt` | Mốc khởi tạo dữ liệu sân mẫu. |

Hai tệp mẫu `teams.txt` và `matches.txt` được giữ cùng dữ liệu gốc. Luồng yêu cầu và duyệt giải đọc và ghi `tournaments.txt`. Mỗi giải hiện có một sân và một khung giờ lặp lại từ ngày bắt đầu đến ngày kết thúc. Yêu cầu chờ duyệt chưa giữ sân. Khi duyệt hoặc thêm giải thủ công, ứng dụng kiểm tra giờ mở cửa, trạng thái sân và xung đột suốt thời gian diễn ra. Lịch đặt sân dùng cùng dữ liệu và được cập nhật khi duyệt, đổi lịch hoặc hủy giải.

`FileManager` phân biệt trường hợp thiếu file, đọc thành công và lỗi I/O ở API trạng thái. Các luồng ghi dùng tệp tạm cùng thư mục rồi thay thế tệp đích. Một số thao tác tạo thêm bản `.replace`. Chuyển đổi dữ liệu sân và booking cũ có thể tạo `.bak`. Hai loại bản sao này được Git bỏ qua.

## Hạn chế hiện tại

- Mật khẩu lưu dưới dạng văn bản thuần. Ký tự `|` trong mật khẩu bị chuẩn hóa thành dấu `-` lúc ghi. Dùng tài khoản mẫu trong môi trường demo và tránh ký tự phân cách khi thử đăng ký hoặc đổi mật khẩu.
- Dữ liệu ngày cũ có cả `dd/MM/yyyy` và `yyyy-MM-dd`. Các luồng kiểm tra lịch chuyển ngày về định dạng chung trước khi so sánh ở những điểm cần thiết.
- Đặt sân lưu lịch và giá thuê. Giao diện xác nhận giữ chỗ chưa thực hiện thanh toán trực tuyến. Bộ quản lý giải chủ yếu xử lý yêu cầu, lịch sân và trạng thái duyệt.
- Lưu trữ dựa trên tệp cục bộ và chỉ mục trong bộ nhớ, phù hợp chạy một phiên dùng bộ dữ liệu đó. Với màn hình hẹp, một số bảng hoặc form vẫn có thể cần cuộn.
