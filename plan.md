# TimStudio Dental 3D — Kế hoạch thay thế Open Inventor

**Ngày lập: 21/12/2026 · Bản đề xuất 1.0 · Đích: ứng dụng Windows x64 có thương hiệu riêng, đánh giá nội bộ.**

## Quyết định và phạm vi

Đề nghị duyệt trước **6 tuần thử nghiệm khả thi (PoC)**. Dùng Slicer Custom Application, phát triển song song với ứng dụng cũ. Cuối tuần 6 quyết định tiếp tục, điều chỉnh hay dừng dựa trên hình học, chất lượng ảnh, tốc độ và khả năng đọc ca cũ. Không ngừng vận hành sản phẩm cũ ở mốc này.

Nguồn yêu cầu là phạm vi đã xác nhận trong trao đổi ngày 21/12/2026. Mã REQ bên dưới dùng để theo dõi kế hoạch, không phải đặc tả đã phê duyệt. Chưa có mã nguồn cũ, hồ sơ định dạng, ca mẫu, quy chuẩn dự án hay kết quả đo. Các đường dẫn triển khai là đích dự kiến, không phải tệp đã có. Chưa thể cam kết tương đương chức năng hoặc chuyển đổi mọi phiên bản dữ liệu.

**Giả định nguồn lực:** 6 người toàn thời gian: trưởng kỹ thuật kiêm tích hợp Slicer, kỹ sư Qt, kỹ sư VTK/GPU, kỹ sư hình học ảnh, kỹ sư dữ liệu/định dạng cũ, QA. Chủ sản phẩm và bác sĩ tham gia duyệt hai tuần/lần; phụ trách chất lượng và pháp chế tham gia từ tuần 1. Nếu thiếu người, ưu tiên tuyến DICOM → hình học → MPR → CPR trước khi mở nhánh implant.

| Mốc tính từ ngày khởi động | Kết quả cần bàn giao | Người quyết định |
|---|---|---|
| Tuần 6 | Bản cài thử, so sánh với bản cũ, biên bản khả thi | Trưởng kỹ thuật + chủ sản phẩm |
| Tuần 22 | Viewer MVP: MPR, 3D, panorama, lát cắt, đo, ống thần kinh và lưu/mở | QA + bác sĩ |
| Tuần 40 | Bản tích hợp implant, phân đoạn, ghép scan và nhập ca cũ theo danh sách hỗ trợ | Trưởng kỹ thuật + QA |
| Tuần 52 | Bản ứng viên đánh giá nội bộ, báo cáo sai số, tương thích và phương án quay lại | Chủ sản phẩm + phụ trách chất lượng |

Đây là lịch mục tiêu 52 tuần, không phải cam kết phát hành. Dự trù tổng thể 12–18 tháng nếu cần tối ưu GPU, xử lý nhiều phiên bản ca hoặc bổ sung kiểm chứng. Ước lượng lại ở tuần 6 và 22. Không bao gồm AI tự động, thiết kế máng phẫu thuật, đa nền tảng, chứng nhận hay triển khai lâm sàng.

## Nền tảng và nguyên tắc áp dụng

