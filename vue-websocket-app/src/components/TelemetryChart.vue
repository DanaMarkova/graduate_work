<template>
  <div>
    <h2 v-if="title" style="margin-bottom: 5px;">{{ title }}</h2>

    <!-- ───── Панель управления ───── -->
    <div style="margin-bottom: 10px;">
      <label>Частота (Гц):</label>
      <input type="range" min="1" max="50" v-model="frequency" />
      <span>{{ frequency }} Гц</span>

      <template v-for="(label, i) in lineLabels" :key="i">
        <label class="line-checkbox" :style="{ color: colors[i] }">
          <input type="checkbox" v-model="visible[i]" />
          {{ label }}
        </label>
      </template>

      <button @click="pause = !pause">{{ pause ? 'Продолжить' : 'Пауза' }}</button>
      <button @click="reset">Обновить</button>
    </div>

    <!-- Диапазон по Y -->
    <div style="margin-bottom: 10px;">
      <label>Y min:</label>
      <input type="number" v-model.number="yMin" />
      <label style="margin-left: 10px;">Y max:</label>
      <input type="number" v-model.number="yMax" />
    </div>

    <!-- SVG-график -->
    <svg :id="svgId" width="100%" height="300"></svg>
  </div>
</template>

<script>
import * as d3 from 'd3';

export default {
  props: {
    svgId: { type: String, required: true },
    dataSeries: { type: Array, required: true },
    colors: { type: Array, required: true },
    yRange: { type: Array, required: true },
    xUnit: { type: String, default: '' },
    yUnit: { type: String, default: '' },
    lineLabels: { type: Array, default: () => [] },
    title: { type: String, default: '' }
  },
  data() {
    return {
      frequency: 10,
      visible: [],
      pause: false,
      yMin: this.yRange[0],
      yMax: this.yRange[1],
      bufferData: [],
      xOffset: 0,
      MAX_POINTS: 400,
      intervalId: null
    };
  },
  watch: {
    frequency() { this.restartLoop(); },
    yMin() { this.updateScales(); },
    yMax() { this.updateScales(); },
    visible() { this.updateChart(); }
  },
  mounted() {
    this.visible = this.dataSeries.map(() => true);
    this.initChart();
    this.restartLoop();
  },
  beforeUnmount() {
    clearInterval(this.intervalId);
  },
  methods: {
    initChart() {
      const svg = d3.select(`#${this.svgId}`);
      const { width: w, height: h } = svg.node().getBoundingClientRect();
      const m = { l: 50, r: 20, t: 20, b: 35 };
      const iw = w - m.l - m.r;
      const ih = h - m.t - m.b;

      this.svg = svg;
      this.g = svg.append('g').attr('transform', `translate(${m.l},${m.t})`);
      this.plotW = iw;
      this.plotH = ih;

      this.xScale = d3.scaleLinear().range([0, iw]).domain([0, this.MAX_POINTS]);
      this.yScale = d3.scaleLinear().range([ih, 0]).domain([this.yMin, this.yMax]);

      this.xAxisG = this.g.append('g').attr('transform', `translate(0,${ih})`);
      this.yAxisG = this.g.append('g');

      this.xLabel = this.g.append('text')
        .attr('class', 'axis-label')
        .attr('x', iw / 2)
        .attr('y', ih + m.b - 5)
        .style('text-anchor', 'middle')
        .text(this.xUnit);

      this.yLabel = this.g.append('text')
        .attr('class', 'axis-label')
        .attr('transform', 'rotate(-90)')
        .attr('x', -ih / 2)
        .attr('y', -m.l + 15)
        .style('text-anchor', 'middle')
        .text(this.yUnit);

      this.paths = this.colors.map(c =>
        this.g.append('path')
          .attr('stroke', c)
          .attr('fill', 'none')
          .attr('stroke-width', 1.5)
      );

      this.bufferData = this.dataSeries.map(() => []);
      this.updateScales();
    },
    updateScales() {
      this.yScale.domain([this.yMin, this.yMax]);
      this.xScale.domain([this.xOffset, this.xOffset + this.MAX_POINTS]);
      this.yAxisG.call(d3.axisLeft(this.yScale));
      this.xAxisG.call(d3.axisBottom(this.xScale).ticks(10));
    },
    updateChart() {
      const line = d3.line()
        .x((_, i) => this.xScale(this.xOffset + i))
        .y(v => this.yScale(v));

      this.paths.forEach((p, i) => {
        if (this.visible[i] && this.bufferData[i].length) {
          p.attr('d', line(this.bufferData[i]));
        } else {
          p.attr('d', null);
        }
      });

      this.updateScales();
    },
    loop() {
      if (this.pause) return;

      this.dataSeries.forEach((src, i) => {
        if (!this.bufferData[i]) this.bufferData[i] = [];
        if (src.length) {
          const v = src[src.length - 1];
          this.bufferData[i].push(v);
          if (this.bufferData[i].length > this.MAX_POINTS) {
            this.bufferData[i].shift();
            if (i === 0) this.xOffset++;
          }
        }
      });

      this.updateChart();
    },
    restartLoop() {
      clearInterval(this.intervalId);
      this.intervalId = setInterval(this.loop, 1000 / this.frequency);
    },
    reset() {
      this.bufferData = this.bufferData.map(() => []);
      this.xOffset = 0;
      this.updateChart();
    }
  }
};
</script>

<style>
button {
  margin-left: 10px;
}

.axis-label {
  font-size: 12px;
  fill: #555;
}

.line-checkbox {
  margin-left: 10px;
  font-weight: bold;
}

.line-checkbox input[type="checkbox"] {
  appearance: none;
  width: 16px;
  height: 16px;
  border: 2px solid currentColor;
  border-radius: 4px;
  vertical-align: middle;
  margin-right: 5px;
  position: relative;
  cursor: pointer;
}

.line-checkbox input[type="checkbox"]:checked::after {
  content: "";
  position: absolute;
  top: 2px;
  left: 5px;
  width: 4px;
  height: 8px;
  border: solid currentColor;
  border-width: 0 2px 2px 0;
  transform: rotate(45deg);
}
</style>
