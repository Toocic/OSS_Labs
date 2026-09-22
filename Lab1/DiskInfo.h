#ifndef DISKINFO_H
#define DISKINFO_H

#include <cstdlib> //stoll
#include <cstring> //strcmp
#include <iomanip> //std::setprecision
#include <iostream>
#include <cstdint> //uintmax_t
#include <string>
#include <filesystem> //fs::path
#include <fstream> //std::ifstream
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
