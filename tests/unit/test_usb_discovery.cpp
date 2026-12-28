#include "infra/usb/UsbDiscovery.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

class TempSysfs {
public:
    TempSysfs() {
        // One folder per process: CTest runs the cases in parallel.
        root_ = fs::temp_directory_path() /
                ("brhll1222_sysfs_test_" + std::to_string(::getpid()));
        fs::remove_all(root_);
        fs::create_directories(root_);
    }
    ~TempSysfs() { fs::remove_all(root_); }
    TempSysfs(const TempSysfs&) = delete;
    TempSysfs& operator=(const TempSysfs&) = delete;

    fs::path add_device(const std::string& name, const std::string& vid_hex,
                        const std::string& pid_hex,
                        const std::string& product = "",
                        const std::string& serial = "") {
        auto dev = root_ / name;
        fs::create_directories(dev);
        std::ofstream(dev / "idVendor") << vid_hex << "\n";
        std::ofstream(dev / "idProduct") << pid_hex << "\n";
        if (!product.empty()) std::ofstream(dev / "product") << product << "\n";
        if (!serial.empty()) std::ofstream(dev / "serial") << serial << "\n";
        return dev;
    }

    void add_lp_node(const fs::path& dev_path, const std::string& name) {
        auto sub = dev_path / "1-0:1.0" / "usbmisc" / name;
        fs::create_directories(sub);
    }

    [[nodiscard]] const std::string root() const { return root_.string(); }

private:
    fs::path root_;
};

}  // namespace

TEST(UsbDiscoveryTest, FindsBrotherDevice) {
    TempSysfs sysfs;
    auto dev = sysfs.add_device("3-1", "04f9", "0738", "HL-L1222",
                                  "U67645H4L127295");

    auto devs = UsbDiscovery::list_brother(sysfs.root());
    ASSERT_EQ(devs.size(), 1U);
    EXPECT_EQ(devs[0].vid, 0x04F9);
    EXPECT_EQ(devs[0].pid, 0x0738);
    EXPECT_EQ(devs[0].product, "HL-L1222");
    EXPECT_EQ(devs[0].serial, "U67645H4L127295");
}

TEST(UsbDiscoveryTest, IgnoresNonBrotherDevices) {
    TempSysfs sysfs;
    sysfs.add_device("1-1", "1234", "5678", "OtherUSB");
    sysfs.add_device("3-1", "04f9", "0738", "HL-L1222");

    auto devs = UsbDiscovery::list_brother(sysfs.root());
    ASSERT_EQ(devs.size(), 1U);
    EXPECT_EQ(devs[0].pid, 0x0738);
}

TEST(UsbDiscoveryTest, EmptyWhenNoBrotherPresent) {
    TempSysfs sysfs;
    sysfs.add_device("1-1", "1234", "5678");
    sysfs.add_device("2-2", "9abc", "def0");

    auto devs = UsbDiscovery::list_brother(sysfs.root());
    EXPECT_TRUE(devs.empty());
}

TEST(UsbDiscoveryTest, FindsLpNodeWhenPresent) {
    TempSysfs sysfs;
    auto dev = sysfs.add_device("3-1", "04f9", "0738");
    sysfs.add_lp_node(dev, "lp0");

    auto devs = UsbDiscovery::list_brother(sysfs.root());
    ASSERT_EQ(devs.size(), 1U);
    EXPECT_EQ(devs[0].device_node, "/dev/usb/lp0");
}

TEST(UsbDiscoveryTest, EmptyDeviceNodeWhenLpAbsent) {
    TempSysfs sysfs;
    sysfs.add_device("3-1", "04f9", "0738");

    auto devs = UsbDiscovery::list_brother(sysfs.root());
    ASSERT_EQ(devs.size(), 1U);
    EXPECT_TRUE(devs[0].device_node.empty());
}

TEST(UsbDiscoveryTest, FirstBrotherWithNodeReturnsNullOptWhenNoNode) {
    TempSysfs sysfs;
    sysfs.add_device("3-1", "04f9", "0738");

    auto first = UsbDiscovery::first_brother_with_node(sysfs.root());
    EXPECT_FALSE(first.has_value());
}

TEST(UsbDiscoveryTest, FirstBrotherWithNodeFindsCorrect) {
    TempSysfs sysfs;
    sysfs.add_device("1-1", "04f9", "0001");
    auto dev2 = sysfs.add_device("3-1", "04f9", "0738");
    sysfs.add_lp_node(dev2, "lp0");

    auto first = UsbDiscovery::first_brother_with_node(sysfs.root());
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(first->pid, 0x0738);
    EXPECT_EQ(first->device_node, "/dev/usb/lp0");
}

TEST(UsbDiscoveryTest, NonExistentRootReturnsEmpty) {
    auto devs = UsbDiscovery::list_brother("/nonexistent/sysfs/path");
    EXPECT_TRUE(devs.empty());
}
