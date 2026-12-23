# Hồi Chuông

Hồi Chuông là game thủ thành viết bằng C++17 và SFML 2.6.2 cho Windows. Quái đi theo một con đường cố định về cổng thành, người chơi đặt trụ dọc đường để chặn chúng. Điểm khác biệt nằm ở chuông: gõ chuông làm quái trong vòng quay đầu đi lùi vài giây, và bắn vào lưng quái thì bỏ qua được phần giáp trước dày.

Đây là đồ án nhóm N07, lớp 24C11, Trường Đại học Khoa học Tự nhiên, ĐHQG-HCM.

## Ảnh chụp

![Menu chính của Hồi Chuông](docs/menu.png)

![Màn chọn vùng đất, trang Vương Quốc có sáu bản đồ và ba chế độ chơi](docs/ban-do.png)

![Trang Ngoài Biên Ải: Tiền Đồn, Cảng Đêm, Đầm Lầy, Núi Lửa](docs/ngoai-bien-ai.png)

![Trận đánh ở bản đồ Đồng Quê, trời mưa](docs/dong-que.png)

![Trận đánh trong game, có thanh Âm, các nút kỹ năng Q, W, R và năm ô chọn trụ](docs/hoi-chuong.png)

![Bản đồ Dinh Thự, có đèn và vườn đêm trăng](docs/dinh-thu.png)

![Bản đồ Đỉnh Tuyết, đường đi cắt nhau trong tuyết](docs/dinh-tuyet.png)

![Tiền Đồn, xe tăng theo quốc lộ chui qua hầm bê tông](docs/tien-don.png)

![Cảng Đêm, quái bay đi đường riêng trên các dãy container](docs/cang-dem.png)

![Đầm Lầy, quái lội qua khúc đường chìm trong bùn](docs/dam-lay.png)

![Núi Lửa, Mưa Lửa rơi trúng khe làm khe phun trào](docs/nui-lua.png)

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

Bấm Q, W, R (hoặc bấm nút) là dùng ngay, không phải nhắm. Con trỏ đang chỉ vào chỗ có mục tiêu thì kỹ năng rơi đúng chỗ đó, không thì game tự chọn chỗ đông nhất. Rê chuột lên nút để xem trước vòng sẽ trúng. Bấm lúc chưa có mục tiêu thì không mất Âm, không mất lượt hồi.

- **Q, Hồi Chuông**: quái trong bán kính 220 (có thể tăng bằng Chuông Lớn) quay đầu đi lùi 3 giây. Quái bay đi lùi nhanh gấp đôi. Mộc Nhân chỉ bị đẩy lùi 1,5 giây. Sau khi bị gõ, quái không bị gõ lại trong lúc đang quay đầu và thêm 8 giây sau đó. Nấm Bịt Tai miễn chuông hoàn toàn. Tốn 100 Âm.
- **W, Ngân Dài**: trụ trong bán kính 200 bắn nhanh hơn 40% trong 6 giây, và gỡ tê liệt. Tốn 60 Âm.
- **R, Mưa Lửa**: sao băng rơi xuống một vùng bán kính 115 và gây sát thương bỏ qua giáp. Sát thương tăng theo đợt. Hồi chiêu 25 giây, giảm theo Lò Sao Băng.

Âm bắt đầu từ 50 (cộng thêm Dư Âm), tối đa 100. Âm tăng 1 mỗi giây khi đang trong đợt và 5 mỗi khi tiêu diệt một quái.

### Vàng và mạng

- Bắt đầu với 260 vàng ở màn 1 đến 3, 400 ở màn 4, 320 ở màn 5 và 6, 360 ở màn 7, 380 ở màn 8, 340 ở màn 9 và 10. Cộng thêm Kho Vàng.
- Bắt đầu với 15 mạng, cộng thêm Tường Dày. Mỗi quái lọt cổng làm mất số mạng ghi trong bảng quái.
- Diệt quái được thưởng vàng theo loại. Dọn sạch một đợt được thưởng 30 vàng cộng 12 vàng nhân với số thứ tự của đợt đó.
- Giữa hai đợt có 12 giây nghỉ. Gọi đợt sớm được thưởng số giây còn lại nhân với Tù Và (4 vàng mỗi giây ở cấp gốc, nhân đôi trong Thử thách).

