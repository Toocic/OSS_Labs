#ifndef DISKINFO_H
#define DISKINFO_H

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

struct VolumeInfo {
  std::string volume_path;
  double total_space;
  double free_space;
};

struct PhysicalDiskInfo {
  std::string vendor;
  std::string model;
  std::string disk_path;
  std::string disk_type;
  std::string serial_number;
  std::vector<VolumeInfo> volumes;
  double total_space;
  double free_space;
  bool is_removable;
};


#endif // !DISKINFO_H
