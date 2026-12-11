---
title: Các module sắp ra mắt
description: Đề cương chi tiết các module tiếp theo của track BSP & Firmware.
---

Các module dưới đây đang được soạn. Đề cương được công bố trước để bạn biết mình sẽ đi tới đâu.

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
