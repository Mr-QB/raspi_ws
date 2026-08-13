# Setup nhanh Pcam 5C trên Raspberry Pi mới

Mục tiêu: có topology `OV5640 -> Unicam -> /dev/video0` và test 3 frame PASS. Không tiếp tục sang bước sau nếu bước hiện tại fail.

## 1. Phần cứng

1. Tắt hẳn Pi.
2. Dùng adapter đã xác minh cho Pcam 5C; không dùng ribbon Pi nối thẳng nếu chưa xác minh pinout.
3. Nối đủ MIPI clock, lane 0, lane 1, SCCB `SCL/SDA`, 3.3 V, GND.
4. Kéo Pcam J1-11 `PWUP` lên 3.3 V.
5. Bật Pi.


## 3. Điều kiện hệ thống

```bash
sudo apt-get update
sudo apt-get install -y v4l-utils i2c-tools ffmpeg python3-pil mediactl
find /lib/modules/$(uname -r) -iname '*ov5640*'
```

Nếu kernel mới đúng bằng `6.18.34+rpt-rpi-v7`, có thể cài module đã bundle sẵn trong project:

```bash
./scripts/install_kernel_module.sh
```

Script chỉ copy khi `vermagic` khớp chính xác. Với kernel khác, không copy ép module; cài kernel Raspberry Pi phù hợp rồi kiểm tra lại `ov5640.ko`.

## 4. Cài overlay và autoload module

```bash
cd /home/pi/dev/pcam5c_rpi
sudo cp device_tree/pcam5c.dtbo /boot/firmware/overlays/pcam5c.dtbo
echo ov5640 | sudo tee /etc/modules-load.d/pcam5c.conf
sudo cp -a /boot/firmware/config.txt /boot/firmware/config.txt.backup_before_pcam5c_$(date +%Y%m%d_%H%M%S)
sudo sed -i 's/^dtoverlay=imx219$/dtoverlay=pcam5c/' /boot/firmware/config.txt
grep -nE '^dtoverlay=(pcam5c|imx219)$' /boot/firmware/config.txt
sudo reboot
```

Nếu config không có dòng `dtoverlay=imx219`, không tự thêm overlay khác: mở `CONFIG_CHANGES.md`, kiểm tra config hiện có và chỉ đặt một dòng `dtoverlay=pcam5c` khi chắc chắn không xung đột camera khác.

## 5. Kiểm tra sau reboot

```bash
cd /home/pi/dev/pcam5c_rpi
./scripts/inspect_camera.sh
```

Phải thấy:

```text
i2c-10: UU ở 0x3c
/dev/media3: ov5640 10-003c -> unicam-image -> /dev/video0
```

Nếu `0x3c` không xuất hiện, dừng và làm `MANUAL_ACTIONS.md`. Đây là lỗi wiring/power/PWUP, không sửa bằng rpicam hay overlay ngẫu nhiên.

## 6. Capture và xác thực

```bash
./scripts/camera_test.sh
```

Kết quả yêu cầu là `CAMERA TEST: PASS`. Ảnh JPEG và raw nằm trong `captures/`; log nằm trong `logs/`.

## Ghi chú

`rpicam-hello` có thể báo `No cameras available` với custom OV5640 này. Đây không phải tiêu chí fail nếu V4L2 topology và `camera_test.sh` PASS.
