# Hồi Chuông

Hồi Chuông là game thủ thành viết bằng C++17 và SFML 2.6.2 cho Windows. Quái đi theo một con đường cố định về cổng thành, người chơi đặt trụ dọc đường để chặn chúng. Điểm khác biệt nằm ở chuông: gõ chuông làm quái trong vòng quay đầu đi lùi vài giây, và bắn vào lưng quái thì bỏ qua được phần giáp trước dày.

Đây là đồ án nhóm N07, lớp 24C11, Trường Đại học Khoa học Tự nhiên, ĐHQG-HCM.

## Ảnh chụp

![Menu chính của Hồi Chuông](docs/menu.png)

![Màn chọn vùng đất, có sáu bản đồ và ba chế độ chơi](docs/ban-do.png)

![Trận đánh ở bản đồ Đồng Quê, trời mưa](docs/dong-que.png)

![Trận đánh trong game, có thanh Âm, các nút kỹ năng Q, W, R và năm ô chọn trụ](docs/hoi-chuong.png)

![Bản đồ Dinh Thự, có đèn và vườn đêm trăng](docs/dinh-thu.png)

![Bản đồ Đỉnh Tuyết, đường đi cắt nhau trong tuyết](docs/dinh-tuyet.png)

## Chạy nhanh bằng CMake

Yêu cầu: CMake 3.16 trở lên, trình biên dịch C++17 (MSVC hoặc MinGW-w64), và git. Lần build đầu tiên, CMake tự tải SFML 2.6.2 từ GitHub nên cần có mạng.

```
cmake -S . -B build
cmake --build build --config Release
cmake --build build --config Release --target run
```

Sau khi build xong, có thể bấm đúp `Tower.exe` trong thư mục build (với Visual Studio là `build\Release\Tower.exe`). Game tự tìm thư mục `Tower/` chứa `assets/` và `data/`.

## Bằng Visual Studio

Mở `Tower.sln`, chọn x64 và cấu hình Debug hoặc Release. Thư mục `include/` và `lib/` đã có sẵn trong repo. Các DLL của SFML 2.6.2 (bản Visual C++ 64-bit) phải tự tải từ sfml-dev.org và đặt cạnh `Tower.exe`. Nếu chạy từ Visual Studio mà game báo thiếu `assets` hoặc `data`, hãy đặt hai thư mục đó cạnh `Tower.exe` hoặc chạy từ thư mục `Tower/`.

Lưu ý: các thay đổi gần đây nhất chỉ được build và thử bằng CMake với MinGW. Chưa thử lại bằng Visual Studio.

## Cách chơi

### Phím

| Phím, chuột | Tác dụng |
|---|---|
| 1 đến 5 | Chọn trụ để đặt: 1 Cung, 2 Pháo, 3 Cột Băng, 4 Cột Sét, 5 Nỏ Xuyên |
| Chuột trái | Đặt trụ tại ô hợp lệ; bấm vào trụ đã xây để chọn nó |
| Giữ Shift | Sau khi đặt, tiếp tục đặt cùng loại trụ |
| Chuột phải | Hủy thao tác đang chờ |
| U | Nâng cấp trụ đang chọn |
| X | Bán trụ đang chọn. Bấm hai lần trong 2,5 giây để xác nhận |
| N | Gọi đợt tiếp theo sớm, được thưởng vàng |
| Space | Đổi tốc độ 1x, 2x, 3x |
| Q | Hồi Chuông (Âm 100) |
| W | Ngân Dài (Âm 60) |
| R | Mưa Lửa |
| Esc | Hủy thao tác đang chờ. Nếu không có thao tác nào, mở menu tạm dừng |
| 1, 2 | Chọn một trong hai thẻ sự kiện khi được hỏi |

Nút tạm dừng và nút tốc độ cũng nằm ở góc trên bên phải màn hình.

### Trụ

Mỗi trụ có ba cấp. Giá trong bảng là giá xây (cấp 1) và giá nâng lên cấp 2, cấp 3.

