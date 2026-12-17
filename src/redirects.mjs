/**
 * Old page paths mapped to their current pages, so existing links and bookmarks keep
 * working. Astro writes a small HTML page at each old path that forwards to the new one.
 * Most entries are the Vietnamese paths used until the switch to English paths (99f9ae9).
 * Those were generated with `git diff -M --name-status f7065ed 99f9ae9 -- src/content/docs`.
 */
export default {
  // Renamed when the DSA track was opened up beyond firmware.
  '/dsa/00-getting-started/01-why-dsa-for-firmware': '/dsa/00-getting-started/01-why-dsa',
  // Renamed when the site switched to English paths (99f9ae9).
  '/bsp/00-chuan-bi/01-bsp-la-gi': '/bsp/00-getting-started/01-what-is-bsp',
  '/bsp/00-chuan-bi/02-lab-chuan-bi-may-host': '/bsp/00-getting-started/02-lab-host-setup',
  '/bsp/01-nen-tang/01-qua-trinh-boot': '/bsp/01-foundations/01-boot-process',
  '/bsp/01-nen-tang/02-lab-cross-compile': '/bsp/01-foundations/02-lab-cross-compile',
  '/bsp/01-nen-tang/03-lab-device-tree': '/bsp/01-foundations/03-lab-device-tree',
  '/bsp/02-yocto-co-ban/01-kien-truc-yocto': '/bsp/02-yocto-basics/01-yocto-architecture',
  '/bsp/02-yocto-co-ban/02-lab-build-image-dau-tien': '/bsp/02-yocto-basics/02-lab-first-image',
  '/bsp/02-yocto-co-ban/03-lab-kham-pha-build': '/bsp/02-yocto-basics/03-lab-explore-build',
  '/bsp/03-layer-recipe/01-lab-tao-layer': '/bsp/03-layer-recipe/01-lab-create-layer',
  '/bsp/04-tuy-bien-image/01-cu-phap-bitbake': '/bsp/04-custom-image/01-bitbake-syntax',
  '/bsp/04-tuy-bien-image/02-lab-image-rieng': '/bsp/04-custom-image/02-lab-custom-image',
  '/bsp/04-tuy-bien-image/03-lab-systemd-service': '/bsp/04-custom-image/03-lab-systemd-service',
  '/bsp/04-tuy-bien-image/04-lab-production': '/bsp/04-custom-image/04-lab-production',
  '/bsp/05-kernel/01-kernel-trong-yocto': '/bsp/05-kernel/01-kernel-in-yocto',
  '/bsp/05-kernel/02-lab-cau-hinh-kernel': '/bsp/05-kernel/02-lab-kernel-config',
  '/bsp/05-kernel/03-lab-patch-kernel': '/bsp/05-kernel/03-lab-kernel-patch',
  '/bsp/06-device-tree/01-device-tree-trong-yocto': '/bsp/06-device-tree/01-device-tree-in-yocto',
  '/bsp/06-device-tree/02-lab-doc-dts-board-that': '/bsp/06-device-tree/02-lab-read-real-dts',
  '/bsp/06-device-tree/03-lab-dtb-rieng-qemu': '/bsp/06-device-tree/03-lab-custom-dtb-qemu',
  '/bsp/07-u-boot/01-u-boot-co-ban': '/bsp/07-u-boot/01-u-boot-basics',
  '/bsp/07-u-boot/03-lab-tuy-bien-u-boot': '/bsp/07-u-boot/03-lab-customize-u-boot',
  '/bsp/07-u-boot/04-lab-boot-linux-qua-u-boot': '/bsp/07-u-boot/04-lab-boot-linux-via-u-boot',
  '/bsp/08-bsp-layer/01-bsp-layer-va-machine': '/bsp/08-bsp-layer/01-bsp-layer-and-machine',
  '/bsp/08-bsp-layer/02-lab-machine-rieng': '/bsp/08-bsp-layer/02-lab-custom-machine',
  '/bsp/09-driver/01-kernel-module-va-driver': '/bsp/09-driver/01-kernel-modules-and-drivers',
  '/bsp/09-driver/02-lab-module-dau-tien': '/bsp/09-driver/02-lab-first-module',
  '/bsp/10-sdk-devtool-debug/01-sdk-devtool-debug': '/bsp/10-sdk-devtool-debug/01-overview',
  '/bsp/11-buildroot/01-buildroot-va-yocto': '/bsp/11-buildroot/01-buildroot-vs-yocto',
  '/bsp/12-nang-cao/01-ota-va-ab': '/bsp/12-advanced/01-ota-and-ab',
  '/bsp/12-nang-cao/02-lab-ab-uboot': '/bsp/12-advanced/02-lab-ab-uboot',
  '/bsp/12-nang-cao/03-lab-rauc': '/bsp/12-advanced/03-lab-rauc',
  '/bsp/12-nang-cao/04-secure-boot': '/bsp/12-advanced/04-secure-boot',
  '/bsp/12-nang-cao/05-lab-fit-ky-so': '/bsp/12-advanced/05-lab-signed-fit',
  '/bsp/12-nang-cao/06-lab-toi-uu-boot': '/bsp/12-advanced/06-lab-boot-time',
  '/dong-gop': '/contributing',
  '/gioi-thieu': '/introduction',
};
