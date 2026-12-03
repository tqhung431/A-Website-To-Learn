import { defineCollection } from 'astro:content';
import { z } from 'astro/zod';
import { docsLoader } from '@astrojs/starlight/loaders';
import { docsSchema } from '@astrojs/starlight/schema';

export const collections = {
  docs: defineCollection({
    loader: docsLoader(),
    schema: docsSchema({
      extend: z.object({
        // Thông tin riêng cho bài lab (tuỳ chọn)
        lab: z
          .object({
            duration: z.string(),          // ví dụ "45 phút"
            level: z.enum(['Cơ bản', 'Trung bình', 'Nâng cao']),
            requires: z.array(z.string()).default([]),
          })
          .optional(),
      }),
    }),
  }),
};
