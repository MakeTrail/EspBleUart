#ifndef ESP_BLE_UART_H
#define ESP_BLE_UART_H

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// サーバーの接続状態を監視する内部コールバッククラス
class EspBleServerCallbacks : public BLEServerCallbacks {
public:
    bool* _connected;
    EspBleServerCallbacks(bool* connected) : _connected(connected) {}
    
    void onConnect(BLEServer* pServer) override {
        *_connected = true;
    }
    
    void onDisconnect(BLEServer* pServer) override {
        *_connected = false;
        delay(500); 
        BLEDevice::startAdvertising(); // 自動で再お出迎えモードへ
    }
};

// メインで使うBLE管理クラス
class EspBleUart {
private:
    const char* _deviceName;
    const char* _serviceUuid;
    const char* _charTxUuid;
    
    BLECharacteristic* _pCharTX;
    bool _isConnected;

public:
    // コンストラクタ
    EspBleUart(const char* deviceName = "ESP32_Logger",
               const char* serviceUuid = "6E400001-B5B3-F393-E0A9-E50E24DCCA9E",
               const char* charTxUuid   = "6E400003-B5B3-F393-E0A9-E50E24DCCA9E") 
        : _deviceName(deviceName), _serviceUuid(serviceUuid), _charTxUuid(charTxUuid),
          _pCharTX(nullptr), _isConnected(false) {}

    // 起動成否を bool で返す
    bool begin() {
        BLEDevice::init(_deviceName);
        
        BLEServer* pSrv = BLEDevice::createServer();
        if (pSrv == nullptr) return false;

        pSrv->setCallbacks(new EspBleServerCallbacks(&_isConnected));

        BLEService* pSvc = pSrv->createService(_serviceUuid);
        if (pSvc == nullptr) return false;

        _pCharTX = pSvc->createCharacteristic(_charTxUuid, BLECharacteristic::PROPERTY_NOTIFY);
        if (_pCharTX == nullptr) return false;

        _pCharTX->addDescriptor(new BLE2902());

        pSvc->start();
        BLEDevice::startAdvertising();
        
        return true;
    }

    bool connected() {
        return _isConnected;
    }

    void print(const char* text) {
        if (_isConnected && _pCharTX != nullptr) {
            _pCharTX->setValue((uint8_t*)text, strlen(text));
            _pCharTX->notify();
        }
    }

    void printf(const char* format, ...) {
        if (!_isConnected || _pCharTX == nullptr) return;

        char buf[128];
        va_list args;
        va_start(args, format);
        int len = vsnprintf(buf, sizeof(buf), format, args);
        va_end(args);

        if (len > 0) {
            _pCharTX->setValue((uint8_t*)buf, len);
            _pCharTX->notify();
        }
    }
};

#endif