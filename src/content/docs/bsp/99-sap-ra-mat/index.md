---
title: Các module sắp ra mắt
description: Đề cương chi tiết các module tiếp theo của track BSP & Firmware.
---

Các module dưới đây đang được soạn. Đề cương được công bố trước để bạn biết mình sẽ đi tới đâu.

## Module 4 — Tuỳ biến image
- Image recipe riêng (`mylab-image.bb`), `IMAGE_FEATURES` vs `IMAGE_INSTALL`
- Packagegroup
- Chuyển sang **systemd**, viết service cho ứng dụng
- Thêm user, mật khẩu, bỏ `debug-tweaks` cho bản production
- **Lab:** image sản phẩm tự khởi động ứng dụng `hello` dưới dạng service

## Module 5 — Linux kernel trong Yocto
- `virtual/kernel`, `linux-yocto` và các recipe kernel của hãng chip
- `bitbake virtual/kernel -c menuconfig`, `diffconfig` và **config fragment**
- Áp patch kernel từ layer của bạn
- **Lab:** bật một tính năng kernel bằng fragment, thêm một patch in ra log khi boot

## Module 6 — Device tree trong Yocto
- DTS nằm ở đâu trong cây kernel, `KERNEL_DEVICETREE`
- Sửa DTS bằng patch, device tree overlay
- **Lab:** thêm một node vào DTB và đọc lại từ `/proc/device-tree`

## Module 7 — U-Boot
- Recipe `u-boot`, `UBOOT_MACHINE`, môi trường U-Boot, `boot.scr`
- **Lab:** boot qemuarm64 qua U-Boot thay vì nạp kernel trực tiếp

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