| Trụ | Xây, cấp 2, cấp 3 (vàng) | Tầm bắn | Hồi (giây mỗi phát) | Sát thương | Đặc điểm |
|---|---|---|---|---|---|
| Cung | 60, 90, 140 | 160, 190, 225 | 0,8; 0,65; 0,5 | 14, 24, 36 | Đơn mục tiêu, rẻ, bắn nhanh |
| Pháo | 110, 165, 240 | 135, 155, 175 | 1,8; 1,6; 1,4 | 60, 101, 156 | Nổ lan, bắn chậm, không bắn trúng quái bay |
| Cột Băng | 90, 135, 207 | 140, 155, 172 | 1,0; 0,9; 0,8 | 10, 18, 28 | Làm chậm 35%, 42%, 50% trong 2; 2,2; 2,5 giây, có nổ nhỏ |
| Cột Sét | 120, 180, 276 | 150, 165, 182 | 1,5; 1,4; 1,25 | 29, 48, 74 | Sét nhảy qua 4, 5, 6 quái |
| Nỏ Xuyên | 140, 210, 322 | 240, 265, 290 | 2,2; 2,0; 1,8 | 36, 59, 92 | Mũi tên xuyên qua 3, 4, 5 quái |

Mỗi trụ cùng loại đang có làm giá trụ tiếp theo tăng thêm 25% giá gốc. Mục tiêu mặc định của trụ là quái đi xa nhất trên đường. Trong bảng trụ có thể đổi sang Cuối (quái vừa vào đường), Khỏe (quái nhiều máu nhất) hoặc Gần.

Khi bán, trụ hoàn lại 75% vốn đã bỏ ra. Nâng cấp Thợ Tháo Dỡ trong Lò Đúc nâng tỉ lệ này lên tối đa 90%.

### Giáp trước và giáp lưng

Mỗi loại quái có hai chỉ số giáp: giáp trước và giáp lưng. Đòn đánh từ phía trước bị trừ giáp trước, đòn từ phía sau bị trừ giáp lưng. Đòn từ hai bên dùng trung bình của hai chỉ số. Mỗi phát bị trừ đúng bằng giáp, và luôn còn ít nhất 1 sát thương.

Gõ Hồi Chuông làm quái quay đầu đi lùi, nên trụ bắn vào lưng chúng. Lưng thường mỏng hơn, và nâng cấp Mũi Tẩm Bạc cộng thêm sát thương khi bắn vào lưng. Mưa Lửa bỏ qua giáp hoàn toàn.

### Hòa âm

Đặt các loại trụ khác nhau gần nhau để có Hòa âm. Mỗi loại trụ khác đứng trong bán kính 200 đơn vị cộng thêm 30% sát thương cho trụ đó (tính tối đa 4 loại). Khi đang đặt trụ, game vẽ đường nối và hiển thị mức Hòa âm.

### Kỹ năng

- **Q, Hồi Chuông**: quái trong bán kính 220 (có thể tăng bằng Chuông Lớn) quay đầu đi lùi 3 giây. Quái bay đi lùi nhanh gấp đôi. Mộc Nhân chỉ bị đẩy lùi 1,5 giây. Sau khi bị gõ, quái không bị gõ lại trong lúc đang quay đầu và thêm 8 giây sau đó. Nấm Bịt Tai miễn chuông hoàn toàn. Tốn 100 Âm.
- **W, Ngân Dài**: trụ trong bán kính 200 bắn nhanh hơn 40% trong 6 giây, và gỡ tê liệt. Tốn 60 Âm.
- **R, Mưa Lửa**: sao băng rơi xuống một vùng bán kính 115 và gây sát thương bỏ qua giáp. Sát thương tăng theo đợt. Hồi chiêu 25 giây, giảm theo Lò Sao Băng.

Âm bắt đầu từ 50 (cộng thêm Dư Âm), tối đa 100. Âm tăng 1 mỗi giây khi đang trong đợt và 5 mỗi khi tiêu diệt một quái.

### Vàng và mạng

- Bắt đầu với 260 vàng ở màn 1 đến 3, 400 ở màn 4, 320 ở màn 5 và 6. Cộng thêm Kho Vàng.
- Bắt đầu với 15 mạng, cộng thêm Tường Dày. Mỗi quái lọt cổng làm mất số mạng ghi trong bảng quái.
- Diệt quái được thưởng vàng theo loại. Dọn sạch một đợt được thưởng 30 vàng cộng 12 vàng nhân với số thứ tự của đợt đó.
- Giữa hai đợt có 12 giây nghỉ. Gọi đợt sớm được thưởng số giây còn lại nhân với Tù Và (4 vàng mỗi giây ở cấp gốc, nhân đôi trong Thử thách).

## Màn chơi và chế độ

### Sáu màn

