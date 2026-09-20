#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include "DiskInfo.h"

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

std::vector<PhysicalDiskInfo> get_physical_disks_info() {
  std::vector<PhysicalDiskInfo> pdi;
  
  for (const auto& entry : fs::directory_iterator("/sys/block")) {
    fs::path sys_path = entry.path();
    fs::path disk_path = fs::path("/dev/") / entry.path().filename();

    auto [disk_vendor, disk_model] = get_physical_disk_model(sys_path);
    std::string disk_type = get_physical_disks_type(fs::canonical(sys_path));    
  }

  return pdi;
}

int main(int argc, char* argv[]) {
  std::vector<PhysicalDiskInfo> pdi = get_physical_disks_info(); 
  return 0;
}
