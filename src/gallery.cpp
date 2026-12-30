#include "gallery.h"

#include <LittleFS.h>
#include <Preferences.h>

#include <algorithm>

#include "epd.h"

namespace gallery {
namespace {

constexpr size_t BLOCK = 4096, FILE_SIZE = (epd::SIZE / BLOCK + 1) * BLOCK;
std::vector<uint32_t> list;
size_t free_ = 0;

void updateRoom() {
  const size_t left = LittleFS.totalBytes() - LittleFS.usedBytes();
  // Se reserva lugar para UPLOAD y ONCE, y un poco para el propio sistema de archivos.
  const size_t reserved = FILE_SIZE * 2 + BLOCK * 4;
  free_ = left > reserved ? (left - reserved) / FILE_SIZE : 0;
}

}  // namespace

bool begin() {
  if (!LittleFS.begin(true)) return false;
  LittleFS.mkdir("/img");
  File dir = LittleFS.open("/img");
  while (File file = dir.openNextFile()) {
    const uint32_t id = strtoul(file.name(), nullptr, 10);
    if (id && file.size() == epd::SIZE) list.push_back(id);
  }
  std::sort(list.begin(), list.end());
  LittleFS.remove(UPLOAD);
  LittleFS.remove(ONCE);
  updateRoom();
  return true;
}

const std::vector<uint32_t> &ids() { return list; }
bool has(uint32_t id) { return std::binary_search(list.begin(), list.end(), id); }
size_t room() { return free_; }
String path(uint32_t id) { return "/img/" + String(id); }

uint32_t add(uint32_t id) {
  Preferences prefs;
  prefs.begin("eink");
  const uint32_t next = prefs.getUInt("nextId", 1);
  if (!id) id = next;
  if (id > next || has(id) || !LittleFS.rename(UPLOAD, path(id))) return 0;
  if (id == next) prefs.putUInt("nextId", next + 1);
  list.insert(std::upper_bound(list.begin(), list.end(), id), id);
  updateRoom();
  return id;
}

bool remove(uint32_t id) {
  if (!has(id) || !LittleFS.remove(path(id))) return false;
  list.erase(std::lower_bound(list.begin(), list.end(), id));
  updateRoom();
  return true;
}

uint32_t after(uint32_t id) {
  if (list.empty()) return 0;
  const auto it = std::upper_bound(list.begin(), list.end(), id);
  return it == list.end() ? list.front() : *it;
}

}  // namespace gallery
