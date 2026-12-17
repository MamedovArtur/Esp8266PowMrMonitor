#pragma once
#include <cassert>
#include <cstdio>
#include <lfs.h>
#include <memory>
#include <vector>
inline void yield() {}
class FlashFS;
extern FlashFS LittleFS;
class File {
  struct Handle {
    lfs_file_t file{};
    lfs_t *fs = nullptr;
    ~Handle() {
      if (fs)
        lfs_file_close(fs, &file);
    }
  };
  std::shared_ptr<Handle> h;

public:
  File() = default;
  File(lfs_t &fs, const char *path, int flags) : h(std::make_shared<Handle>()) {
    if (lfs_file_open(&fs, &h->file, path, flags) == 0)
      h->fs = &fs;
    else
      h.reset();
  }
  explicit operator bool() const { return bool(h); }
  void close() { h.reset(); }
  int read(uint8_t *p, size_t n) {
    return lfs_file_read(h->fs, &h->file, p, n);
  }
  int write(const uint8_t *p, size_t n) {
    return lfs_file_write(h->fs, &h->file, p, n);
  }
  bool seek(unsigned off) {
    return lfs_file_seek(h->fs, &h->file, off, LFS_SEEK_SET) >= 0;
  }
  unsigned position() { return lfs_file_tell(h->fs, &h->file); }
  unsigned size() { return lfs_file_size(h->fs, &h->file); }
  bool truncate(unsigned n) { return !lfs_file_truncate(h->fs, &h->file, n); }
};
class FlashFS {
public:
  lfs_t fs{};
  lfs_config cfg{};
  std::vector<uint8_t> flash;
  void mount(const char *path) {
    FILE *f = fopen(path, "rb");
    assert(f);
    flash.resize(1024000);
    assert(fread(flash.data(), 1, flash.size(), f) == flash.size());
    fclose(f);
    cfg.read_size = cfg.prog_size = cfg.cache_size = cfg.lookahead_size = 64;
    cfg.block_size = 8192;
    cfg.block_count = 125;
    cfg.block_cycles = 16;
    cfg.context = this;
    cfg.read = [](const lfs_config *c, unsigned b, unsigned o, void *p,
                  unsigned n) {
      memcpy(p, static_cast<FlashFS *>(c->context)->flash.data() + 8192 * b + o,
             n);
      return 0;
    };
    cfg.prog = [](const lfs_config *c, unsigned b, unsigned o, const void *p,
                  unsigned n) {
      auto *d = static_cast<FlashFS *>(c->context)->flash.data() + 8192 * b + o;
      for (unsigned i = 0; i < n; ++i)
        d[i] &= static_cast<const uint8_t *>(p)[i];
      return 0;
    };
    cfg.erase = [](const lfs_config *c, unsigned b) {
      memset(static_cast<FlashFS *>(c->context)->flash.data() + 8192 * b, 255,
             8192);
      return 0;
    };
    cfg.sync = [](const lfs_config *) { return 0; };
    assert(!lfs_mount(&fs, &cfg));
  }
  bool remove(const char *p) { return lfs_remove(&fs,p)==0; }
  bool exists(const char *p) {
    lfs_info i;
    return lfs_stat(&fs, p, &i) == 0;
  }
  File open(const char *p, const char *mode) {
    return File(fs, p,
                !strcmp(mode, "r")   ? LFS_O_RDONLY
                : !strcmp(mode, "w") ? LFS_O_CREAT | LFS_O_TRUNC | LFS_O_RDWR
                                     : LFS_O_RDWR);
  }
};
