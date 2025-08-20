import path from 'node:path';
import express from 'express';
import { fileURLToPath } from 'node:url';
import { WebSocketServer } from 'ws';
import { Server as IOServer } from 'socket.io';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const app = express();


// Настройка HTTP-сервера
const http = app.listen(3000, () => console.log('🚀  http://localhost:3000'));

// Настройка Socket.IO
const io = new IOServer(http, { cors: { origin: '*' } });

// Переменная для хранения последнего полученного состояния
let last = { x: 0 };

// Настройка WebSocket сервера
const wss = new WebSocketServer({ port: 8080 }, () =>
  console.log('WS ждёт на ws://localhost:8080')
);

// Обработчик подключений для WebSocket
wss.on('connection', ws => {
  ws.on('message', buf => {
    if (buf.length !== 68) return;  // Проверка размера данных

    // Функция для чтения данных из буфера
    const f = o => buf.readFloatLE(o);

    // Обновление данных с прибавлением для 'x'
    last = {
      x     : +(last.x + 0.02).toFixed(2),  // Инкремент для x 
      pitch : f(0),  
      roll  : f(4),   
      yaw   : f(8),
      accX  : f(12), 
      accY  : f(16),  
      accZ  : f(20),
      altRef: f(24),
      laser : f(28),
      inX   : f(32),
      inY   : f(36),
      inZ   : f(40),
      PosX   : f(44),
      PosY   : f(48),
      calcPosX: f(52),
      calcPosY: f(56),
      barHeigt: f(60),
      inHeight: f(64)
    };

    // Логирование для отладки
    console.log(last);

    // Отправка данных через Socket.IO на клиентскую часть (Vue)
    io.emit('telemetry', last);  // <-- Отправляем данные на Vue
  });
});

