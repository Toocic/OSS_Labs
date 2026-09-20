#include <cstdint>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include "DiskInfo.h"

std::string format_bytes(uintmax_t bytes) {
  const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB"};

  int unit = 0;
  double size = bytes;
  while (size >= 1024.0 && unit < 5) {
      size /= 1024.0;
      ++unit;
  }

  std::ostringstream out;
  out << std::fixed << std::setprecision(2) << size << ' ' << units[unit];

  return out.str();
}

std::tuple<std::string, std::string> get_physical_disk_model(fs::path sys_path) {
  std::string disk_vendor = "Unknown";
  std::string disk_model = "Unknown";
  
  fs::path device_path = sys_path / "device";
  if (fs::exists(device_path / "vendor"))
    std::getline(std::ifstream(device_path / "vendor"), disk_vendor);
  if (fs::exists(device_path / "model"))
    std::getline(std::ifstream(device_path / "model"), disk_model);

  return {disk_vendor, disk_model};
}

std::string get_physical_disks_type(fs::path sys_path) {
  bool is_rotational = true;
    std::ifstream rot_file(sys_path / "queue/rotational");
    char rot_val;
    if (rot_file >> rot_val && rot_val == '0') {
        is_rotational = false;
  }
  
  std::string disk_full_path = fs::canonical(sys_path).string();

  if (!disk_full_path.empty()) {
    if (disk_full_path.find("/usb") != std::string::npos) {
        return is_rotational ? "USB HDD" : "USB Flash / SSD";
    }
    if (disk_full_path.find("/nvme") != std::string::npos) {
        return "NVMe SSD";
    }
    if (disk_full_path.find("/mmc") != std::string::npos) {
        return "SD Card / eMMC";
    }
    if (disk_full_path.find("/ata") != std::string::npos 
        || disk_full_path.find("/target") != std::string::npos) {
        return is_rotational ? "SATA HDD" : "SATA SSD";
    }
    if (disk_full_path.find("/virtio") != std::string::npos) {
        return "Virtual Disk (VirtIO)";
    }
  }
  return "Unnown";
}

std::string get_partition_mount_point(fs::path partition_path) {
  std::ifstream mounts_file("/proc/mounts");
    if (!mounts_file.is_open()) {
        std::cerr << "Failed to open /proc/mounts\n";
        return "";
    }

    std::string line;
    while (std::getline(mounts_file, line)) {
        std::istringstream iss(line);
        std::string dev, mount_point;
        
        if (iss >> dev >> mount_point) {
            if (dev == partition_path) {
                return mount_point; 
            }
        }
    }

    return ""; 
}

std::vector<PartitionInfo> get_physical_disk_partitions(fs::path sys_path) {
  std::vector<PartitionInfo> disk_partitions;

  for (const auto& entry : fs::directory_iterator(sys_path)) {
    if (fs::exists(entry.path() / "partition")) {
      fs::path partition_path = "/dev/" + entry.path().filename().string();
      fs::path mount_point = get_partition_mount_point(partition_path);
      
      std::string partition_size;
      std::getline(std::ifstream(entry.path() / "size"), partition_size);

      uintmax_t total_space = static_cast<uintmax_t>(std::stoll(partition_size)) * 512;
      uintmax_t free_space = 0;

      if (!mount_point.empty()) {
        free_space = fs::space(mount_point).available;
      }
      
      disk_partitions.push_back({
        partition_path,
        total_space,
        free_space
      });
    }
  }
  
  return disk_partitions;
}

bool is_disk_removable(fs::path sys_path) {
  if (!fs::exists(sys_path)) return false;
  
  std::ifstream file(sys_path / "removable");
    char val = '0';
    if (file >> val && val == '1') {
        return true;
  }

  fs::path canonical_path = fs::canonical(sys_path);
  std::string path_str = canonical_path.string();
  
  if (path_str.find("/usb") != std::string::npos 
      || path_str.find("targetusb") != std::string::npos) {
      return true;
  }

  return false;
}

std::vector<PhysicalDiskInfo> get_physical_disks_info() {
  std::vector<PhysicalDiskInfo> pdi;
  
  for (const auto& entry : fs::directory_iterator("/sys/block")) {
    fs::path sys_path = entry.path();
    fs::path disk_path = fs::path("/dev/") / entry.path().filename();

    auto [disk_vendor, disk_model] = get_physical_disk_model(sys_path);

    std::string disk_type = get_physical_disks_type(fs::canonical(sys_path));    

    std::string disk_serial;
    std::getline(std::ifstream(sys_path / "device" / "serial"), disk_serial);

    std::vector<PartitionInfo> disk_partitions = get_physical_disk_partitions(sys_path);

    std::string disk_size;
    std::getline(std::ifstream(sys_path / "size"), disk_size);

    uintmax_t total_space = static_cast<uintmax_t>(std::stoll(disk_size)) * 512;
    uintmax_t free_space = 0;
    for (const auto& part : disk_partitions) free_space += part.free_space;
    
    bool is_removable = is_disk_removable(sys_path);

    pdi.push_back({
      disk_vendor,
      disk_model,
      disk_path,
      disk_type,
      disk_serial,
      disk_partitions,
      total_space,
      free_space,
      is_removable
    });
  }

  return pdi;
}

int main(int argc, char* argv[]) {
  std::vector<PhysicalDiskInfo> pdi = get_physical_disks_info();

  for (const auto& disk : pdi) {
    std::cout << "Vendor: " << disk.vendor << "\n"
      << "Model: " << disk.model << "\n"
      << "Path: " << disk.path << "\n"
      << "Type: " << disk.type << "\n"
      << "SN: " << disk.serial_number << "\n"
      << "Total space: " << disk.total_space / (1024 * 1024 * 1024) << " GB \n"
      << "Free space (mounted): " << disk.free_space / (1024 * 1024 * 1024) << " GB \n"
      << "Is removable: " << disk.is_removable << "\n\n\n";
  }
  return 0;
}
