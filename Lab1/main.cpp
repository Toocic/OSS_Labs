
#include "DiskInfo.h"
#include <string>

std::string get_fs_type(const std::string& device_name) {
  std::ifstream mounts("/proc/self/mounts");
  std::string device, mount_point, fs_type, options, dump, pass;

  while (mounts >> device >> mount_point >> fs_type >> options >> dump >> pass) {
      if (device == device_name) {
          return fs_type;
      }
  }
  return "Unknown";
}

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
  
<<<<<<< HEAD
  if (sys_path.string().find("sr") != std::string::npos) 
    return "DVD";
  
=======
  if (sys_path.string().find("sr") != std::string::npos) return "DVD";

>>>>>>> main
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
      std::string fs_type = get_fs_type(partition_path);
      std::getline(std::ifstream(entry.path() / "size"), partition_size);

      uintmax_t total_space = static_cast<uintmax_t>(std::stoll(partition_size)) * 512;
      uintmax_t free_space = 0;

      if (!mount_point.empty()) {
        free_space = fs::space(mount_point).available;
      }
      
      disk_partitions.push_back({
        partition_path,
        mount_point,
        fs_type,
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

bool eject_removable_disk(std::vector<PhysicalDiskInfo> pdi, int disk_number) {
  if (disk_number > pdi.size() || disk_number < 0) {
    std::cerr << "Disk number is greater than discs count or less/equal zero";
    return false;
  }

  if (!pdi[disk_number].is_removable) {
    std::cerr << "Disk is not removable \n";
    return false;
  }

  if (pdi[disk_number].path.find("/sr") != std::string::npos) {
    std::string command = "eject";
    int eject_result = std::system(command.c_str());
    if (eject_result == 0) {
      std::cout << "DVD " << pdi[disk_number].path << " successfuly ejected";
      return true;
    } else {
      std::cerr << "Error while ejecting DVD " << pdi[disk_number].path
        << ". Error code: " << std::to_string(eject_result) << "\n";
      return false;
    }
  }
  
  if (std::strcmp(pdi[disk_number].type.c_str(), "DVD") == 0) {
    int result = std::system("eject");
    if (result == 0) {
      std::cout << "DVD successfuly ejected! \n";
      return true;
    }
    else {
      std::cerr << "Error while ejecting DVD. Error code: " << result << "\n";
      return false;
    }
  }
      
  
  for (const auto& part : pdi[disk_number].partitions) {
    if (!part.mount_point.empty()) {
      std::cout << "Unmount: " + part.path << "\n";
      std::string command = "udisksctl unmount -b " + part.path;
      int partition_remove_result = std::system(command.c_str());
      if (partition_remove_result == 0)
        std::cout << "Partition " + part.path + " successfuly unmounted" << "\n";
      else {
        std::cerr << "Error while unmounting partition " + part.path +
        ". Error code: " + std::to_string(partition_remove_result) << "\n";
        return false;
      }      
    }
  } 
  std::string command = "udisksctl power-off -b " + pdi[disk_number].path;
  int result = std::system(command.c_str());
  if (result == 0) {
    std::cout << "Disk " + pdi[disk_number].path + " successfuly unmounted" << "\n";
    return true;
  } else {
    std::cerr << "Error while power-off disk " + pdi[disk_number].path +
      ". Error code: " + std::to_string(result) << "\n";
    return false;
  }
}

void print_disks(const std::vector<PhysicalDiskInfo>& disks)
{
    const std::vector<std::string> headers = {
      "#",
      "Vendor",
      "Model",
      "Path",
      "Type",
      "Serial",
      "Total",
      "Free (mounted)",
      "Is removable"
    };

    std::vector<size_t> widths(headers.size());

    for (size_t i = 0; i < headers.size(); ++i)
      widths[i] = headers[i].length();

    for (const auto& disk : disks) {
      widths[0] = 4;
      widths[1] = std::max(widths[1], disk.vendor.length());
      widths[2] = std::max(widths[2], disk.model.length());
      widths[3] = std::max(widths[3], disk.path.length());
      widths[4] = std::max(widths[4], disk.type.length());
      widths[5] = std::max(widths[5], disk.serial_number.length());
      widths[6] = std::max(widths[6], format_bytes(disk.total_space).length());
      widths[7] = std::max(widths[7], format_bytes(disk.free_space).length());
      widths[8] = 13;
    }

    for (size_t i = 0; i < headers.size(); ++i) {
      std::cout
        << std::left
        << std::setw(widths[i] + 2)
        << headers[i];
    }

    std::cout << '\n';

    size_t total_width = 0;

    for (size_t width : widths)
        total_width += width + 2;

    std::cout << std::string(total_width, '-') << '\n';

    for (int i = 0; i < disks.size(); ++i) {
      std::cout
        << std::left
        << std::setw(widths[0] + 2) << i
        << std::setw(widths[1] + 2) << disks[i].vendor
        << std::setw(widths[2] + 2) << disks[i].model
        << std::setw(widths[3] + 2) << disks[i].path
        << std::setw(widths[4] + 2) << disks[i].type
        << std::setw(widths[5] + 2) << disks[i].serial_number
        << std::setw(widths[6] + 2) << format_bytes(disks[i].total_space)
        << std::setw(widths[7] + 2) << format_bytes(disks[i].free_space)
        << std::setw(widths[8] + 2)
        << (disks[i].is_removable ? "Yes" : "No")
        << '\n';
    }
}

int print_partitions(std::vector<PhysicalDiskInfo> disks, int disk_number) {
  if (disk_number > disks.size() || disk_number < 0) { 
    std::cerr << "Disk number greater that discs count or less/equal zero";
    return 1;
  }
  const std::vector<std::string> headers = {
    "#",
    "Path",
    "FS type",
    "Total",
    "Free",
    "Mount point",
  };

  std::vector<size_t> widths(headers.size());

  for (size_t i = 0; i < headers.size(); ++i)
    widths[i] = headers[i].length();

  std::vector<PartitionInfo> partitions = disks[disk_number].partitions;

  for (const auto& part : partitions) {
    widths[0] = 4;
    widths[1] = std::max(widths[1], part.path.length()); 
    widths[2] = std::max(widths[2], part.fs_type.length());
    widths[3] = std::max(widths[3], format_bytes(part.total_space).length());
    widths[4] = std::max(widths[4], format_bytes(part.free_space).length());
    widths[5] = std::max(widths[5], part.mount_point.length());
  }

  for (size_t i = 0; i < headers.size(); ++i) {
    std::cout
      << std::left
      << std::setw(widths[i] + 2)
      << headers[i];
  }

  std::cout << '\n';

  size_t total_width = 0;

  for (size_t width : widths)
      total_width += width + 2;

  std::cout << std::string(total_width, '-') << '\n';

  for (int i = 0; i < partitions.size(); ++i) {
    std::cout
      << std::left
      << std::setw(widths[0] + 2) << i
      << std::setw(widths[1] + 2) << partitions[i].path
      << std::setw(widths[2] + 2) << partitions[i].fs_type
      << std::setw(widths[3] + 2) << format_bytes(partitions[i].total_space)
      << std::setw(widths[4] + 2) << format_bytes(partitions[i].free_space)
      << std::setw(widths[5] + 2) << partitions[i].mount_point
      << '\n';
  }
  return 0;
}

void print_help(char* argv[]) {
  std::cout << "Usage: " << argv[0] << " [OPTIONS]" << "\n\n"
    << "-h --help                      Print help" << "\n"
    << "-l --list                      List available disks" << "\n"
    << "-p --partitions [DISK_NUMBER]  List of partitions provided disk" << "\n"
    << "-e --eject      [DISK_NUMBER]  Eject selected disk" << "\n";
}

int main(int argc, char* argv[]) {
  std::vector<PhysicalDiskInfo> disks = get_physical_disks_info();

  if (argc < 2 || argc > 3) {
    print_help(argv);
    return 0;
  }
  
  if (std::strcmp(argv[1], "-h") == 0  
      || std::strcmp(argv[1], "--help") == 0) {
    print_help(argv);
    return 0;
  }
  
  if (std::strcmp(argv[1], "-l") == 0 
      || std::strcmp(argv[1], "--list") == 0) {
    print_disks(disks);
    return 0;
  }

  if (std::strcmp(argv[1], "-p") == 0 
      || std::strcmp(argv[1], "--partitions") == 0) {
    int disk_number = std::stoi(argv[2]);
    print_partitions(disks, disk_number);
    return 0;
  }

  if (std::strcmp(argv[1], "-e") == 0 
      || std::strcmp(argv[1], "--eject") == 0) {
    int disk_number = std::stoi(argv[2]);
    eject_removable_disk(disks, disk_number);
    return 0;
  }
  return 0;
}
