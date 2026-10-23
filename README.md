# RTOS Power Monitor

Đồ án môn học thuộc học phần Hệ điều hành nhúng thời gian thực (RTOS), xây dựng hệ thống đo và giám sát điện năng tiêu thụ theo thời gian thực, hiển thị dữ liệu qua màn hình LCD và ứng dụng di động sử dụng nền tảng Blynk.

## Tính năng chính

-   Đo dòng điện và công suất tiêu thụ từ thiết bị điện
-   Hiển thị dữ liệu thời gian thực trên màn hình LCD
-   Gửi dữ liệu lên ứng dụng di động thông qua Blynk qua WiFi
-   Sử dụng FreeRTOS để quản lý đa nhiệm (nhiều tác vụ chạy song song)

## Công nghệ sử dụng

-   **FreeRTOS** (real-time task management)
-   **LCD 16x2 I2C**
-   **Blynk App**
-   **WiFi Module** (ESP32)
-   **Cảm biến dòng điện** (UART PZEM-004T và cảm biến dòng PZCT 02)

## Sơ đồ mạch

![Sơ đồ mạch](./circuit-diagram.jpg)

## Ảnh thực tế

![Ảnh thực tế](./demo-image.png)

## 🎥 Video demo

📂 Video nằm trong thư mục dự án: [demo.mp4](./demo.mp4)