| Màn | Tên | Số đợt | Vàng đầu màn |
|---|---|---|---|
| 1 | Ngoại Ô | 8 | 260 |
| 2 | Thị Trấn | 8 | 260 |
| 3 | Đồng Quê | 8 | 260 |
| 4 | Dinh Thự | 10 | 400 |
| 5 | Rừng Sương | 10 | 320 |
| 6 | Đỉnh Tuyết | 10 | 320 |

Màn 1 đến 3 có 8 đợt. Màn 4 đến 6 có 10 đợt. Đợt cuối có boss: Phù Thủy ở màn 1 đến 4, và các đợt soạn sẵn của màn 5, 6 có thêm Phù Thủy hoặc Mộc Nhân.

### Chế độ

- **Chiến dịch**: thắng lần đầu được 20 mảnh đồng, thắng lại được 8 mảnh, mỗi sao vượt mức cũ được thêm 10 mảnh. Số sao: không để lọt con nào là 3 sao, còn ít nhất một nửa số mạng là 2 sao, còn lại là 1 sao.
- **Vô tận**: không giới hạn số đợt. Cứ 10 đợt có thêm Phù Thủy. Game ghi lại đợt xa nhất và cho 2 mảnh đồng mỗi đợt khi kết thúc.
- **Thử thách**: mở khi màn đó đạt 3 sao trong Chiến dịch. Quái nhiều máu hơn, mạng tối đa là 5 dù có Tường Dày, và gọi đợt sớm được vàng gấp đôi. Thắng lần đầu được 40 mảnh, các lần sau 12 mảnh.

Bảng xếp hạng tính điểm bằng số quái hạ × 100, trừ số giây đã chơi, và không âm.

### Lò Đúc

Lò Đúc dùng mảnh đồng để mua nâng cấp vĩnh viễn. Mỗi nâng cấp có ba bậc, bậc 1, 2, 3 tốn lần lượt 20, 40, 70 mảnh. Có thể hoàn toàn bộ mảnh đã tiêu miễn phí.

| Nâng cấp | Bậc 1, 2, 3 |
|---|---|
| Kho Vàng | +20, +40, +60 vàng đầu màn |
| Tường Dày | +1, +2, +3 mạng tối đa |
| Thợ Tháo Dỡ | Bán trụ hoàn 80%, 85%, 90% vốn (gốc 75%) |
| Mũi Tẩm Bạc | +10%, +20%, +30% sát thương vào lưng |
| Chuông Lớn | +10%, +20%, +30% bán kính Hồi Chuông |
| Dư Âm | +10, +20, +30 Âm đầu màn |
| Lò Sao Băng | Mưa Lửa hồi nhanh hơn 2, 4, 6 giây |
| Tù Và | Gọi đợt sớm được 5, 6, 7 vàng mỗi giây (gốc 4) |

### Thẻ sự kiện

Sau các đợt 2, 5, 8 (và mỗi 3 đợt trong Vô tận), game đưa ra hai trong năm thẻ ngẫu nhiên. Chọn bằng phím 1, 2, hoặc bấm Bỏ qua.

| Thẻ | Được | Mất |
|---|---|---|
| Trăng Đỏ | Âm nhận gấp đôi | Quái nhanh hơn 20% |
| Sương Dày | Vàng rơi thêm 25% | Tầm mọi trụ giảm 15% |
| Giông Tố | Sét đánh quái mỗi 3 giây | Âm không tự hồi |
| Chợ Rong | Nhận ngay 3 mạng | Trả 150 vàng |
| Đêm Lặng | Qua đợt được thưởng 80 vàng | Không gõ được chuông |

### Sổ Quái

Sổ Quái ghi lại các loại quái đã gặp trong trận, với máu, tốc độ, giáp trước, giáp lưng và tác dụng đặc biệt. Quái chưa gặp hiện là "???" và không có thông tin.

## Quái

