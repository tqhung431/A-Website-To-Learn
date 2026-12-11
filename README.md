# Embedded Lab — học BSP & Yocto theo dạng lab (tiếng Việt)

Website tĩnh xây bằng [Astro](https://astro.build) + [Starlight](https://starlight.astro.build).

## Chạy trên máy

```bash
npm install
npm run dev       # http://localhost:4321
npm run build     # xuất ra thư mục dist/ (host được trên GitHub Pages, Netlify, Cloudflare Pages...)
```

## Nội dung hiện có

| Module | Bài |
| --- | --- |
| 0 — Chuẩn bị | BSP là gì; Lab 0: chuẩn bị máy host |
| 1 — Nền tảng | Quá trình boot; Lab 1.1 cross-compile; Lab 1.2 device tree |
| 2 — Yocto cơ bản | Kiến trúc Yocto; Lab 2.1 build image + QEMU; Lab 2.2 mổ xẻ recipe |
| 3 — Layer & Recipe | Lab 3.1 tạo layer; Lab 3.2 recipe hello; Lab 3.3 bbappend |
| 4 — Tuỳ biến image | Cú pháp BitBake; Lab 4.1 image & packagegroup; Lab 4.2 systemd service; Lab 4.3 image production |
| 5 — Linux kernel | Kernel trong Yocto; Lab 5.1 config fragment; Lab 5.2 patch kernel |
| 6 — Device tree | DT trong Yocto; Lab 6.1 đọc DTS Raspberry Pi 4; Lab 6.2 DTB riêng cho QEMU (LED trên PL061) |
| 7 — U-Boot | U-Boot cơ bản; Lab 7.1 build & khám phá; Lab 7.2 tuỳ biến bằng bbappend; Lab 7.3 boot Linux qua U-Boot |
| 8 — BSP layer | BSP layer & file máy; Lab 8.1 MACHINE riêng mylab-qemu; Lab 8.2 Raspberry Pi 4 thật + mylab-rpi4 |
| 9 — Driver | Kernel module & driver; Lab 9.1 module đầu tiên (inherit module); Lab 9.2 platform driver + DT, /dev/mylab |
| 10 — SDK, devtool, debug | SDK, devtool & debug; Lab 10.1 SDK + mylab-ctl; Lab 10.2 devtool modify U-Boot; Lab 10.3 gdb/strace/perf |
| 11 — Buildroot | Buildroot vs Yocto; Lab 11.1 build cho QEMU; Lab 11.2 cây BR2_EXTERNAL |
| 12 — Nâng cao | OTA & A/B; Lab 12.1 A/B bằng U-Boot; Lab 12.2 RAUC; Secure boot; Lab 12.3 FIT ký số; Lab 12.4 tối ưu thời gian boot |
| DSA | Chừa chỗ sẵn (`src/content/docs/dsa/`) |

Các lab Yocto dùng bản **Scarthgap (5.0 LTS)** và máy ảo **qemuarm64** — không cần board thật.

## Viết thêm nội dung

Xem trang `/dong-gop/` trên site (file `src/content/docs/dong-gop.mdx`).
Component dùng trong bài: `Checkpoint`, `Quiz` (trong `src/components/`), và khung thông tin lab
tự hiện khi frontmatter có khối `lab:`.
