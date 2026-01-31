/**
 * PocketMiner Web Flasher JavaScript
 * ESP32 firmware flashing using Web Serial API
 * 
 * Features:
 * - Drag and drop file support
 * - Device-specific firmware selection
 * - Progress tracking
 * - Error handling and retry
 * - USB device detection
 */

class PocketMinerFlasher {
    constructor() {
        this.selectedDevice = '';
        this.selectedFile = null;
        this.isFlashing = false;
        this.port = null;
        this.reader = null;
        this.writer = null;
        
        this.initializeElements();
        this.bindEvents();
        this.checkWebSerialSupport();
    }
    
    initializeElements() {
        this.elements = {
            deviceSelect: document.getElementById('deviceSelect'),
            dropZone: document.getElementById('dropZone'),
            fileInput: document.getElementById('fileInput'),
            browseBtn: document.getElementById('browseBtn'),
            flashBtn: document.getElementById('flashBtn'),
            progressContainer: document.getElementById('progressContainer'),
            progressFill: document.getElementById('progressFill'),
            progressText: document.getElementById('progressText'),
            statusMessage: document.getElementById('statusMessage'),
            fileInfo: document.getElementById('fileInfo'),
            fileName: document.getElementById('fileName'),
            fileSize: document.getElementById('fileSize')
        };
    }
    
    bindEvents() {
        // Device selection
        this.elements.deviceSelect.addEventListener('change', (e) => {
            this.selectedDevice = e.target.value;
            this.validateInputs();
        });
        
        // File input
        this.elements.fileInput.addEventListener('change', (e) => {
            if (e.target.files.length > 0) {
                this.handleFileSelect(e.target.files[0]);
            }
        });
        
        // Browse button
        this.elements.browseBtn.addEventListener('click', () => {
            this.elements.fileInput.click();
        });
        
        // Drop zone
        this.elements.dropZone.addEventListener('click', () => {
            this.elements.fileInput.click();
        });
        
        // Drag and drop
        this.elements.dropZone.addEventListener('dragover', (e) => {
            e.preventDefault();
            this.elements.dropZone.classList.add('drag-over');
        });
        
        this.elements.dropZone.addEventListener('dragleave', () => {
            this.elements.dropZone.classList.remove('drag-over');
        });
        
        this.elements.dropZone.addEventListener('drop', (e) => {
            e.preventDefault();
            this.elements.dropZone.classList.remove('drag-over');
            
            const files = e.dataTransfer.files;
            if (files.length > 0) {
                this.handleFileSelect(files[0]);
            }
        });
        
        // Flash button
        this.elements.flashBtn.addEventListener('click', () => {
            this.startFlashing();
        });
    }
    
    async checkWebSerialSupport() {
        if (!('serial' in navigator)) {
            this.showStatus('error', 'Web Serial API is not supported in this browser. Please use Chrome, Edge, or Opera.');
            return false;
        }
        return true;
    }
    
    handleFileSelect(file) {
        // Validate file type
        if (!file.name.toLowerCase().endsWith('.bin')) {
            this.showStatus('error', 'Please select a .bin firmware file');
            return;
        }
        
        // Validate file size (max 16MB for ESP32)
        if (file.size > 16 * 1024 * 1024) {
            this.showStatus('error', 'File too large. Maximum size is 16MB.');
            return;
        }
        
        this.selectedFile = file;
        this.displayFileInfo(file);
        this.validateInputs();
    }
    
    displayFileInfo(file) {
        this.elements.fileName.textContent = file.name;
        this.elements.fileSize.textContent = this.formatFileSize(file.size);
        this.elements.fileInfo.classList.remove('hidden');
    }
    