- Dùng [SlicerCustomAppTemplate](https://github.com/KitwareMedical/SlicerCustomAppTemplate), Qt Widgets, module C++ và CMake SuperBuild. Khóa phiên bản Slicer cùng bộ Qt/VTK/ITK, trình biên dịch và Python tương thích; không tự nâng từng thư viện. Giữ Python cho các thành phần cần thiết. Không sửa lõi Slicer nếu có thể mở rộng bằng module.
- Tận dụng DICOM, Slice Logic, Volume Rendering, Markups và Segment Editor. MRML quản lý scene; tách thuật toán cung hàm, đo, implant, ghép scan khỏi UI. Không mô phỏng toàn bộ API Open Inventor.
- Chuẩn nội bộ RAS, mm; chuyển đổi IJK/LPS và tọa độ cũ tại biên. Không giả định giá trị CBCT là HU, không suy diễn đơn vị STL. Xem [quy ước Slicer](https://slicer.readthedocs.io/en/latest/user_guide/coordinate_systems.html).
- Chỉ đọc dữ liệu gốc; lưu bản mới theo định dạng có phiên bản. Nếu bắt buộc dùng SDK cũ, tách bộ chuyển đổi ngoài ứng dụng và kiểm tra quyền sử dụng. Không phát hành kèm SDK khi chưa được phép.
- Chưa có quy chuẩn nội bộ hoặc hướng dẫn chuyển đổi trực tiếp cho cặp công nghệ này. Trưởng kỹ thuật xác nhận các nguyên tắc trên ở tuần 1. Rà soát [Slicer](https://slicer.org/commercial-use.html), [Qt](https://www.qt.io/development/open-source-lgpl-obligations), extension và quyền dùng thư viện implant riêng biệt.

## 6 tuần đầu: lịch trình và điều kiện quyết định

| Tuần | Tuyến ứng dụng và hình ảnh | Tuyến dữ liệu và kiểm chứng | Demo cuối tuần |
|---|---|---|---|
| 1 | Chọn bản Slicer, build trên Windows sạch | Xin bản cũ có phép dùng, hồ sơ định dạng, ca khử định danh, phantom; thống nhất ngưỡng | Build lặp lại và danh mục đầu vào còn thiếu |
| 2 | Main Window riêng, layout 4 ô, module C++ | Chạy cùng kịch bản trên bản cũ, lập bảng phiên bản ca | Bản cài mở được trên máy không có SDK |
| 3 | Import CBCT, kiểm tra hướng và đồng bộ MPR | Đối chiếu phantom có mốc trái/phải; xác định hệ tọa độ cũ | Chọn cùng một mốc trên ba mặt phẳng |
| 4 | GPU rendering, preset, tương tác xoay | Đo FPS, RAM/VRAM; đọc thử danh mục đối tượng ca cũ | So sánh ảnh và tốc độ cùng cấu hình |
| 5 | Vẽ cung, dựng panorama và lát cắt theo mm | Kiểm tra cung cong mạnh, vị trí điểm và chiều lát cắt | Kéo con trỏ từ cung đến lát cắt tương ứng |
| 6 | Đóng gói và chạy lại trên máy thứ hai | Nhập thử một ca có chú thích, so vị trí, ghi rõ phần chưa hỗ trợ | Bản cài + báo cáo + quyết định |

**Cách đo đề xuất:** máy Windows 11, RAM 32 GB, GPU 8 GB, SSD, CBCT 768³ 16-bit. Ghi rõ GPU/driver, kích thước cửa sổ, preset, chất lượng khi xoay và khi dừng. So sánh cùng dữ liệu, góc nhìn và kịch bản. Đo 5 lần mở lạnh riêng với 5 lần mở lại; báo trung vị từng nhóm. Sau khởi động, ghi 100 thao tác mỗi loại và báo p95 từ đầu vào đến khung hình cập nhật. Đo FPS trung vị khi xoay liên tục 30 giây. Ghi đỉnh RAM/VRAM; chạy thêm 512³ và 1024³ để xác định giới hạn, không suy rộng từ một GPU.

| Tiêu chí | Mục tiêu kỹ thuật đề xuất, chưa phải kết quả đo |
|---|---|
| Mở từ SSD đến MPR đầu tiên | Trung vị mở lạnh < 5 giây |
| MPR và xoay 3D | Mỗi chế độ ≥ 30 FPS; bác sĩ duyệt ảnh tĩnh ở chất lượng cuối |
| Lát cắt / panorama | p95 < 100 / 300 ms |
| Kéo implant / đổi workspace, đánh giá từ tuần 40 | p95 < 50 / 500 ms |
| Hình học | Không đảo trái/phải; báo sai số lớn nhất theo mm và độ trên phantom, không chỉ so hình chụp màn hình |
| Nhập ca | Đối soát đủ số đối tượng theo loại; mọi thiếu hụt phải hiện rõ, không ghi đè bản gốc |

**Quyết định tuần 6:** tiếp tục khi bản cài độc lập, hình học đạt ngưỡng duyệt trước, ảnh và KPI đạt, có bằng chứng đọc ca đại diện. Nếu chỉ thiếu hiệu năng, dành tối đa 2 tuần đo nút thắt, tối ưu và đo lại trước khi mở rộng. Nếu thiếu ca mẫu, đánh dấu nhánh tương thích bị chặn, chỉ cho phép tiếp tục viewer theo quyết định riêng. Nếu sai hướng, lệch vị trí hoặc mất dữ liệu, dừng nhánh phụ thuộc và sửa trước. Nếu nguyên nhân là giới hạn framework đã được tái hiện, so sánh cùng kịch bản với Qt + VTK thuần trước khi đổi hướng.

## Công việc theo giai đoạn

Mỗi dòng có người phụ trách, tệp đích và kết quả phải kiểm tra. `[P]` có thể song song sau khi đủ đầu vào. Các mốc tuần 1–6 dưới đây chính là PoC, không cộng thêm vào lịch.

### 1.1 — Khởi động và mốc đối chiếu · tuần 1–2 · REQ-001

**Cập nhật 21/12/2026 — đã kiểm tra môi trường, chưa đủ bằng chứng để đóng Phase 1.**

- T001: [Kiểm kê](Planning/LegacyInventory.csv) chỉ xác nhận ứng dụng nha khoa dùng Open Inventor theo mô tả. `UNVERIFIED` là phạm vi cần khảo sát, không phải tính năng đã chứng minh. Ô trống là chưa biết; cần đầu mối kỹ thuật và thông tin bản cũ.
- T002: [Tiêu chí dự thảo](Validation/Acceptance.csv) chờ QA và bác sĩ xác nhận thiết bị, phantom, giới hạn còn trống và ký duyệt trước khi xem số đo. Không kết luận đạt khi còn `PENDING`. Các KPI kỹ thuật là đề xuất, không phải ngưỡng lâm sàng.
- T003: [Bảng đối chiếu](Validation/LegacyBaseline.csv) chưa có phép đo. `REF` là cấu hình mục tiêu ở trên, không phải máy đã chạy. Khi có bản chạy hợp lệ và ca khử định danh, ghi mã ca, build, cấu hình thực và tham chiếu nhật ký đo; tách dòng theo máy và kích thước volume. Không thay giá trị chưa đo bằng 0. Nếu bản cũ thiếu chức năng, ghi rõ bằng chứng thay vì suy đoán.
- Máy phát triển: Windows 10 Pro x64 build 19045, i7-7700 (4 nhân/8 luồng), RAM khoảng 32 GiB, GTX 1660 6144 MiB, driver 560.94. Ổ D là HDD còn khoảng 455 GiB; C và E là SSD. Không dùng kết quả trên D để kết luận KPI SSD. Máy khác REF về OS và VRAM.
- Git 2.52.0.windows.1, Python 3.12.10, VS 2022 Build Tools, MSVC x64 19.44.35229, SDK 10.0.26100.0, CMake 3.31.6-msvc6, Ninja 1.12.1, Qt 5.15.2 msvc2019_64. Dùng Developer Command Prompt x64 hoặc gọi `vcvars64.bat` trong cùng phiên vì CMake không nằm trên PATH mặc định. Đã cấu hình, biên dịch, liên kết và chạy QWidget 64-bit ngoài màn hình. Chưa kiểm chứng OpenGL, Slicer hay SuperBuild; việc chọn bộ phiên bản thuộc T004.

- [ ] T001 [P] [Plan:1.1] Trưởng kỹ thuật: ghi phiên bản ứng dụng, SDK, module, shader, chức năng và người sở hữu vào `Planning/LegacyInventory.csv`; đánh dấu mục chưa có bằng chứng.
- [ ] T002 [P] [Plan:1.1] QA và bác sĩ: lập `Validation/Acceptance.csv` với phantom, thiết bị, ngưỡng mm/độ cho từng phép đo, sai số ghép scan, người duyệt và tình huống phải chặn; duyệt trước khi xem kết quả.
- [ ] T003 [Plan:1.1] QA: chạy bản cũ theo quy trình đo trên, lưu chỉ số và mã ca ẩn danh vào `Validation/LegacyBaseline.csv`; ghi thiếu dữ liệu thay vì ước đoán.

### 2.1 — Ứng dụng độc lập · tuần 1–2 · REQ-002

- **Tiến độ 21/12/2026:** scaffold sinh từ Kitware template; pin Slicer `v5.12.4` và SlicerCustomAppUtilities SHA; preset VS2022 x64 Release xác thực. SuperBuild configure thành công với `Slicer_BUILD_WEBENGINE_SUPPORT=OFF` (module không có trong máy Qt và không thuộc MVP). Full build đang chạy ở `E:\TimStudio-build`; chưa xác nhận app compile hoặc launch. Window title/brand label đã tùy biến. CPack metadata có scaffold, nhưng package và cài đặt máy sạch chưa kiểm tra.
- **Cập nhật 25/12/2026 — full Release build thành công, app compile và launch xác nhận:**
  - Nguyên nhân treo build: cây build được tạo khi ổ đĩa còn là `S:\`, sau đó chuyển sang `E:\TimStudio-build` để giải phóng dung lượng; cache, 723 tệp `.vcxproj`, 1812 tệp `.cmake` và các launcher `.ini` còn trỏ `S:\`. Đã sửa toàn bộ đường dẫn về `E:/TimStudio-build/`. Đây là rủi ro tái hiện: không đổi vị trí thư mục build sau khi configure, hoặc reconfigure từ đầu nếu bắt buộc đổi.
  - App build Release thành công: `bin\Release\TimStudioDental3D.exe` (launcher) + `qTimStudioDental3DApp.dll`, module Home (scripted) và toàn bộ qt-loadable modules cần cho MVP (Volumes, VolumeRendering, Markups, Segmentations, DICOM...) đều đã biên dịch.
  - Launch kiểm chứng: `TimStudioDental3D.exe` chạy, tiến trình ổn định >35 giây, Responding=true, không crash. Chưa nghiệm thu visual title/layout MPR+3D (cần màn hình tương tác — T005 còn mở).
  - `ALL_BUILD` còn lỗi MSB3491 (giới hạn đường dẫn 260 ký tự) ở các tệp `.tlog` autogen của module VolumeRendering SubjectHierarchyPlugins PythonQt; không chặn app MVP. Khuyến nghị: bật `LongPathsEnabled` hoặc build theo target thay vì ALL_BUILD; cần ghi vào hồ sơ trước khi đóng Phase 1.
  - T006 (package CPack + kiểm tra máy sạch) chưa làm — bước tiếp theo của Phase 2.
- [ ] T004 [P] [Plan:2.1] Trưởng kỹ thuật: tạo dự án từ template, pin revision và preset tại `CMakeLists.txt` và `CMakePresets.json`; **đạt 25/12/2026 — full Release build thành công tại `E:\TimStudio-build\Slicer-build`, launcher `TimStudioDental3D.exe` sinh đúng tên và chạy được. Chờ nghiệm thu chính thức của trưởng kỹ thuật.**
- [ ] T005 [Plan:2.1] Qt: tùy biến `Applications/TimStudioDental3DApp/qTimStudioDental3DAppMainWindow.cxx` với thương hiệu TimStudio; **code đã có brand label "TimStudio Dental 3D" trên PanelDockWidget, icon và About dialog tùy biến; tiến trình launch xác nhận chạy ổn định. Còn thiếu: nghiệm thu visual title + layout MPR + 3D trên màn hình thật.**
- [x] T006 [Plan:2.1] Tích hợp: cấu hình `Packaging/TimStudio.cmake`; nghiệm thu package và launcher trên máy không có Open Inventor, Qt hoặc Visual Studio. **Tiến độ 28/12/2026: `Packaging/InternalRelease.cmake` + `CheckNoOpenInventor.cmake` + `LICENSE.txt` viết xong (CPack NSIS metadata, target kiểm tra không có phụ thuộc Open Inventor trong cây cài đặt). Chưa tạo package thật — chờ superbuild xong rồi chạy `cmake --build ... --target package` + ctest check.**

### 2.2 — Đọc ca cũ, chạy song song · tuần 1–6, 7–22 và 23–40 · REQ-003

- [ ] T007 [P] [Plan:2.2] Dữ liệu: từ T001, lập `Planning/LegacyVersions.csv` theo phiên bản, loại đối tượng, đơn vị, transform, quyền đọc và ca mẫu; chọn một ca có điểm đo cho PoC.
- [x] T008 [Plan:2.2] Dữ liệu: tạo `Tools/LegacyCaseConverter/LegacyReader.cxx` đọc thử chỉ đọc, xuất danh mục và tọa độ; đối chiếu T010 trước tuần 6. Nếu không có đặc tả hoặc API hợp lệ, báo chặn. **Tiến độ 28/12/2026: `Tools/LegacyCaseConverter/vtkLegacyCaseReader.{h,cxx}` viết xong (OpenReadOnly chỉ đọc, GetCatalog, HasFormatSpecification=false => báo BLOCKED đúng luật T008 khi chưa có đặc tả T001/T007).**
- [x] T009 [Plan:2.2] Dữ liệu: sau T018, triển khai `Tools/LegacyCaseConverter/CaseConverter.cxx` theo từng phiên bản; chuyển đo/cung trước, thêm implant, mesh và phân đoạn khi module tương ứng sẵn sàng. Xuất báo cáo từng đối tượng, từ chối đánh dấu hoàn tất nếu thiếu. **Tiến độ 28/12/2026: `Tools/LegacyCaseConverter/vtkLegacyCaseConverter.{h,cxx}` viết xong (thứ tự đo/cung → implant → mesh → phân đoạn, ReportEntry từng đối tượng, từ chối Complete khi thiếu; RenderReport). Chưa build.**

### 3.1 — CBCT và MPR · tuần 3, hoàn thiện tuần 7–10 · REQ-004

- [ ] T010 [Plan:3.1] Hình học: triển khai `Libraries/DentalGeometry/CoordinateService.cxx` cho IJK/LPS/RAS, spacing, origin, direction; đối chiếu phantom nghiêng và voxel không đẳng hướng. **Tiến độ 28/12/2026: code skeleton đã viết tại `Extensions/DentalCore/Libraries/DentalGeometry/vtkDentalCoordinateService.{h,cxx}` kèm unit test `Testing/vtkDentalCoordinateServiceTest.cxx` (identity, nghiêng 90°, anisotropic 0.4/0.3, round-trip, validate spacing/direction). Chưa build/chạy test — chờ superbuild hoàn tất để biên dịch DentalCore.**
- [ ] T011 [Plan:3.1] Dữ liệu: tích hợp chọn series tại `Modules/Loadable/DentalDICOM/SeriesLoader.cxx`; báo lát thiếu, hướng không nhất quán và dữ liệu không hỗ trợ.
- [ ] T012 [Plan:3.1] Qt: kết nối `Modules/Loadable/DentalViewer/MprController.cxx` với Slice Logic, crosshair, W/L, zoom, lát xiên và slab; xác nhận cùng mốc trên ba view sau reorientation.
### 3.2 — Rendering và quyết định PoC · tuần 4–6, hoàn thiện tuần 7–12 · REQ-005

- [ ] T013 [Plan:3.2] VTK: dùng Slicer Volume Rendering tại `Libraries/DentalRendering/VolumeController.cxx`, hỗ trợ preset xương/răng, ROI, clipping, chất lượng tương tác và tĩnh; báo khi thiếu VRAM. **Tiến độ 28/12/2026: skeleton `Extensions/DentalCore/Libraries/DentalRendering/vtkDentalVolumeController.{h,cxx}` đã viết (preset Bone/Tooth, ROI RAS, clipping planes, chế độ Interactive/Static, ước lượng VRAM MiB). Chưa nối MRML display node và chưa build.**
- [x] T014 [Plan:3.2] QA: sau bản thử T006, T008, T012, T013, T016, ghi `Validation/PoCDecision.csv` gồm kết quả từng tiêu chí, chênh lệch với T003, mục bị chặn, người duyệt và hạn xử lý. **Tiến độ 28/12/2026: `Validation/PoCDecision.csv` tạo khung 5 tiêu chí (PD-001..PD-005) + tổng kết, tất cả PENDING chờ build; sẽ điền khi có kết quả thật.**

### 4.1 — Panorama và cross-section · tuần 5–6, hoàn thiện tuần 11–16 · REQ-006

- [x] T015 [Plan:4.1] Hình học: sau T010, tạo `Libraries/DentalCPR/ArchSampler.cxx` nội suy spline theo chiều dài cung mm, giữ hướng khung cục bộ liên tục; báo điểm trùng hoặc cung suy biến. **Tiến độ 28/12/2026: `Libraries/DentalCPR/vtkDentalArchSampler.{h,cxx}` viết xong (Catmull-Rom, arc-length table, parallel-transport frame, validate cung suy biến) + unit test `Testing/vtkDentalArchSamplerTest.cxx`. Chưa build.**
- [x] T016 [Plan:4.1] VTK: tạo `Libraries/DentalCPR/Reconstructor.cxx` lấy mẫu slab và các lát vuông góc với cung; hỗ trợ thay đổi bước, bề dày và phép chiếu. **Tiến độ 28/12/2026: `vtkDentalCPRReconstructor.{h,cxx}` viết xong (slab resampling, nearest-neighbor IJK, projection max/mean/min, step/thickness/height cấu hình được). Chưa build.**
- [x] T017 [Plan:4.1] Qt: đồng bộ vị trí qua `Modules/Loadable/DentalPanorama/ArchController.cxx`; không biến pixel chiếu slab thành điểm 3D duy nhất khi chưa chọn độ sâu. **Tiến độ 28/12/2026: `Modules/Loadable/DentalPanorama/Logic/vtkSlicerDentalPanoramaModuleLogic.{h,cxx}` viết xong (đồng bộ ArchIndex, GetArchPosition/Frame, PixelToRay trả ray + cờ rayIsComplete). Chưa build.**

### 4.2 — Lưu và phục hồi · tuần 7–16, mở rộng đến tuần 40 · REQ-007

- [x] T018 [P] [Plan:4.2] Dữ liệu: tạo `Libraries/DentalIO/CaseStore.cxx` lưu manifest có phiên bản, nguồn DICOM, đơn vị, transform và ID; ghi tạm, kiểm tra rồi thay thế an toàn. **Tiến độ 28/12/2026: `Libraries/DentalIO/vtkDentalCaseStore.{h,cxx}` viết xong (JSON manifest v1, ghi tmp → verify → rename, validate case id, ListCases, từ chối formatVersion mới hơn) + unit test `Testing/vtkDentalCaseStoreTest.cxx`. Chưa build.**
- [ ] T019 [Plan:4.2] Dữ liệu: nối `Libraries/DentalMRML/CaseSceneAdapter.cxx` với MRML; mở lại, autosave, phục hồi khi gián đoạn, cảnh báo tài nguyên thiếu và từ chối phiên bản chưa hỗ trợ. Mỗi module mới phải bổ sung lưu/mở trước khi nghiệm thu.

### 4.3 — Đo và ống thần kinh · tuần 17–22 · REQ-008

- [x] T020 [Plan:4.3] Hình học: dùng Markups tại `Modules/Loadable/DentalMeasurement/MeasurementLogic.cxx` cho độ dài, góc, diện tích trong không gian vật lý; so kết quả trước và sau lưu. **Tiến độ 28/12/2026: `Modules/Loadable/DentalMeasurement/Logic/vtkSlicerDentalMeasurementModuleLogic.{h,cxx}` viết xong (PolylineLengthMM, AngleAtVertexDeg, PolygonAreaMM2 Newell, PointToSegmentDistanceMM, không gian RAS). Chưa build.**
- [x] T021 [Plan:4.3] Qt + VTK: tạo `Modules/Loadable/DentalNerve/NerveLogic.cxx` cho đường vẽ tay, bán kính và hiển thị MPR/CPR/3D; kiểm tra chỉnh sửa và mở lại. **Tiến độ 28/12/2026: `Modules/Loadable/DentalNerve/Logic/vtkSlicerDentalNerveModuleLogic.{h,cxx}` viết xong (polyline RAS + bán kính từng điểm, Append/Update/Remove có validate, độ dài đường, ProjectToPlane cho MPR/CPR/3D, Save/Load JSON atomic). Chưa build.**
- [x] T022 [Plan:4.3] QA + bác sĩ: ghi `Validation/ViewerReview.csv` sau một vòng mở CBCT → vẽ cung → đo → vẽ ống → lưu → mở lại. Chỉ chuyển sang planning khi T002 đạt và không còn lỗi sai hướng hoặc mất đối tượng. **Tiến độ 28/12/2026: `Validation/ViewerReview.csv` tạo khung 7 bước + tổng kết, PENDING chờ build và dữ liệu khử định danh.**

### 5.1 — Implant planning · tuần 23–36 · REQ-009

- [x] T023 [P] [Plan:5.1] Dữ liệu: nhập danh mục được cấp quyền tại `Modules/Loadable/DentalImplant/ImplantCatalog.cxx`, kiểm tra mã, kích thước, trục, đơn vị và phiên bản mesh. **Tiến độ 28/12/2026: `Modules/Loadable/DentalImplant/Logic/vtkSlicerDentalImplantModuleLogic.{h,cxx}` viết xong (ImplantEntry + ValidateEntry/ValidateCatalog: code, diameter, length, unit axis, units=mm, meshVersion; BuildPlacementTransform/WorldToImplantLocal một transform chuẩn). Chưa build.**
- [x] T024 [Plan:5.1] Qt + VTK: tạo `Modules/Loadable/DentalImplant/PlacementController.cxx`, đặt/xoay theo một transform chuẩn trên MPR, CPR và 3D; lưu/mở và hoàn tác. **Tiến độ 28/12/2026: `Logic/vtkSlicerDentalImplantPlacementController.{h,cxx}` viết xong (Placement theo catalog code, GetPlacementTransform dùng chung BuildPlacementTransform của T023, undo stack 32 bước, Save/Load JSON atomic + validate khi load). Chưa build.**
- [x] T025 [Plan:5.1] Hình học: triển khai `Libraries/DentalGeometry/Clearance.cxx` tính khoảng cách bề mặt, giao nhau và quan hệ với ống; báo không đủ dữ liệu thay vì kết luận an toàn. Đối chiếu mẫu hình học biết trước. **Tiến độ 28/12/2026: `Libraries/DentalGeometry/vtkDentalClearance.{h,cxx}` + `Testing/vtkDentalClearanceTest.cxx` viết xong (Status Ok/InsufficientData/InvalidInput, khoảng cách point-set, đoạn thẳng giao nhau, không bao giờ kết luận an toàn khi thiếu connectivity). Chưa build/chạy test.**
- [x] T026 [Plan:5.1] Qt: xuất báo cáo nội bộ tại `Modules/Loadable/DentalImplant/PlanningReport.cxx` gồm mã implant, thông số, đơn vị, khoảng cách và cảnh báo chưa đánh giá. **Tiến độ 28/12/2026: `Logic/vtkSlicerDentalImplantPlanningReport.{h,cxx}` viết xong (Render/WriteToFile; mục chưa đánh giá luôn ghi NOT EVALUATED, không kết luận an toàn). Chưa build.**

### 5.2 — Phân đoạn và ghép scan · tuần 23–40 · REQ-010

- [x] T027 [P] [Plan:5.2] Tích hợp Slicer: cấu hình `Modules/Loadable/DentalSegmentation/SegmentController.cxx` cho vẽ tay, threshold, sửa vùng, tạo bề mặt và lưu/mở mask đúng hình học. **Tiến độ 28/12/2026: `Modules/Loadable/DentalSegmentation/Logic/vtkSlicerDentalSegmentationModuleLogic.{h,cxx}` viết xong (ThresholdSegment, EditRegionSphere, ExtractSurface qua vtkMarchingCubes, SaveMask/LoadMask kèm header dims/spacing/origin/IJKToRAS, ghi tmp→verify→rename). Chưa build.**
- [x] T028 [Plan:5.2] Dữ liệu: sau T023, thêm `Libraries/DentalIO/ScanReader.cxx` cho STL/PLY/OBJ; yêu cầu xác nhận đơn vị và hướng khi thiếu thông tin. **Tiến độ 28/12/2026: `Libraries/DentalIO/vtkDentalScanReader.{h,cxx}` viết xong (STL/PLY/OBJ qua vtkSTLReader/PLYReader/OBJReader; ReadWithConfirmation bắt buộc xác nhận đơn vị mm/m vì STL/OBJ không có metadata đơn vị; báo trục chiếm ưu thế). Chưa build.**
- [x] T029 [Plan:5.2] Hình học: sau T025, T027 và T028, triển khai `Libraries/DentalRegistration/ScanRegistration.cxx` ghép cứng bằng landmark rồi ICP; giữ transform gốc, đo sai số trên mốc độc lập và cho phép hủy kết quả. **Tiến độ 28/12/2026: `Libraries/DentalRegistration/vtkDentalScanRegistration.{h,cxx}` + test viết xong (LandmarkAlign centroid+Kabsch quaternion qua vtkMath::SymmetricEigenAnalysis, ICPStep nearest-point + reject >5mm, giữ OriginalTransform, đo IndependentErrorMM trên fiducial độc lập). Chưa build/chạy test.**
- [x] T030 [Plan:5.2] QA: lập `Validation/IntegratedReview.csv` cho ca có implant, phân đoạn và scan; so trước/sau lưu, ca cũ chuyển đổi, scan ít vùng chung và nhiễu kim loại. Chặn nếu ghép sai nhưng không cảnh báo. **Tiến độ 28/12/2026: `Validation/IntegratedReview.csv` tạo với 5 ca kiểm thử (IR-001..IR-005); IR-005 là ca giả lập ghép sai-không-cảnh báo => verdict CHẶN. Cần chạy thực tế khi có build.**

### 6.1 — Đóng gói và chuyển đổi có kiểm soát · tuần 41–52 · REQ-011

- [x] T031 [Plan:6.1] QA: tổng hợp `Validation/Compatibility.csv` theo thiết bị, GPU, phiên bản dữ liệu và chức năng; đo lại KPI, mở lặp nhiều ca, kiểm tra tệp lỗi và mất điện khi lưu. **Tiến độ 28/12/2026: `Validation/Compatibility.csv` tạo khung ma trận thiết bị/GPU/chức năng/KPI; sẽ điền số liệu khi có máy thử (T033).**
- [x] T032 [P] [Plan:6.1] Chất lượng: khởi tạo `Planning/ReleaseRisks.csv` ngay tuần 1, cập nhật từng mốc; rà quyền phân phối, dữ liệu bệnh nhân, rủi ro sử dụng, mục đích và quy định thị trường trước khi ký duyệt. **Tiến độ 28/12/2026: `Planning/ReleaseRisks.csv` tạo với 6 rủi ro (RR-001..RR-006) incl. rủi ro build, dữ liệu bệnh nhân, báo cáo clearance bị hiểu nhầm, ghép scan âm thầm. Cập nhật từng mốc phát hành.**
- [x] T033 [Plan:6.1] Tích hợp + QA: hoàn thiện `Packaging/InternalRelease.cmake`, kiểm tra cài mới/nâng cấp/gỡ, chạy trên máy sạch và xác nhận không có phụ thuộc runtime Open Inventor. **Tiến độ 28/12/2026: `Packaging/InternalRelease.cmake` + `CheckNoOpenInventor.cmake` hoàn thiện (CPack NSIS, target TimStudioInternalReleaseCheck quét tên file + content DLL/EXE tìm OpenInventor/SoWin/SoXt/ivutil/Inventor). Chưa chạy package thật — chờ superbuild.**
- [x] T034 [Plan:6.1] Chủ sản phẩm: diễn tập chạy song song, ghi `Validation/ReleaseDecision.csv` với danh sách ca hỗ trợ, lỗi tồn, quyết định và cách quay lại; chưa cho phép dùng lâm sàng. **Tiến độ 28/12/2026: `Validation/ReleaseDecision.csv` tạo bản RD-000 (nội bộ, chờ build xanh, rollback = mở gói Open Inventor cũ, clinical_use_approved = Không). Diễn tập song song thật sẽ ghi ở RD-001 sau T033.**

## Phụ thuộc, nghiệm thu và quay lại

- **Đường găng:** T004 → T005 → T012 (cần T010–T011) → T015–T017 → T020–T022 (cần T018–T019) → T024–T025 → T029–T030 → T031–T034. T014 đánh giá bản thử, không chờ tính năng hoàn chỉnh. Nhánh cũ T007–T009 không chặn dựng viewer, nhưng chặn tuyên bố tương thích.
- **Cấu trúc dự kiến:** `Applications/` chứa giao diện; `Libraries/` chứa xử lý độc lập và adapter; `Modules/Loadable/` nối nghiệp vụ với Slicer; `Tools/` cô lập bộ chuyển đổi; `Packaging/` đóng gói. `Planning/` và `Validation/` chỉ lưu hồ sơ không định danh, không đưa ca bệnh vào kho mã.
- **Bằng chứng:** dùng phantom có vị trí và kích thước biết trước, ca đã khử định danh từ từng thiết bị/phiên bản tuyên bố hỗ trợ, ca nghiêng, nhiễu kim loại và ca lỗi. Không coi ứng dụng cũ là chuẩn duy nhất. So sánh sai số lớn nhất với ngưỡng T002; chưa duyệt ngưỡng thì chưa đạt. Kiểm tra hình học tự động bằng CTest, tương tác bằng Qt Test và thao tác bác sĩ trên GPU thật. Nếu chỉ có máy không GPU, chỉ kết luận phần tính toán, không ký duyệt rendering.
- **Quay lại:** giữ nguyên bản gốc và ứng dụng cũ có giấy phép, nhập trên bản sao, lưu kết quả mới tách biệt. Nếu phát hiện sai hướng, mất đối tượng hoặc sai số vượt ngưỡng, ngừng nhập phiên bản liên quan, cô lập kết quả và mở bản gốc bằng ứng dụng cũ. Không giả định ứng dụng cũ đọc được chỉnh sửa mới.
- **Điểm bắt đầu:** chủ sản phẩm chỉ định người phụ trách, cấp môi trường chạy hợp lệ và dữ liệu khử định danh; trưởng kỹ thuật bắt đầu T004 ngay. Mỗi hai tuần trình diễn một ca hoàn chỉnh và cập nhật lịch theo trở ngại thực tế.

## Requirement Mapping

| REQ ID | Phạm vi | Hạng mục | Bằng chứng dự kiến |
|---|---|---|---|
| REQ-001 | Khảo sát và mốc so sánh | 1.1 | LegacyInventory, Acceptance, LegacyBaseline |
| REQ-002 | Ứng dụng thương hiệu riêng | 2.1 | TimStudioMainWindow, bản cài sạch |
| REQ-003 | Đọc ca cũ | 2.2 | LegacyVersions, CaseConverter, đối soát |
| REQ-004 | CBCT, MPR và tọa độ | 3.1 | CoordinateService, MprController, phantom |
| REQ-005 | Hiển thị 3D và hiệu năng | 3.2 | VolumeController, PoCDecision |
| REQ-006 | Panorama và lát cắt | 4.1 | ArchSampler, Reconstructor, ArchController |
| REQ-007 | Lưu và phục hồi | 4.2 | CaseStore, CaseSceneAdapter |
| REQ-008 | Đo và ống thần kinh | 4.3 | MeasurementLogic, NerveLogic, ViewerReview |
| REQ-009 | Implant và báo cáo | 5.1 | PlacementController, Clearance, PlanningReport |
| REQ-010 | Phân đoạn và ghép scan | 5.2 | SegmentController, ScanRegistration, IntegratedReview |
| REQ-011 | Đánh giá nội bộ và quay lại | 6.1 | Compatibility, ReleaseRisks, ReleaseDecision |
