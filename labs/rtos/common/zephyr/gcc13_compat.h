/*
 * gcc13_compat.h — force-included into every Zephyr source file (zephyr.mk). Zephyr's
 * <zephyr/arch/arm/bit_rev.h> calls the ACLE intrinsic __rbit, which <arm_acle.h> only
 * declares from GCC 14 (the Zephyr SDK's compiler). Ubuntu's arm-none-eabi-gcc is 13.
 */
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 14 && !defined(__ASSEMBLER__)
static inline unsigned int __rbit(unsigned int x)
{
	unsigned int r;

	__asm__("rbit %0, %1" : "=r"(r) : "r"(x));
	return r;
}
#endif