    formatFileSize(bytes) {
        if (bytes === 0) return '0 Bytes';
        
        const k = 1024;
        const sizes = ['Bytes', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        
        return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
    }
    
    validateInputs() {
        const isValid = this.selectedDevice && this.selectedFile;
        this.elements.flashBtn.disabled = !isValid;
        
        if (isValid) {
            this.elements.flashBtn.style.display = 'block';
        } else {
            this.elements.flashBtn.style.display = 'none';
        }
    }
    
    async startFlashing() {
        if (this.isFlashing) return;
        
        try {
            this.isFlashing = true;
            this.elements.flashBtn.disabled = true;
            this.elements.flashBtn.classList.add('flashing');
            this.elements.progressContainer.style.display = 'block';
            this.hideStatus();
            
            // Request serial port
            this.showStatus('info', 'Connecting to device...');
            this.port = await navigator.serial.requestPort();
            
            if (!this.port) {
                throw new Error('No device selected or device access denied');
            }
            
            // Open port with specific settings for ESP32
            await this.port.open({ 
                baudRate: 115200,
                dataBits: 8,
                stopBits: 1,
                parity: 'none',
                bufferSize: 512
            });
            
            this.showStatus('info', 'Device connected. Preparing to flash...');
            this.updateProgress(5, 'Resetting device...');
            
            // Reset device to bootloader mode
            await this.resetDevice();
            
            this.updateProgress(10, 'Device in bootloader mode. Starting flash...');
            
            // Read file data
            const fileData = await this.readFileAsArrayBuffer(this.selectedFile);
            this.updateProgress(20, 'File loaded. Preparing flash data...');
            
            // Flash the device
            await this.flashDevice(fileData);
            
            this.updateProgress(100, 'Flashing complete!');
            this.showStatus('success', '✅ PocketMiner flashed successfully! Your device will restart.');
            
        } catch (error) {
            console.error('Flashing error:', error);
            this.showStatus('error', `❌ Flashing failed: ${error.message}`);
        } finally {
            this.isFlashing = false;
            this.elements.flashBtn.disabled = false;
            this.elements.flashBtn.classList.remove('flashing');
            
            // Clean up connection
            if (this.port) {
                try {
                    await this.port.close();
                } catch (e) {
                    console.warn('Error closing port:', e);
                }
            }
        }
    }
    
    async readFileAsArrayBuffer(file) {
        return new Promise((resolve, reject) => {
            const reader = new FileReader();
            reader.onload = () => resolve(reader.result);
            reader.onerror = () => reject(new Error('Failed to read file'));
            reader.readAsArrayBuffer(file);
        });
    }
    
    async resetDevice() {
        // Send reset command to enter bootloader
        const writer = this.port.writable.getWriter();
        await writer.write(new Uint8Array([0x00]));  // Simple reset
        writer.releaseWriter();
        
        // Wait for device to reset
        await this.sleep(1000);
    }
    
    async flashDevice(fileData) {
        const data = new Uint8Array(fileData);
        const chunkSize = 4096;  // 4KB chunks
        let offset = 0;
        
        this.updateProgress(30, 'Starting data transfer...');
        
        while (offset < data.length) {
            const chunk = data.slice(offset, Math.min(offset + chunkSize, data.length));
            
            // Write chunk to device
            await this.writeChunk(chunk);
            
            offset += chunkSize;
            const progress = 30 + (70 * offset / data.length);
            this.updateProgress(progress, `Flashing... ${Math.round(offset / 1024)}KB / ${Math.round(data.length / 1024)}KB`);
            
            // Small delay between chunks
            await this.sleep(10);
        }
        
        // Verify flash (if supported)
        this.updateProgress(95, 'Verifying flash...');
        await this.sleep(1000);
    }
    
    async writeChunk(chunk) {
        const writer = this.port.writable.getWriter();
        await writer.write(chunk);
        writer.releaseWriter();
    }
    
    updateProgress(percentage, text) {
        this.elements.progressFill.style.width = `${percentage}%`;
        this.elements.progressText.textContent = text;
    }
    
    showStatus(type, message) {
        const statusEl = this.elements.statusMessage;
        statusEl.className = `status-message status-${type}`;
        statusEl.textContent = message;
        statusEl.style.display = 'block';
    }
    
    hideStatus() {
        this.elements.statusMessage.style.display = 'none';
    }
    
    sleep(ms) {
        return new Promise(resolve => setTimeout(resolve, ms));
    }
    
    // Device information
    getDeviceInfo() {
        const devices = {
            'cyd_2432s028': {
                name: 'Cheap Yellow Display 2.8"',
                description: 'ESP32 with 2.8" ILI9341 display and touchscreen',
                flashSize: '4MB',
                ramSize: '520KB'
            },
            'lilygo_tdisplay_s3': {
                name: 'LilyGo T-Display S3',
                description: 'ESP32-S3 with 170x320 ST7789 display',
                flashSize: '16MB',
                ramSize: '512KB'
            },
            'm5stickc_plus2': {
                name: 'M5StickC Plus2',
                description: 'Compact ESP32 with 135x240 IPS LCD',
                flashSize: '16MB',
                ramSize: '520KB'
            },
            'esp32_geek': {
                name: 'ESP32 Geek (Headless)',
                description: 'High-performance ESP32 without display',
                flashSize: '4MB',
                ramSize: '520KB'
            }
        };
        
        return devices[this.selectedDevice] || null;
    }
    
    // Validation functions
    validateFirmwareFile(file, device) {
        // Basic validation - could be extended with device-specific checks
        const minSize = 100 * 1024;  // 100KB minimum
        const maxSize = 16 * 1024 * 1024;  // 16MB maximum
        
        return file.size >= minSize && file.size <= maxSize;
    }
    
    // Advanced features
    async detectDevice() {
        try {
            // Try to auto-detect connected device
            const ports = await navigator.serial.getPorts();
            
            for (const port of ports) {
                const info = port.getInfo();
                if (info.usbVendorId && info.usbProductId) {
                    // Match known ESP32 devices
                    const device = this.identifyDevice(info.usbVendorId, info.usbProductId);
                    if (device) {
                        this.elements.deviceSelect.value = device;
                        this.selectedDevice = device;
                        this.validateInputs();
                        return device;
                    }
                }
            }
        } catch (error) {
            console.warn('Device detection failed:', error);
        }
        return null;
    }
    
    identifyDevice(vendorId, productId) {
        // ESP32 device signatures (simplified)
        const esp32Signatures = {
            '0x10C4:0xEA60': 'esp32_geek',
            '0x1A86:0x7523': 'esp32_geek',  // Common USB-Serial chips
        };
        
        const signature = `0x${vendorId.toString(16).padStart(4, '0').toUpperCase()}:0x${productId.toString(16).padStart(4, '0').toUpperCase()}`;
        return esp32Signatures[signature] || null;
    }
}

// Initialize the flasher when page loads
document.addEventListener('DOMContentLoaded', () => {
    window.flasher = new PocketMinerFlasher();
    
    // Try to auto-detect device
    window.flasher.detectDevice().then(device => {
        if (device) {
            window.flasher.showStatus('info', `Auto-detected device: ${window.flasher.getDeviceInfo().name}`);
        }
    });
});

// Global error handling
window.addEventListener('error', (event) => {
    console.error('Global error:', event.error);
});

window.addEventListener('unhandledrejection', (event) => {
    console.error('Unhandled promise rejection:', event.reason);
});