| Tên | Máu | Tốc độ | Giáp trước / lưng | Mất mạng | Đặc điểm |
|---|---|---|---|---|---|
| Yêu Tinh | 120 | 20 | 0 / 0 | 1 | Quái cơ bản |
| Sói | 60 | 35 | 0 / 0 | 1 | Chạy nhanh, máu mỏng |
| Ong | 250 | 15 | 4 / 2 | 1 | Bay, Pháo không bắn tới |
| Nhớt | 150 | 20 | 2 / 1 | 1 | Quái cơ bản có giáp nhẹ |
| Nhớt Chúa | 150 | 20 | 3 / 1 | 1 | Chết thì tách thành hai Nhớt |
| Kỵ Sĩ | 200 | 30 | 12 / 3 | 2 | Giáp trước dày |
| Chuột Cống | 400 | 20 | 7 / 3 | 2 | Máu trâu, giáp đều |
| Phù Thủy | 1400 | 15 | 12 / 4 | 5 | Boss cuối đợt |
| Lính Khiên | 170 | 18 | 14 / 0 | 1 | Khiên chặn phía trước, lưng để trần |
| Ốc Thạch | 260 | 12 | 0 / 16 | 1 | Vỏ đá che lưng, không nên gõ chuông |
| Dơi Nến | 90 | 32 | 0 / 0 | 1 | Bay, chuông đẩy lùi gấp đôi |
| Thầy Quạ | 170 | 17 | 0 / 0 | 1 | Hồi máu cho quái xung quanh |
| Nấm Bịt Tai | 220 | 20 | 4 / 4 | 1 | Miễn chuông |
| Mộc Nhân | 1400 | 9 | 10 / 4 | 15 | Trùm. Dậm đất làm trụ quanh nó tê liệt 2 giây |

Máu trong bảng là máu gốc, tăng dần theo đợt và theo màn.

## Cho người phát triển

### Cấu trúc thư mục

```
Tower/           mã nguồn game (cgame*, cmap, screens, gamedata, meta, ...)
Tower/data/      bản đồ (map1.txt đến map6.txt), maps_index.txt
Tower/assets/    hình ảnh, âm thanh, font VT323
tests/           harness.cpp, spec.cpp, các tệp mẫu trong fixtures/
tools/           bench.py và các script make_*.py vẽ lại hình
docs/            ảnh chụp cho README
```

### Chạy test

```
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

`test`, `audit` (soát giao diện) và `app` (đi trọn các màn hình) nằm trong `tests/harness.cpp`; `spec` (luật chơi, tệp lưu hỏng) nằm trong `tests/spec.cpp`. Tất cả chạy với cửa sổ ẩn.

### Đo cân bằng

```
python tools/bench.py
python tools/bench.py --maps 1 2 3 --mode thuthach
```

Script cho bot chơi từng bản đồ bằng từng loại trụ và in tỉ lệ thắng. Mặc định chạy 72 ván mỗi ô, cho sáu bản đồ. Cần có `build/h.exe`. Các tùy chọn đầy đủ xem bằng `python tools/bench.py --help`.

### Vẽ lại hình

Các script `tools/make_enemies.py`, `make_icons.py`, `make_maps.py`, `make_sfx.py`, `make_towers.py` tạo hình và âm thanh vào `Tower/assets/new/`. Cần Python có Pillow và numpy (`pip install pillow numpy`).

### Thêm bản đồ

1. Tạo tệp `Tower/data/mapN.txt` với một khối `[MAP_N]` ... `[/MAP_N]`. Khối này có:
   - `layout` ... `endlayout`: lưới ô, mỗi dòng là các mã ô cách nhau bằng khoảng trắng.
   - `decorations` ... `enddecorations`: vật trang trí.
   - Các khóa cấu hình, đọc trong `Tower/cmap.cpp`:
     - `background <đường dẫn ảnh>`
     - `ambient <hex>`: bật chế độ ban đêm với màu ánh sáng nền.
     - `fog <hex> <alpha>`
     - `soil <hex>`
     - `weather rain|leaves|snow`: thời tiết, mặc định là không có.
     - `waypoint <y> <x>`: các điểm dẫn đường, theo thứ tự đi.
     - `light <x> <y> <bán kính> <hex>`: đèn.
2. Thêm một dòng vào `Tower/data/maps_index.txt`: `MAP_N,Tên hiển thị,data/mapN.txt`.

Bản đồ thứ 7 trở đi cần sửa thêm trong code. Hệ số máu `hpScale` trong `Tower/gamedata.cpp`, kịch bản đợt `script()`, và các mảng thumbnail, mô tả trong `Tower/screens.cpp` đều được khai báo cố định cho sáu bản đồ.

### Dữ liệu lưu

Các tệp sau được game tự tạo trong `Tower/data/` và không đưa lên git: `savegame.txt` (ván đang chơi), `leaderboards.txt` (bảng xếp hạng), `progress.txt` (mảnh đồng, nâng cấp, sao, kỷ lục, quái đã gặp).

## Giấy phép tài nguyên

Font VT323 theo giấy phép SIL Open Font License, xem `Tower/assets/VT323-OFL.txt`.
