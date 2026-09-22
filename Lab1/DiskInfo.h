#ifndef DISKINFO_H
#define DISKINFO_H

#include <cstdint>
#include <string>
#include <filesystem>
#include <map>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

enum class DiskType {
  Sata,
  Usb,
  Nvme,
  VirtIO,
  eMMC,
  Unknown
};

struct PartitionInfo {
  std::string path;
  std::string mount_point;
  std::string fs_type;
  uintmax_t total_space;
  uintmax_t free_space;
};

struct PhysicalDiskInfo {
  std::string vendor;
  std::string model;
  std::string path;
  std::string type;
  std::string serial_number;
  std::vector<PartitionInfo> partitions;
  uintmax_t total_space;
  uintmax_t free_space;
  bool is_removable;
};


#endif