## Màn chơi và chế độ

### Mười màn

| Màn | Tên | Số đợt | Vàng đầu màn |
|---|---|---|---|
| 1 | Ngoại Ô | 8 | 260 |
| 2 | Thị Trấn | 8 | 260 |
| 3 | Đồng Quê | 8 | 260 |
| 4 | Dinh Thự | 10 | 400 |
| 5 | Rừng Sương | 10 | 320 |
| 6 | Đỉnh Tuyết | 10 | 320 |
| 7 | Tiền Đồn | 10 | 360 |
| 8 | Cảng Đêm | 10 | 380 |
| 9 | Đầm Lầy | 10 | 340 |
| 10 | Núi Lửa | 10 | 340 |

Màn 1 đến 3 có 8 đợt. Màn 4 đến 10 có 10 đợt. Đợt cuối có boss: Phù Thủy ở màn 1 đến 4, và các đợt soạn sẵn của màn 5, 6 có thêm Phù Thủy hoặc Mộc Nhân. Màn 7 đến 10 mỗi màn một trùm riêng: Pháo Đài Xích, Tàu Mẹ, Cóc Chúa, Rùa Núi Lửa.

### Ngoài Biên Ải (màn 7 đến 10)

Bốn màn này nằm ở trang thứ hai của màn hình chọn vùng đất. Mỗi màn có một luật riêng, hiện trong thẻ mở màn.

- **Đầm Lầy**: ba khúc đường chìm trong bùn. Quái lội bùn đi chậm lại, bị chuông đẩy lùi thì mắc kẹt tại chỗ. Cá Sấu Rêu lặn dưới bùn không trụ nào bắn trúng, gõ chuông là nó phải nổi lên.
- **Núi Lửa**: trong đợt, cứ 16 giây khe dung nham sáng dần lên rồi phun 3 giây, đốt quái đang đứng trong khe. Mưa Lửa rơi trúng khe thì khe phun ngay. Trụ đặt sát khe không hề hấn gì.

Tiền Đồn và Cảng Đêm dùng bộ trụ khí tài riêng và gặp Đoàn Máy Câm.

| Trụ | Xây, cấp 2, cấp 3 (vàng) | Tầm | Đặc điểm |
|---|---|---|---|
| Súng Xoay | 70, 105, 160 | 170, 190, 215 | Bắn càng lâu càng nhanh, đạn nhẹ nên kỵ giáp dày |
| Cối | 120, 180, 270 | 380, 400, 420 | Đạn cầu vồng đón đầu, nổ lan. Không bắn được trong 140 và không bắn quái bay |
| Bệ Tên Lửa | 130, 195, 300 | 230, 255, 280 | Loạt 3, 4, 5 tên lửa tự tìm mục tiêu, ưu tiên quái bay, bắn quái bộ yếu nửa |
| Trạm Mìn | 100, 150, 230 | 150, 165, 180 | Giữ 3, 4, 5 quả mìn trên đường, mìn nổ vào phía giáp mỏng hơn |
| Loa Vọng | 90, 130, 190 | 130, 155, 180 | Nhắc lại mỗi tiếng Hồi Chuông quanh loa, hạ quái gần loa được thêm Âm |

