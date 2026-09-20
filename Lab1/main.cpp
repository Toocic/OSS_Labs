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

std::vector<PhysicalDiskInfo> get_physical_disks_info() {
  std::vector<PhysicalDiskInfo> pdi;
  
  for (const auto& entry : fs::directory_iterator("/sys/block")) {
    fs::path sys_path = entry.path();
    fs::path disk_path = fs::path("/dev/") / entry.path().filename();
    auto [disk_vendor, disk_model] = get_physical_disk_model(sys_path);
  }

  return pdi;
}

int main(int argc, char* argv[]) {
  std::vector<PhysicalDiskInfo> pdi = get_physical_disks_info(); 
  return 0;
}
