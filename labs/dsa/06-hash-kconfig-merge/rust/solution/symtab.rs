use crate::{hlist_add_head, hlist_iter, SetResult, Sym, SymTab};

/// 32-bit FNV-1a over the bytes of s.
pub fn fnv1a(s: &str) -> u32 {
    let mut h: u32 = 2_166_136_261; // FNV offset basis
    for &b in s.as_bytes() {
        h ^= b as u32;
        h = h.wrapping_mul(16_777_619); // FNV prime; wrapping: overflow is the point
    }
    h
}

impl SymTab {
    pub fn find(&self, name: &str) -> Option<&Sym> {
        hlist_iter(&self.buckets[Self::bucket_index(name)])
            .map(|&i| &self.syms[i as usize])
            .find(|s| s.name == name)
    }

    pub fn set(&mut self, name: &str, value: &str) -> SetResult {
        let b = Self::bucket_index(name);
        let found = hlist_iter(&self.buckets[b]).copied().find(|&i| self.syms[i as usize].name == name);

        match found {
            Some(i) if self.syms[i as usize].value == value => SetResult::Unchanged,
            Some(i) => {
                self.syms[i as usize].value = value.to_string();
                SetResult::Replaced
            }
            None => {
                self.syms.push(Sym { name: name.to_string(), value: value.to_string() });
                hlist_add_head(&mut self.buckets[b], (self.syms.len() - 1) as u32);
                SetResult::Added
            }
        }
    }
}
