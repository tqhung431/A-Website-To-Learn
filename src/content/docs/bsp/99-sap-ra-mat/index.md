---
title: Các module sắp ra mắt
description: Đề cương chi tiết các module tiếp theo của track BSP & Firmware.
---

Các module dưới đây đang được soạn. Đề cương được công bố trước để bạn biết mình sẽ đi tới đâu.

## Module 8 — Tạo BSP layer cho board thật
- `conf/machine/*.conf`: `TUNE`, `PREFERRED_PROVIDER`, `KERNEL_IMAGETYPE`, `WKS_FILE`
- Dùng `meta-raspberrypi` (Raspberry Pi 4) / `meta-ti` (BeagleBone) làm ví dụ
- Tạo file ảnh `.wic`, ghi thẻ SD, đọc log qua UART (USB-TTL)
- **Lab:** tạo `MACHINE` riêng kế thừa từ board có sẵn

## Module 9 — Driver
- Kernel module out-of-tree, `inherit module`
- Platform driver ghép với device tree qua `compatible`
- **Lab:** driver ký tự (`/dev/mylab`) + node DT tương ứng

## Module 10 — SDK, devtool, debug
- `bitbake -c populate_sdk`, extensible SDK
- `devtool add / modify / build / deploy-target`
- gdb/gdbserver, strace, perf trên target

## Module 11 — Buildroot: so sánh nhanh
- Build cùng một hệ thống bằng Buildroot cho QEMU, so sánh thời gian, kích thước, quy trình

## Module 12 — Nâng cao
- OTA update (SWUpdate / RAUC / Mender), A/B partition
- Secure boot, chuỗi tin cậy
- Tối ưu thời gian boot
