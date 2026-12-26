# Hệ Thống Phân Loại Độ Chín Và Đánh Giá Chất Lượng Cà Chua Không Phá Hủy Trong Buồng Đo 3D Chuẩn Hóa

- **Họ và tên:** Nguyễn Thị Hà
- **MSV:** 23001602
- **Giảng viên hướng dẫn:** Nguyễn Anh Tuấn

**Liên kết nhanh:**
- **Video Demo thực tế:** [Xem trên YouTube](https://youtube.com/shorts/UTr2bRXXvos)
- **Notebook huấn luyện mô hình (Decision Tree):** [Xem trên Google Colab](https://colab.research.google.com/drive/13idkOmjbYc2gyMCwfulDKq1dlNHVGOjG?hl=vi#scrollTo=wCJVlwJFTLlA)
- **Dữ liệu khảo sát thực nghiệm:** `datacsv/datacachua.csv`
- **Cấu hình Node-RED Flow:** `flows.json`

---

## 1. Đặt vấn đề (Problem Statement)

### Nhu cầu thực tế
Trong nông nghiệp và chuỗi bảo quản sau thu hoạch, việc phân loại độ chín cà chua thủ công bằng mắt thường dễ bị ảnh hưởng bởi ánh sáng môi trường, cảm quan người phân loại và tốn nhiều nhân công. Ngoài ra, phương pháp cắt/đo trực tiếp gây hư hỏng nông sản. Do đó, cần một giải pháp **không phá hủy (non-destructive)** giúp:
- **Đánh giá khách quan, chính xác:** Kết hợp đồng thời đặc trưng màu sắc vỏ và mùi chín (hợp chất hữu cơ bay hơi TVOC / eCO2) bên trong buồng đo 3D kín chuẩn hóa ánh sáng.
- **Giám sát thời gian thực (IoT):** Tự động gửi thông số môi trường và trạng thái phân loại lên Dashboard từ xa qua giao thức MQTT.
- **Tiết kiệm chi phí:** Sử dụng linh kiện phổ thông, dễ tiếp cận (ESP32, TCS34725, SGP30, BME280) và nhúng trực tiếp mô hình Machine Learning gọn nhẹ ngay trên vi điều khiển.

---

## 2. Nội dung chính (Main Content)

### 2.1. Phần cứng (Hardware)
- **Vi điều khiển trung tâm:** ESP32 DevKit
- **Cảm biến màu sắc:** TCS34725 (giao tiếp I2C) — đo giá trị R, G, B, Clear và tính tỉ lệ R/G.
- **Cảm biến khí (mùi chín):** SGP30 (giao tiếp I2C) — đo nồng độ TVOC (ppb) và eCO2 (ppm).
- **Cảm biến môi trường:** BME280 (giao tiếp I2C) — đo nhiệt độ (°C), độ ẩm (%), áp suất.
- **Cơ cấu phụ trợ:**
  - 1 x Đèn LED chiếu sáng buồng đo (GPIO 2) giúp ổn định nguồn sáng cho cảm biến màu.
  - 1 x Quạt thông gió mini (nguồn 5V VIN) giúp đối lưu không khí trong buồng đo cho cảm biến SGP30.

### 2.2. Phần mềm & Nền tảng (Software)
- **Môi trường lập trình nhúng:** PlatformIO (VS Code)
- **Giao thức truyền thông:** MQTT (Broker: `broker.hivemq.com`)
- **Giao diện giám sát:** Node-RED Dashboard (`http://127.0.0.1:1880/ui`) — file cấu hình `flows.json`
- **Huấn luyện mô hình ML:** Python (Scikit-learn — thuật toán **Decision Tree**) trên Google Colab.

### 2.3. Nguyên lý hoạt động (Concept)
Hệ thống được triển khai theo **2 giai đoạn tách biệt**:
1. **Giai đoạn 1 — Khảo sát & Thu thập dữ liệu (Offline):** Sử dụng trang web nội bộ `src/khao_sat_ca_chua.html` để theo dõi thông số cảm biến theo thời gian thực, gán nhãn thủ công (`Xanh`, `Uong`, `Chin`) và xuất file dữ liệu `datacsv/datacachua.csv`. Sau đó dữ liệu được đưa lên Google Colab để huấn luyện mô hình Decision Tree (đạt độ chính xác **92.31%**) và xuất thành tập luật `if-else`.
2. **Giai đoạn 2 — Vận hành & Phân loại thực tế (Real-time):** ESP32 đọc dữ liệu từ 3 cảm biến I2C, xử lý phân loại ngay trên vi điều khiển bằng luật Decision Tree đã nhúng (trả về `Nen`, `Xanh`, `Uong`, `Chin`), đóng gói JSON gửi qua MQTT lên `broker.hivemq.com` để Node-RED Dashboard hiển thị.

---

## 3. Sơ đồ khối & Lưu đồ thuật toán

### 3.1. Sơ đồ khối hệ thống (Mermaid)
```mermaid
flowchart TB
    subgraph P1 ["GIAI ĐOẠN 1: KHẢO SÁT & HUẤN LUYỆN MÔ HÌNH (OFFLINE)"]
        direction LR
        A1["Buồng đo 3D<br/>TCS34725 + SGP30 + BME280"] --> A2["Web khảo sát<br/>(khao_sat_ca_chua.html)"]
        A2 --> A3["Xuất dữ liệu<br/>(datacsv/datacachua.csv)"]
        A3 --> A4["Train Decision Tree<br/>(Google Colab / Python)"]
        A4 --> A5["Xuất luật if-else<br/>nhúng vào ESP32"]
    end

    subgraph P2 ["GIAI ĐOẠN 2: HỆ THỐNG PHÂN LOẠI THỰC TẾ (REAL-TIME)"]
        direction LR
        subgraph SENS ["Khối cảm biến (I2C)"]
            S1["TCS34725<br/>(R/G/B, Clear)"]
            S2["SGP30<br/>(TVOC, eCO2)"]
            S3["BME280<br/>(Nhiệt độ, Độ ẩm)"]
        end

        subgraph CTRL ["Khối xử lý (ESP32)"]
            C1["Đọc & Tiền xử lý"] --> C2["Thuật toán Decision Tree<br/>(Nen | Xanh | Uong | Chin)"]
            C2 --> C3["MQTT Client (Wi-Fi)"]
        end

        B["MQTT Broker<br/>broker.hivemq.com"]

        subgraph UI ["Khối giám sát (Node-RED)"]
            U1["Node-RED Flow (flows.json)"] --> U2["Dashboard Web UI<br/>(Kết quả & Thông số)"]
        end

        SENS --> C1
        C3 --> B
        B --> U1
    end

    A5 -.->|"Nạp firmware (PlatformIO)"| CTRL
```

### 3.2. Lưu đồ thuật toán trên ESP32 (Mermaid)
```mermaid
flowchart TD
    Start(["Bắt đầu"]) --> Init["Khởi tạo I2C (TCS34725, SGP30, BME280)<br/>Bật LED (GPIO 2), kết nối Wi-Fi & MQTT"]
    Init --> Read["Đọc dữ liệu cảm biến:<br/>R/G ratio, TVOC, eCO2, Nhiệt độ, Độ ẩm"]
    Read --> CheckEmpty{"TVOC <= 0?"}
    CheckEmpty -- "Có" --> Nen["Trạng thái: Nen (Buồng trống)"]
    CheckEmpty -- "Không" --> DT["Chạy luật Decision Tree (if-else)<br/>trên R/G ratio, TVOC, eCO2"]
    DT --> Class["Kết quả phân loại:<br/>Xanh / Uong / Chin"]
    Nen --> Pub["Đóng gói JSON & Publish lên MQTT Broker"]
    Class --> Pub
    Pub --> Wait["Chờ chu kỳ đọc tiếp theo"]
    Wait --> Read
```

### 3.3. Sơ đồ khối tổng quan (Hình ảnh)
![Sơ đồ khối hệ thống](images/so_do_khoi.png)

---

## 4. Bảng nối chân phần cứng (Pin Diagram / Connection Table)

Tất cả 3 cảm biến giao tiếp với ESP32 qua bus **I2C** chung:

| Thiết bị | Chân thiết bị | Chân ESP32 | Chức năng |
| :--- | :---: | :---: | :--- |
| **TCS34725** | VCC / GND | 3.3V / GND | Cấp nguồn |
| | SDA / SCL | GPIO 21 / GPIO 22 | Bus I2C (Màu sắc) |
| **SGP30** | VCC / GND | 3.3V / GND | Cấp nguồn |
| | SDA / SCL | GPIO 21 / GPIO 22 | Bus I2C (Khí TVOC, eCO2) |
| **BME280** | VCC / GND | 3.3V / GND | Cấp nguồn |
| | SDA / SCL | GPIO 21 / GPIO 22 | Bus I2C (Nhiệt độ, Độ ẩm) |
| **Đèn LED buồng đo** | Anode (+) | GPIO 2 | Chiếu sáng ổn định buồng đo |
| **Quạt mini 5V** | VCC / GND | 5V (VIN) / GND | Đối lưu không khí trong buồng |

---

## 5. Kết quả thực nghiệm (Results)

### 5.1. Giai đoạn 1: Khảo sát & Thu thập dữ liệu (Offline)
![Giao diện khảo sát thời gian thực](images/web_khao_sat_bieu_do.jpg)
![Bảng ghi nhận dữ liệu khảo sát](images/web_khao_sat_du_lieu.jpg)

### 5.2. Giai đoạn 2: Node-RED Flow & Dashboard (Real-time)
![Node-RED Flow](images/nodered_flow.jpg)
![Node-RED Dashboard](images/nodered_dashboard.jpg)

### 5.3. Mô hình phần cứng thực tế
![Mạch ESP32 DevKit và breadboard](images/esp32_breadboard.jpg)
![Cảm biến BME280 và SGP30](images/bme280_sgp30.jpg)
![Cảm biến TCS34725 và quạt đối lưu 5V](images/tcs34725_quat_5v.jpg)

---

## 6. Cấu trúc thư mục dự án
```text
Test-cambien/
├── datacsv/
│   └── datacachua.csv          # Dữ liệu khảo sát dùng huấn luyện mô hình Decision Tree
├── images/                     # 8 hình ảnh sơ đồ, giao diện & phần cứng thực tế
├── lib/                        # Các thư viện phụ trợ
├── src/
│   ├── main.cpp                # Mã nguồn chính nạp cho ESP32 (PlatformIO)
│   └── khao_sat_ca_chua.html   # Giao diện web khảo sát & xuất dữ liệu (Offline)
├── flows.json                  # File cấu hình Node-RED Flow & Dashboard
└── README.md                   # Tài liệu hướng dẫn và báo cáo dự án
```

---

## 7. Hướng dẫn cài đặt và chạy thử
1. **Nạp code cho ESP32:** Mở thư mục `Test-cambien` bằng VS Code (cài PlatformIO), cập nhật thông tin Wi-Fi trong `src/main.cpp` rồi nhấn **Upload**.
2. **Chạy Node-RED Dashboard:**
   - Mở Terminal / Command Prompt và gõ lệnh `node-red`.
   - Truy cập `http://127.0.0.1:1880` → nhấn biểu tượng **Menu (`≡`) → Import** → chọn file **`flows.json`** trong thư mục dự án.
   - Nhấn nút **Deploy**, sau đó mở giao diện giám sát tại `http://127.0.0.1:1880/ui`.

---

## 8. Khó khăn gặp phải & Cách khắc phục

Trong quá trình thiết kế và triển khai hệ thống, một số vấn đề kỹ thuật đã phát sinh và được xử lý như sau:
- **Nhận diện sai khi buồng đo trống:** Ban đầu mô hình Decision Tree đôi khi phân loại nhầm trạng thái nền (không có cà chua) thành các nhãn chín/xanh do nhiễu cảm biến. *Cách khắc phục:* Bổ sung điều kiện lọc ngưỡng `TVOC <= 0` trước khi đưa dữ liệu vào cây quyết định để nhận diện chính xác trạng thái `Nen`.
- **Sai số đo màu sắc do ánh sáng môi trường:** Cảm biến **TCS34725** rất nhạy với cường độ sáng bên ngoài và khoảng cách đặt mẫu. *Cách khắc phục:* Thiết kế buồng đo 3D kín, cố định vị trí đặt quả và tích hợp thêm đèn LED chiếu sáng (GPIO 2) giúp ổn định nguồn sáng khi đo.
- **Độ trễ và nhiễu nền của cảm biến khí SGP30:** Cảm biến **SGP30** cần thời gian khởi động (baseline) và không khí trong buồng dễ bị tù đọng sau khi đo quả trước. *Cách khắc phục:* Lắp đặt quạt thông gió mini 5V giúp đối lưu và làm sạch không khí trong buồng đo giữa các lần lấy mẫu.

---

## 9. Kết luận, Hạn chế & Hướng phát triển

### Kết luận
Hệ thống đã hoạt động ổn định theo đúng luồng **Phần cứng (ESP32 + Cảm biến I2C) → MQTT (`broker.hivemq.com`) → Node-RED Dashboard**. Mô hình Decision Tree nhúng trực tiếp trên vi điều khiển đạt độ chính xác **92.31%** trên tập dữ liệu huấn luyện, cho phép giám sát và phân loại độ chín cà chua không phá hủy theo thời gian thực.

### Hạn chế của hệ thống
- **Giới hạn về dữ liệu & mô hình:** Số lượng mẫu thu thập còn hạn chế nên mô hình Decision Tree dễ xảy ra hiện tượng *overfitting* (học vẹt) khi thử nghiệm với mẫu quả mới có kích thước, giống cà chua hoặc điều kiện môi trường khác biệt.
- **Chưa tự động hóa hoàn toàn cơ cấu chấp hành:** Quạt đối lưu 5V hiện đang cấp nguồn trực tiếp (VIN), chưa hỗ trợ bật/tắt tự động theo chu kỳ đo hoặc điều khiển từ xa trên Dashboard.
- **Độ nhạy cảm biến theo môi trường:** Cảm biến SGP30 vẫn có thể bị ảnh hưởng nhẹ bởi độ ẩm cao trong buồng đo kín hoặc mùi lẫn từ môi trường xung quanh khi mở nắp buồng.

### Hướng phát triển
- Thu thập thêm dữ liệu đa dạng hơn (nhiều giống cà chua, nhiều điều kiện nhiệt độ/độ ẩm) để tăng độ tổng quát hóa, đồng thời thử nghiệm các thuật toán nâng cao hơn như **Random Forest**.
- Bổ sung module **Relay / MOSFET** điều khiển quạt đối lưu và đèn LED qua chân GPIO để có thể bật/tắt tự động hoặc điều khiển trực tiếp từ **Node-RED Dashboard**.
- Tích hợp thêm cảnh báo bất thường và lưu trữ lịch sử dữ liệu tự động lên cơ sở dữ liệu (Google Sheets / InfluxDB) để phục vụ theo dõi dài hạn.
