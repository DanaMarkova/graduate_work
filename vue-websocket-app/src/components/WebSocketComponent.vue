<template>
  <div class="dashboard">
    <h1>Телеметрия</h1>

    <TelemetryChart
      title="Ориентация (Крен, Тангаж, Рысканье)"
      svgId="anglesChart"
      :dataSeries="[telemetry.pitch, telemetry.roll, telemetry.yaw]"
      :colors="['#f5a623', '#50e3c2', '#4a90e2']"
      :yRange="[-25, 25]"
      xUnit="время, с"
      yUnit="градусы"
      :lineLabels="['Крен', 'Тангаж', 'Рысканье']"
    />

    <TelemetryChart
      title="Высота"
      svgId="altChart"
      :dataSeries="[telemetry.altRef, telemetry.laser, telemetry.barHeigt, telemetry.inHeight]"
      :colors="['#f8e71c', '#b8e986', '#4a90e2','red']"
      :yRange="[0, 3]"
      xUnit="время, с"
      yUnit="метры"
      :lineLabels="['Зафиксированная высота', 'Лазер', 'Барометр', 'Инерциальная высота']"
    />

    <TelemetryChart
      title="Ускорения и ИНС"
      svgId="motionChart"
      :dataSeries="[
        telemetry.inX, telemetry.inY, telemetry.inZ,
        telemetry.accX, telemetry.accY, telemetry.accZ
      ]"
      :colors="['#f5a623', '#f8e71c', '#7ed321', '#4a90e2', '#50e3c2', '#9013fe']"
      :yRange="[-2, 2]"
      xUnit="время, с"
      yUnit="g"
      :lineLabels="['ИНС X', 'ИНС Y', 'ИНС Z', 'Acc X', 'Acc Y', 'Acc Z']"
    />

    <PositionPlot
      :posX="last.posX"
      :posY="last.posY"
      :calcX="last.calcX"
      :calcY="last.calcY"
      :xRange="[-5, 5]"
      :yRange="[-5, 5]"
    />
  </div>
</template>

<script>
import { io } from 'socket.io-client';
import TelemetryChart from './TelemetryChart.vue';
import PositionPlot from './PositionPlot.vue';

export default {
  components: { TelemetryChart, PositionPlot },
  data() {
    return {
      telemetry: {
        pitch: [], roll: [], yaw: [],
        accX: [], accY: [], accZ: [],
        altRef: [], laser: [],
        inX: [], inY: [], inZ: [],
        PosX: [], PosY: [],
        calcPosX: [], calcPosY: [],
        barHeigt: [], inHeight: []
      },
      last: {
        posX: 0, posY: 0,
        calcX: 0, calcY: 0
      }
    };
  },
  mounted() {
    const socket = io('http://localhost:3000');
    const MAX = 400;
    const push = (arr, v) => { if (arr.length >= MAX) arr.shift(); arr.push(v); };

    socket.on('telemetry', d => {
      this.last.posX = d.PosX;
      this.last.posY = d.PosY;
      this.last.calcX = d.calcPosX;
      this.last.calcY = d.calcPosY;
      push(this.telemetry.pitch, d.pitch);
      push(this.telemetry.roll, d.roll);
      push(this.telemetry.yaw, d.yaw);
      push(this.telemetry.accX, d.accX);
      push(this.telemetry.accY, d.accY);
      push(this.telemetry.accZ, d.accZ);
      push(this.telemetry.altRef, d.altRef);
      push(this.telemetry.laser, d.laser);
      push(this.telemetry.inX, d.inX);
      push(this.telemetry.inY, d.inY);
      push(this.telemetry.inZ, d.inZ);
      push(this.telemetry.barHeigt, d.barHeigt);
      push(this.telemetry.inHeight, d.inHeight);
    });
  }
};
</script>

<style>
@import url('https://fonts.googleapis.com/css2?family=Manrope:wght@500;700&display=swap');

.dashboard {
  background: linear-gradient(to bottom right, #fcf8f3, #e0f0ff);
  padding: 32px;
  font-family: 'Manrope', sans-serif;
  color: #1a1a1a;
}

h1 {
  color: #2c3e50;
  font-size: 32px;
  margin-bottom: 30px;
  text-align: center;
}

h2 {
  color: #34495e;
  font-size: 20px;
  margin-bottom: 10px;
}

input[type="range"] {
  -webkit-appearance: none;
  height: 6px;
  background: #d0dce5;
  border-radius: 4px;
  outline: none;
  transition: background 0.3s;
}
input[type="range"]::-webkit-slider-thumb {
  -webkit-appearance: none;
  width: 16px;
  height: 16px;
  border-radius: 50%;
  background: #4a90e2;
  cursor: pointer;
  box-shadow: 0 0 4px rgba(0,0,0,0.2);
}

input[type="checkbox"] {
  appearance: none;
  width: 20px;
  height: 20px;
  border-radius: 6px;
  background: #fff;
  border: 2px solid #4a90e2;
  cursor: pointer;
  position: relative;
  vertical-align: middle;
  transition: all 0.2s ease;
  margin-right: 8px;
}
input[type="checkbox"]:checked {
  background-color: #4a90e2;
}
input[type="checkbox"]:checked::after {
  content: '';
  position: absolute;
  top: 3px;
  left: 6px;
  width: 5px;
  height: 10px;
  border: solid white;
  border-width: 0 2px 2px 0;
  transform: rotate(45deg);
}

input[type="number"] {
  border: 1px solid #ccc;
  padding: 6px 10px;
  border-radius: 8px;
  width: 80px;
  font-family: 'Manrope', sans-serif;
  background: #fdfdfd;
  box-shadow: inset 0 1px 2px rgba(0,0,0,0.05);
}

button {
  background: linear-gradient(to right, #4a90e2, #357ab8);
  color: #fff;
  border: none;
  padding: 8px 16px;
  border-radius: 8px;
  cursor: pointer;
  transition: background 0.3s ease;
  font-family: 'Manrope', sans-serif;
  font-weight: 600;
  box-shadow: 0 2px 6px rgba(0,0,0,0.1);
}

button:hover {
  background: linear-gradient(to right, #357ab8, #2c6192);
}
</style>
