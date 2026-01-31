# PocketMiner

<div align="center">

![PocketMiner Logo](https://via.placeholder.com/200x80/667eea/ffffff?text=PocketMiner)

**Multi-Cryptocurrency ESP32 Miner with Device Abstraction**

[![Build Status](https://github.com/yourusername/PocketMiner/workflows/Build%20Matrix/badge.svg)](https://github.com/yourusername/PocketMiner/actions)
[![License: GPL v3](https://img.shields.io/badge/License-GPL%20v3-blue.svg)](https://opensource.org/licenses/GPL-3.0)
[![Platform](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://www.espressif.com/en/products/socs/esp32/overview)
[![Language](https://img.shields.io/badge/Language-C++-orange.svg)](https://isocpp.org/)

*Learning Bitcoin mining on ESP32 devices - Educational & Fun Project*

[Web Flasher](https://yourusername.github.io/PocketMiner/web_flasher/) • 
[Documentation](https://yourusername.github.io/PocketMiner/docs/) • 
[Discussions](https://github.com/yourusername/PocketMiner/discussions)

</div>

## 🌟 Features

### 🚀 **Multi-Cryptocurrency Support**
- **Bitcoin (BTC)** - SHA256 algorithm with optimized implementations
- **Extensible Architecture** - Easy to add new cryptocurrencies
- **Runtime Switching** - Change currencies without recompilation
- **Algorithm Factory** - Pluggable mining algorithms

### 📱 **Device Abstraction**
- **Automatic Detection** - Identifies your ESP32 board automatically
- **Optimized Configurations** - Board-specific pin mappings and optimizations
- **Generic Interface** - Same codebase runs on all supported devices
- **Performance Tuning** - Each board gets optimal settings

### 🎯 **High Performance Mining**
- **Hardware SHA256** - ESP32-S3/C3 hardware acceleration (300-800 KH/s)
- **Optimized Software** - BitsyMiner-style assembly optimizations
- **Dual-Core Mining** - Maximum CPU utilization
- **Midstate Optimization** - 75% less work per hash
- **Intelligent Scaling** - Automatic performance tuning

### 🌐 **Web Interface**
- **Captive Portal** - Easy WiFi configuration
- **Real-time Monitoring** - Hash rates, shares, temperature
- **Device Management** - Settings, updates, diagnostics
- **Mobile Friendly** - Responsive design for all devices
- **REST API** - For advanced users and automation

### ⚡ **Web Flasher**
- **Browser-based Flashing** - No software installation required
- **Drag & Drop** - Simple firmware updates
- **Device Detection** - Auto-identify connected hardware
- **Progress Tracking** - Real-time flash progress
- **Safety Features** - Validation and rollback protection

### 🛠️ **Advanced Features**
- **OTA Updates** - Over-the-air firmware updates
- **Power Management** - Thermal monitoring and CPU scaling
- **Statistics** - Comprehensive mining and performance data
- **Diagnostics** - Self-test and troubleshooting tools
- **Configuration Export** - Backup and restore settings

## 📱 Supported Devices

| Device | Display | Hash Rate | Power | Features |
|--------|---------|-----------|-------|----------|
| **Cheap Yellow Display 2.8"** | ILI9341 320x240 + Touch | ~600 KH/s | 2.5W | RGB LED, SD Card |
| **LilyGo T-Display S3** | ST7789 170x320 + Buttons | ~800 KH/s | 3.0W | ESP32-S3, 8-bit parallel |
| **M5StickC Plus2** | ST7789 135x240 + Buttons | ~500 KH/s | 1.5W | Portable, Battery |
| **ESP32 Geek** | Headless (Serial only) | ~800 KH/s | 2.0W | Maximum performance |

### 🔧 **Device Requirements**
- **ESP32** or **ESP32-S3** microcontroller
- **Minimum 4MB Flash** (16MB recommended)
- **Minimum 520KB RAM** (with PSRAM recommended)
- **USB Connection** for flashing and power
- **WiFi Access** for pool connectivity

## 🚀 Quick Start

### 📋 **Option 1: Web Flasher (Recommended)**

1. **Open Web Flasher**: [pocketminer.webflasher.dev](https://yourusername.github.io/PocketMiner/web_flasher/)
2. **Select Your Device** from the dropdown menu
3. **Drop Firmware File** or click browse to select `.bin` file
4. **Click "Flash Device"** and follow the prompts
5. **Connect to WiFi**: "PocketMiner-XXXX" network
6. **Configure Mining**: Visit the web interface to set pool details

### 🔧 **Option 2: Manual Compilation**

```bash
# Clone the repository
git clone https://github.com/yourusername/PocketMiner.git
cd PocketMiner

# Install PlatformIO
pip install platformio

# Build for your device
platformio run -e cyd_2432s028    # Cheap Yellow Display
platformio run -e lilygo_tdisplay_s3  # LilyGo T-Display S3
platformio run -e m5stickc_plus2     # M5StickC Plus2
platformio run -e esp32_geek          # ESP32 Geek

# Flash to device
platformio run -e cyd_2432s028 -t upload
```

### ⚙️ **Initial Configuration**

1. **Connect to WiFi**: Join "PocketMiner-XXXX" hotspot
2. **Open Web Interface**: Navigate to `192.168.4.1`
3. **Configure Pool**:
   - Pool URL: `public-pool.io:21496`
   - Wallet Address: Your BTC wallet address
   - Worker Name: `PocketMiner` (customizable)
4. **Save Settings**: Configuration persists across reboots

## ⛏️ Mining Performance

### 📊 **Expected Hash Rates**
- **Entry Level**: 200-400 KH/s (basic ESP32)
- **Performance**: 400-600 KH/s (ESP32 + hardware SHA)
- **High Performance**: 600-800 KH/s (ESP32-S3 + optimization)
- **Maximum**: 800+ KH/s (headless, full optimization)

### ⚡ **Optimization Techniques**
- **Hardware SHA256**: Direct register access for maximum speed
- **Assembly Routines**: Hand-optimized SHA256 transforms
- **Midstate Caching**: Reuse computation across nonce ranges
- **Dual-Core Parallelism**: Separate mining tasks per core
- **Memory Optimization**: Efficient data structures and access patterns

### 🔥 **Thermal Management**
- **Temperature Monitoring**: Real-time CPU temperature tracking
- **Automatic Throttling**: Reduce hashrate if overheating
- **Safety Shutdown**: Prevent hardware damage
- **Performance Scaling**: Dynamic frequency adjustment

## 🌐 Web Interface

### 📊 **Dashboard**
- **Real-time Statistics**: Hash rate, shares, difficulty
- **Mining Status**: Current job, pool connection state
- **Device Information**: Temperature, CPU usage, memory
- **Historical Data**: Performance trends and statistics

### ⚙️ **Configuration**
- **Pool Settings**: Primary/backup pools, credentials
- **Mining Options**: Algorithm selection, performance tuning
- **Device Settings**: Display brightness, rotation, power management
- **Network Settings**: WiFi configuration, static IP

### 📱 **Mobile Support**
- **Responsive Design**: Works on smartphones and tablets
- **Touch Optimized**: Easy navigation on touch devices
- **Progressive Web App**: Installable on mobile devices
- **Dark/Light Themes**: Automatic theme switching

## 🔧 Development

### 🏗️ **Architecture**
```
PocketMiner/
├── src/
│   ├── core/                    # System core (config, tasks, power)
│   ├── mining/                  # Mining engine and algorithms
│   ├── devices/                 # Device abstraction layer
│   ├── display/                 # Display drivers and UI
│   ├── network/                 # WiFi, web server, OTA
│   └── main.cpp                 # Application entry point
├── web_flasher/               # Browser-based flashing tool
├── docs/                      # Documentation
└── platformio.ini              # Multi-device build configuration
```

### 🧩 **Modular Design**
- **Device Registry**: Generic device interface with board-specific implementations
- **Mining Factory**: Algorithm-agnostic mining with runtime switching
- **Configuration Manager**: NVS-based persistent settings
- **Task Manager**: FreeRTOS task coordination and monitoring
- **Power Manager**: CPU scaling, thermal management, WDT

### 🔧 **Adding New Devices**
1. **Create Device Class**: Inherit from `Device` interface
2. **Define Configuration**: Pin mapping, capabilities, performance
3. **Register Device**: Add to device registry with detection logic
4. **Add PlatformIO Environment**: Build configuration and flags
5. **Test Implementation**: Validate all functionality

### 🔧 **Adding New Cryptocurrencies**
1. **Implement Mining Interface**: Create algorithm-specific miner class
2. **Add to Factory**: Register in `MiningFactory`
3. **Update Configuration**: Add to enum and UI
4. **Test Integration**: Verify mining and submission

## 📚 Documentation

### 📖 **User Guide**
- [Getting Started](docs/getting-started.md)
- [Device Setup](docs/device-setup.md)
- [Configuration](docs/configuration.md)
- [Troubleshooting](docs/troubleshooting.md)

### 👨‍💻 **Developer Guide**
- [Architecture Overview](docs/architecture.md)
- [Adding Devices](docs/adding-devices.md)
- [Adding Algorithms](docs/adding-algorithms.md)
- [API Reference](docs/api-reference.md)

### 🔬 **Technical Details**
- [Algorithm Implementation](docs/algorithms.md)
- [Performance Optimization](docs/optimization.md)
- [Hardware Integration](docs/hardware.md)

## 🤝 Contributing

We welcome contributions! PocketMiner is a learning project and community effort.

### 🎯 **How to Contribute**
1. **Fork the Repository**: Create your own copy
2. **Create Branch**: `git checkout -b feature/amazing-feature`
3. **Implement Changes**: Follow coding standards and architecture
4. **Add Tests**: Ensure functionality works correctly
5. **Submit Pull Request**: Describe changes and benefits

### 📋 **Areas for Contribution**
- **New Device Support**: Add more ESP32 boards
- **Algorithm Optimization**: Improve mining performance
- **Web Interface**: Enhance UI/UX
- **Documentation**: Write guides and tutorials
- **Bug Reports**: Help improve stability

### 📝 **Development Setup**
```bash
# Clone repository
git clone https://github.com/yourusername/PocketMiner.git
cd PocketMiner

# Install development dependencies
pip install -r requirements-dev.txt

# Run tests
pio test

# Check code style
pio check --environment esp32dev
```

## ⚖️ License

This project is licensed under the **GPL v3 License** - see the [LICENSE](LICENSE) file for details.

### 📜 **What This Means**
- ✅ **Freedom**: Use, modify, and distribute the software
- ✅ **Open Source**: Access to source code and modifications
- ✅ **Educational**: Perfect for learning and experimentation
- ⚠️ **Copyleft**: Derivatives must also be GPL v3 licensed
- ⚠️ **Commercial**: Commercial use requires source disclosure

## 🎯 Educational Purpose

**PocketMiner is designed for educational and learning purposes.**

### 📚 **What You'll Learn**
- **Bitcoin Mining**: How cryptocurrency mining works
- **ESP32 Development**: Embedded systems programming
- **Optimization**: Performance tuning and algorithm optimization
- **Web Technologies**: Responsive web interfaces and APIs
- **Hardware Integration**: Device drivers and system programming

### ⚠️ **Profitability Warning**
- **Not Profitable**: ESP32 mining won't generate profit
- **Educational Focus**: Learn the technology, not make money
- **Network Participation**: Contribute to Bitcoin network security
- **Learning Experience**: Gain valuable embedded systems skills

## 🐛 Troubleshooting

### 🔧 **Common Issues**

**Device Not Detected**
- Check USB connection and drivers
- Try different USB cable
- Verify device compatibility

**Flashing Failed**
- Put device in bootloader mode (hold BOOT button)
- Check firmware file integrity
- Reduce baud rate for flashing

**Mining Not Starting**
- Verify WiFi connection
- Check pool configuration
- Confirm wallet address format

**Poor Performance**
- Check power supply quality
- Verify thermal conditions
- Update to latest firmware

**Web Interface Issues**
- Clear browser cache
- Try different browser (Chrome/Edge/Opera)
- Check network connectivity

### 🆘 **Getting Help**
1. **Documentation**: Check [docs/troubleshooting.md](docs/troubleshooting.md)
2. **Issues**: Search [GitHub Issues](https://github.com/yourusername/PocketMiner/issues)
3. **Discussions**: Join [GitHub Discussions](https://github.com/yourusername/PocketMiner/discussions)
4. **Community**: Ask for help in related forums

## 🙏 Acknowledgments

### 🌟 **Inspiration and References**
- **BitsyMiner**: SHA256 optimization and web interface design
- **NerdMiner v2**: Device support and mining patterns
- **SparkMiner**: Dual-core architecture and performance tuning
- **ESP-IDF**: Hardware acceleration and system integration

### 🤝 **Community Contributions**
- **All Contributors**: Thank you to everyone who helped!
- **Testers**: Hardware testing and feedback
- **Developers**: Code contributions and improvements
- **Designers**: UI/UX improvements and documentation

## 📞 Contact & Support

### 💬 **Community**
- **GitHub Discussions**: [Ask questions](https://github.com/yourusername/PocketMiner/discussions)
- **Issues**: [Report bugs](https://github.com/yourusername/PocketMiner/issues)
- **Pull Requests**: [Contribute code](https://github.com/yourusername/PocketMiner/pulls)

### 📧 **Direct Contact**
- **Issues**: Use GitHub for public issues and questions
- **Security**: Report security vulnerabilities privately
- **Collaboration**: Interested in collaboration? Reach out!

---

<div align="center">

**🚀 Happy Mining and Happy Learning! 🎓**

*Built with ❤️ by the PocketMiner community*

[⭐ Star this repo](https://github.com/yourusername/PocketMiner) • 
[🍴 Fork this repo](https://github.com/yourusername/PocketMiner/fork) •
[📖 Read the docs](https://yourusername.github.io/PocketMiner/docs/)

</div>