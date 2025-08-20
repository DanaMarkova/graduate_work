#pragma once
#include <Windows.h>
#using <System.dll>
#using <System.Net.Http.dll>

#pragma pack(push, 1)
struct telemetry_native         // 8 × float = 32 байта
{
    float pitch, roll, yaw;     // ориентация
    float accX, accY, accZ;     // акселерометр
    float altRef;               // заданная высота
    float laser;                // фактическая высота / LiDAR
    float inX, inY, inZ;        // инерциальные значения
    float posX, posY;           // позиция по ГНС
    float calcPosX, calcPosY;   // посчитанная позиция
    float barHeight;            //высота по барометру
    float inHeight;             //высота инерциальная
};
#pragma pack(pop)
using namespace System;
using namespace System::Collections::Generic;
using namespace System::Net;
using namespace System::Net::WebSockets;
using namespace System::Threading;
using namespace System::Text;
using namespace DroneClient;     // ← поправьте, если у вас другое



public ref class WsServer      // имя можно оставить тем же
{
public:
    WsServer() : _connected(false) {}

    /* ---------- подключение --------------------------------------- */
    bool Connect(String^ uri)
    {
        if (_connected) return true;           // уже подключены

        _ws = gcnew ClientWebSocket();
        _cts = gcnew CancellationTokenSource();

        try
        {
            // 1) запускаем асинхронное соединение
            System::Threading::Tasks::Task^ t =
                _ws->ConnectAsync(gcnew Uri(uri), _cts->Token);

            // 2) ждём завершения
            t->Wait();                         // здесь AggregateException «обёртывает»
            // все реальные ошибки
            _connected = true;
        }
        catch (AggregateException^ ag)
        {
            // сообщений может быть несколько – выводим главное
            Exception^ ex = ag->InnerExceptions->Count
                ? ag->InnerExceptions[0] : ag;

            System::String^ msg = ex->Message;

            // типовые причины:
            // • WebSocketException (ошибка DNS / connection refused / timeout)
            // • NotSupportedException  (Windows 7: платформа без WebSocket‑клиента)
            // • InvalidOperationException (неверный URI)
            // → выводим в Debug и просто возвращаем false
            System::Diagnostics::Debug::WriteLine("Connect error: " + msg);
            _connected = false;
        }
        catch (Exception^ ex)          // на всякий случай – «прочие»
        {
            System::Diagnostics::Debug::WriteLine("Connect error: " + ex->Message);
            _connected = false;
        }
        return _connected;
    }

    /* ---------- отключение ---------------------------------------- */
    void Disconnect()
    {
        if (!_connected) return;

        try
        {
            _ws->CloseAsync(WebSocketCloseStatus::NormalClosure,
                "bye", CancellationToken::None)->Wait();
        }
        catch (Exception^) { /* игнор */ }

        _ws = nullptr;
        _cts = nullptr;
        _connected = false;
    }

    /* ---------- быстрая отправка строки --------------------------- */
    bool SendString(String^ msg)
    {
        if (!_connected) return false;

        array<Byte>^ bytes = Encoding::UTF8->GetBytes(msg);
        try
        {
            _ws->SendAsync(ArraySegment<Byte>(bytes),
                WebSocketMessageType::Text,
                true, CancellationToken::None)->Wait();
            return true;
        }
        catch (Exception^) { return false; }
    }

    /* ---------- состояние ---------------------------------------- */
    property bool IsConnected
    {
        bool get() { return _connected; }
    }

    float x=0, y=0;
    void WsServer::SendTelemetry(const Drone^ d)
    {

        telemetry_native t = {
            d->pitch,   d->roll,  d->yaw,
            d->AccX,    d->AccY,  d->AccZ,
            d->altRef,  d->LaserRange,
            d->inX, d->inY, d->inZ,
            d->PosX, d->PosY,
            d->posXcalc,d->posYcalc,
           d->barHeight, d->inHeight
        };

        array<Byte>^ buf = gcnew array<Byte>(sizeof(t));
        auto h = System::Runtime::InteropServices::GCHandle::Alloc(
            buf, System::Runtime::InteropServices::GCHandleType::Pinned);
        memcpy(h.AddrOfPinnedObject().ToPointer(), &t, sizeof(t));
        h.Free();

        _ws->SendAsync(System::ArraySegment<Byte>(buf),
            WebSocketMessageType::Binary, true,
            Threading::CancellationToken::None)->Wait();
    }


    void WsServer::TxLoop(Object^ param)
    {
        Drone^ d = safe_cast<Drone^>(param);
        const int PERIOD_MS = 20;

        while (_runTx && _connected)
        {
            SendTelemetry(d);                     // ← вместо SendAnglesBinary
            Threading::Thread::Sleep(PERIOD_MS);
        }
    }


private:
    ClientWebSocket^ _ws;
    CancellationTokenSource^ _cts;
    bool                           _connected;

public:
    // --- рядом с тем, где уже лежит wsClient ---
    System::Threading::Thread^ _txThread = nullptr;  // поток передатчик
    bool                        _runTx = false;    // признак «живого» цикла
};