- **Tiền Đồn**: đường chui qua hầm bê tông. Trong hầm không trụ nào bắn trúng xe, nhưng chuông vẫn lôi chúng ra được. Trùm Pháo Đài Xích khóa mục tiêu rồi làm tê một trụ, gõ chuông thì nó mất mục tiêu.
- **Cảng Đêm**: quái bay đi thẳng theo đường riêng. Trùm Tàu Mẹ thả máy bay con, đang đi lùi thì không thả được.
- Xe Chở Quân nổ thì thả ba lính, trừ khi đang đi lùi. Xe Phá Sóng che cho xe quanh nó khỏi nghe chuông, và chỉ chính nó nghe được.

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
| Lính Máy | 130 | 22 | 2 / 0 | 1 | Giáp mỏng, đi thành tốp |
| Máy Bay Con | 80 | 34 | 0 / 0 | 1 | Bay, chuông đẩy lùi gấp đôi |
| Xe Tăng | 420 | 11 | 18 / 1 | 2 | Mũi xe rất dày, đuôi xe gần như trần |
| Xe Chở Quân | 300 | 17 | 8 / 0 | 1 | Nổ thì thả ba Lính Máy |
| Xe Phá Sóng | 240 | 16 | 6 / 2 | 1 | Quái đứng cạnh nó không nghe được chuông |
| Pháo Đài Xích | 1900 | 8 | 20 / 3 | 15 | Trùm. Làm liệt trụ có Hòa âm cao nhất |
| Tàu Mẹ | 1300 | 9 | 8 / 2 | 15 | Trùm bay. Cứ 6 giây thả hai Máy Bay Con |
| Cá Sấu Rêu | 300 | 15 | 12 / 2 | 2 | Lặn trong vũng bùn |
| Đỉa Bùn | 150 | 19 | 2 / 2 | 1 | Chết thì tách thành hai Đỉa Con |
| Đỉa Con | 55 | 27 | 0 / 0 | 1 | Nhỏ và nhanh |
| Cóc Chúa | 1600 | 9 | 9 / 5 | 15 | Trùm. Phồng cổ rồi phun hai Đỉa Con; gõ chuông lúc nó phồng là nó nuốt ngược |
| Thằn Lằn Than | 170 | 30 | 3 / 0 | 1 | Không sợ dung nham, Mưa Lửa chỉ trúng một nửa |
| Cua Dung Nham | 340 | 12 | 14 / 14 | 2 | Bị dung nham đốt thì mai nứt 6 giây, giáp còn 2 |
| Rùa Núi Lửa | 2000 | 8 | 5 / 16 | 15 | Trùm. Lúc rút vào mai giáp 18 mọi phía; gõ chuông đúng lúc đó là nó lật ngửa, mất hết giáp |

Máu trong bảng là máu gốc, tăng dần theo đợt và theo màn.

## Cho người phát triển

### Cấu trúc thư mục

```
Tower/           mã nguồn game (cgame*, cmap, screens, gamedata, meta, ...)
Tower/data/      bản đồ (map1.txt đến map10.txt), maps_index.txt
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

`test`, `audit` (soát giao diện) và `app` (đi trọn các màn hình) nằm trong `tests/harness.cpp`; `spec` (luật chơi, tệp lưu hỏng) nằm trong `tests/spec.cpp`. Tất cả chạy với cửa sổ ẩn (`tests/hidden_window.h`).

### Đo cân bằng

```
python tools/bench.py
python tools/bench.py --maps 1 2 3 --mode thuthach
```

Script cho bot chơi từng bản đồ bằng từng loại trụ và in tỉ lệ thắng. Mặc định chạy 72 ván mỗi ô, cho mười bản đồ. Cần có `build/h.exe`. Các tùy chọn đầy đủ xem bằng `python tools/bench.py --help`.

### Vẽ lại hình

Các script `tools/make_enemies.py`, `make_icons.py`, `make_maps.py`, `make_sfx.py`, `make_towers.py`, `make_arms.py`, `make_foes_arms.py`, `make_maps_arms.py`, `make_wild.py`, `make_wild_maps.py` tạo hình và âm thanh vào `Tower/assets/new/`. Cần Python có Pillow và numpy (`pip install pillow numpy`).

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
     - `airpoint <y> <x>`: đường riêng cho quái bay, viết như `waypoint`.
     - `zone tunnel|mud|lava <x> <y> <rộng> <cao>`: hầm, vũng bùn, khe dung nham (điểm ảnh trên khung 1920x1080).
     - `top <ảnh> <x> <y> <y xếp lớp>`: ảnh có thể che quái, như nóc hầm, cần cẩu.
2. Thêm một dòng vào `Tower/data/maps_index.txt`: `MAP_N,Tên hiển thị,data/mapN.txt`.
3. Thêm một dòng vào bảng trong `Tower/mapdata.cpp`: hệ số máu, vàng, số đợt, bộ trụ, trang trên màn chọn vùng đất, ảnh nhỏ, mô tả, kịch bản đợt và luật riêng.

### Dữ liệu lưu

Các tệp sau được game tự tạo trong `Tower/data/` và không đưa lên git: `savegame.txt` (ván đang chơi), `leaderboards.txt` (bảng xếp hạng), `progress.txt` (mảnh đồng, nâng cấp, sao, kỷ lục, quái đã gặp, cài đặt âm thanh).

## Giấy phép tài nguyên

Font VT323 theo giấy phép SIL Open Font License, xem `Tower/assets/VT323-OFL.txt`.

## Ảnh tham khảo

Hình trong game được vẽ bằng mã, nhìn theo các ảnh thật sau trên Wikimedia Commons (phạm vi công cộng hoặc CC0, không ảnh nào nằm trong game). Khí tài trong game là hư cấu, không mang phù hiệu nào.

Trụ khí tài:

- [M134 minigun mounted on a U.S. gun truck.jpg](https://commons.wikimedia.org/wiki/File:M134_minigun_mounted_on_a_U.S._gun_truck.jpg) (CC0)
- [Phalanx CIWS test fire - 081107-N-5416W-003.jpg](https://commons.wikimedia.org/wiki/File:Phalanx_CIWS_test_fire_-_081107-N-5416W-003.jpg) (Public domain)
- [Flickr - Official U.S. Navy Imagery - Sailors practice reloading a Phalanx CIWS..jpg](https://commons.wikimedia.org/wiki/File:Flickr_-_Official_U.S._Navy_Imagery_-_Sailors_practice_reloading_a_Phalanx_CIWS..jpg) (Public domain)
- [Soldiers firing a M120 120mm mortar (Iraq).jpg](https://commons.wikimedia.org/wiki/File:Soldiers_firing_a_M120_120mm_mortar_%28Iraq%29.jpg) (Public domain)
- [A U.S. Army mortarman hangs an 81mm mortar training round into an M252 81 mm mortar system and waits for the command of "fire" 121212-A-ZZ999-128.jpg](https://commons.wikimedia.org/wiki/File:A_U.S._Army_mortarman_hangs_an_81mm_mortar_training_round_into_an_M252_81_mm_mortar_system_and_waits_for_the_command_of_%22fire%22_121212-A-ZZ999-128.jpg) (Public domain)
- [3-6 81mm Mortar Shoot 140722-M-QZ288-035.jpg](https://commons.wikimedia.org/wiki/File:3-6_81mm_Mortar_Shoot_140722-M-QZ288-035.jpg) (Public domain)
- [M777 Howitzer Test Firing.jpg](https://commons.wikimedia.org/wiki/File:M777_Howitzer_Test_Firing.jpg) (Public domain)
- [Avenger missile.jpg](https://commons.wikimedia.org/wiki/File:Avenger_missile.jpg) (Public domain)
- [220207-A-CF357-026 - 5th Battalion, 4th Air Defense Artillery Regiment Deploys to Romania.jpg](https://commons.wikimedia.org/wiki/File:220207-A-CF357-026_-_5th_Battalion,_4th_Air_Defense_Artillery_Regiment_Deploys_to_Romania.jpg) (Public domain)
- [Patriot missile launch b.jpg](https://commons.wikimedia.org/wiki/File:Patriot_missile_launch_b.jpg) (Public domain)
- [M87 mine canister.jpg](https://commons.wikimedia.org/wiki/File:M87_mine_canister.jpg) (Public domain)
- [Marines stack mines for disposal.jpg](https://commons.wikimedia.org/wiki/File:Marines_stack_mines_for_disposal.jpg) (Public domain)
- [Crowd outside 1924 Republican National Convention Cleveland Ohio.jpg](https://commons.wikimedia.org/wiki/File:Crowd_outside_1924_Republican_National_Convention_Cleveland_Ohio.jpg) (Public domain)
- [Farrand early cone speaker 1929.jpg](https://commons.wikimedia.org/wiki/File:Farrand_early_cone_speaker_1929.jpg) (Public domain)
- [King Fahd International Airport - Sandbag Bunker.JPG](https://commons.wikimedia.org/wiki/File:King_Fahd_International_Airport_-_Sandbag_Bunker.JPG) (Public domain)
- [MPOTY 2014 Hesco barrier at Combat Outpost Mushan.jpg](https://commons.wikimedia.org/wiki/File:MPOTY_2014_Hesco_barrier_at_Combat_Outpost_Mushan.jpg) (Public domain)

Đoàn Máy Câm:

- [M1 Abrams noBG.jpg](https://commons.wikimedia.org/wiki/File:M1_Abrams_noBG.jpg) (Public domain)
- [An M113 armored personnel carrier moves into action during Exercise BRIM FROST 89 DA-ST-90-01587.jpg](https://commons.wikimedia.org/wiki/File:An_M113_armored_personnel_carrier_moves_into_action_during_Exercise_BRIM_FROST_89_DA-ST-90-01587.jpg) (Public domain)
- [US provides AFU Soldiers with maintanence training on M113 Armored Personnel Carrier (7282078).jpg](https://commons.wikimedia.org/wiki/File:US_provides_AFU_Soldiers_with_maintanence_training_on_M113_Armored_Personnel_Carrier_%287282078%29.jpg) (Public domain)
- [Foster-Miller TALON SWORDS.jpg](https://commons.wikimedia.org/wiki/File:Foster-Miller_TALON_SWORDS.jpg) (Public domain)
- [Sailor demonstrates the capabilities of the Talon robot during IMCMEX 16 (26411246422).jpg](https://commons.wikimedia.org/wiki/File:Sailor_demonstrates_the_capabilities_of_the_Talon_robot_during_IMCMEX_16_%2826411246422%29.jpg) (Public domain)
- [ELEC AN-MPQ-64 Sentinel Radar lg.jpg](https://commons.wikimedia.org/wiki/File:ELEC_AN-MPQ-64_Sentinel_Radar_lg.jpg) (Public domain)
- [DF-SD-05-05653 Geman radio relay equipment setup on the first set up during the US European Command 2003.jpeg](https://commons.wikimedia.org/wiki/File:DF-SD-05-05653_Geman_radio_relay_equipment_setup_on_the_first_set_up_during_the_US_European_Command_2003.jpeg) (Public domain)
- [Handlers prepare to launch the U.S. Navy MZ-3A manned airship for an orientation flight from Naval Air Station Patuxent River, Md., on 131106-N-PO203-532.jpg](https://commons.wikimedia.org/wiki/File:Handlers_prepare_to_launch_the_U.S._Navy_MZ-3A_manned_airship_for_an_orientation_flight_from_Naval_Air_Station_Patuxent_River,_Md.,_on_131106-N-PO203-532.jpg) (Public domain)
- [BLM drone training (34216006294).jpg](https://commons.wikimedia.org/wiki/File:BLM_drone_training_%2834216006294%29.jpg) (Public domain)

Tiền Đồn, Cảng Đêm:

- [Afghan National Army Engineers compact Hesco barriers for the perimeter of Combat Outpost Altamuur 130619-A-QE079-611.jpg](https://commons.wikimedia.org/wiki/File:Afghan_National_Army_Engineers_compact_Hesco_barriers_for_the_perimeter_of_Combat_Outpost_Altamuur_130619-A-QE079-611.jpg) (Public domain)
- [Defense.gov News Photo 100916-F-9631D-008 - U.S. Army soldiers with the 864th Engineer Battalion assigned to Combat Outpost Terminator continue a second day setting up HESCO barriers to.jpg](https://commons.wikimedia.org/wiki/File:Defense.gov_News_Photo_100916-F-9631D-008_-_U.S._Army_soldiers_with_the_864th_Engineer_Battalion_assigned_to_Combat_Outpost_Terminator_continue_a_second_day_setting_up_HESCO_barriers_to.jpg) (Public domain)
- [Hesco.jpg](https://commons.wikimedia.org/wiki/File:Hesco.jpg) (Public domain)
- [Patriotic Bunker in Iraq DM-SD-05-02036.jpg](https://commons.wikimedia.org/wiki/File:Patriotic_Bunker_in_Iraq_DM-SD-05-02036.jpg) (Public domain)
- [Qiaozhong Road Tunnel - north entrance 01.jpg](https://commons.wikimedia.org/wiki/File:Qiaozhong_Road_Tunnel_-_north_entrance_01.jpg) (CC0)
- [Qiaozhong Road Tunnel - south entrance 01.jpg](https://commons.wikimedia.org/wiki/File:Qiaozhong_Road_Tunnel_-_south_entrance_01.jpg) (CC0)
- [Completed M1 Abrams Tank Chrysler Lima 1979.jpg](https://commons.wikimedia.org/wiki/File:Completed_M1_Abrams_Tank_Chrysler_Lima_1979.jpg) (Public domain)
- [Line3174 - Shipping Containers at the terminal at Port Elizabeth, New Jersey - NOAA.jpg](https://commons.wikimedia.org/wiki/File:Line3174_-_Shipping_Containers_at_the_terminal_at_Port_Elizabeth,_New_Jersey_-_NOAA.jpg) (Public domain)
- [Container Crane Mainz Port I.jpg](https://commons.wikimedia.org/wiki/File:Container_Crane_Mainz_Port_I.jpg) (Public domain)
- [Container Crane Mainz Port III.jpg](https://commons.wikimedia.org/wiki/File:Container_Crane_Mainz_Port_III.jpg) (Public domain)

Đầm Lầy, Núi Lửa:

- [Crocodile Nile.jpg](https://commons.wikimedia.org/wiki/File:Crocodile_Nile.jpg) (CC0)
- [Adolphe Millot mollusques-pour tous sangsue.jpg](https://commons.wikimedia.org/wiki/File:Adolphe_Millot_mollusques-pour_tous_sangsue.jpg) (Public domain)
- [Annelida Hirudinea Leech 2.JPG](https://commons.wikimedia.org/wiki/File:Annelida_Hirudinea_Leech_2.JPG) (Public domain)
- [Haemopis sanguisuga (YPM IZ 098127).jpeg](https://commons.wikimedia.org/wiki/File:Haemopis_sanguisuga_%28YPM_IZ_098127%29.jpeg) (CC0)
- [Sea Lion Pup And Marine Iguana In Galapagos Islands.jpg](https://commons.wikimedia.org/wiki/File:Sea_Lion_Pup_And_Marine_Iguana_In_Galapagos_Islands.jpg) (Public domain)
- [Marine iguanas.jpg](https://commons.wikimedia.org/wiki/File:Marine_iguanas.jpg) (Public domain)
- [Grapsus grapsus Galapagos Islands.jpg](https://commons.wikimedia.org/wiki/File:Grapsus_grapsus_Galapagos_Islands.jpg) (Public domain)
- [Scarlet Rock Crab, Grapsus grapsus, illustration.jpg](https://commons.wikimedia.org/wiki/File:Scarlet_Rock_Crab,_Grapsus_grapsus,_illustration.jpg) (Public domain)
- [Bufo bufo 2015 G3.jpg](https://commons.wikimedia.org/wiki/File:Bufo_bufo_2015_G3.jpg) (Public domain)
- [Bufo bufo 2009 G1.jpg](https://commons.wikimedia.org/wiki/File:Bufo_bufo_2009_G1.jpg) (Public domain)
- [Tortoise (side view) (March 1851).jpg](https://commons.wikimedia.org/wiki/File:Tortoise_%28side_view%29_%28March_1851%29.jpg) (Public domain)
- [Tortoise on grass (side view) (1858).jpg](https://commons.wikimedia.org/wiki/File:Tortoise_on_grass_%28side_view%29_%281858%29.jpg) (Public domain)
- [Roots of the mangrove swamp.jpg](https://commons.wikimedia.org/wiki/File:Roots_of_the_mangrove_swamp.jpg) (CC0)
- [Mangrove plant roots provides an island in the water.jpg](https://commons.wikimedia.org/wiki/File:Mangrove_plant_roots_provides_an_island_in_the_water.jpg) (Public domain)
- [Star sky over Daguoye Columnar Basalt.jpg](https://commons.wikimedia.org/wiki/File:Star_sky_over_Daguoye_Columnar_Basalt.jpg) (CC0)
- [Columbia River Basalt columnar joints.jpg](https://commons.wikimedia.org/wiki/File:Columbia_River_Basalt_columnar_joints.jpg) (CC0)
- [Lava Flow, Hawaii (09), photograph by Brother Bertram.jpg](https://commons.wikimedia.org/wiki/File:Lava_Flow,_Hawaii_%2809%29,_photograph_by_Brother_Bertram.jpg) (Public domain)
- [Underwater lava flow, off Hawaii.jpg](https://commons.wikimedia.org/wiki/File:Underwater_lava_flow,_off_Hawaii.jpg) (Public domain)
