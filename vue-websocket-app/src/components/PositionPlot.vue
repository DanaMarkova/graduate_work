<template>
  <div>
    <h2>Позиция</h2>

    <!-- Панель управления -->
    <div style="margin-bottom: 10px;">
      <label>Частота (Гц):</label>
      <input type="range" min="1" max="50" v-model="frequency" />
      <span>{{ frequency }} Гц</span>

      <label style="margin-left: 15px;"><input type="checkbox" v-model="showPos" /> Позиция ГНС</label>
      <label><input type="checkbox" v-model="showCalc" />Рассчитанная позиция</label>
      <label><input type="checkbox" v-model="showGrid" /> Показать сетку</label>
    </div>

    <div style="margin-bottom: 10px;">
      <label>X min:</label>
      <input type="number" v-model.number="xMin" />
      <label>X max:</label>
      <input type="number" v-model.number="xMax" style="margin-right: 20px;" />
      <label>Y min:</label>
      <input type="number" v-model.number="yMin" />
      <label>Y max:</label>
      <input type="number" v-model.number="yMax" />
    </div>

    <svg ref="svg" width="100%" height="400"></svg>
  </div>
</template>

<script>
import * as d3 from 'd3';

export default {
  props: {
    posX: { type: Number, required: true },
    posY: { type: Number, required: true },
    calcX: { type: Number, required: true },
    calcY: { type: Number, required: true }
  },
  data() {
    return {
      svg: null,
      g: null,
      posCircle: null,
      calcCircle: null,
      xScale: null,
      yScale: null,
      frequency: 10,
      intervalId: null,
      showPos: true,
      showCalc: true,
      showGrid: true,

      // границы координатной сетки
      xMin: -10,
      xMax: 10,
      yMin: -10,
      yMax: 10
    };
  },
  watch: {
    xMin() { this.updateScales(); },
    xMax() { this.updateScales(); },
    yMin() { this.updateScales(); },
    yMax() { this.updateScales(); },
    showGrid() { this.drawGrid(); },
    frequency() { this.restartLoop(); }
  },
  mounted() {
    this.initPlot();
    this.restartLoop();
  },
  beforeUnmount() {
    clearInterval(this.intervalId);
  },
  methods: {
    initPlot() {
      const svgEl = d3.select(this.$refs.svg);
      const { width, height } = svgEl.node().getBoundingClientRect();
      const margin = { top: 20, right: 20, bottom: 30, left: 40 };
      const w = width - margin.left - margin.right;
      const h = height - margin.top - margin.bottom;

      this.xScale = d3.scaleLinear().domain([this.xMin, this.xMax]).range([0, w]);
      this.yScale = d3.scaleLinear().domain([this.yMin, this.yMax]).range([h, 0]);

      this.g = svgEl.append('g').attr('transform', `translate(${margin.left},${margin.top})`);

      this.plotW = w;
      this.plotH = h;
      this.margin = margin;

      this.xAxisG = this.g.append('g')
        .attr('transform', `translate(0,${h})`)
        .call(d3.axisBottom(this.xScale));

      this.yAxisG = this.g.append('g')
        .call(d3.axisLeft(this.yScale));

      // сетка
      this.gridLayer = this.g.append('g').attr('class', 'grid');

      // точки
      this.posCircle = this.g.append('circle').attr('r', 8).attr('fill', '#00f');
      this.calcCircle = this.g.append('circle').attr('r', 8).attr('fill', '#f00');

      this.updatePoints();
      this.drawGrid();
    },
    drawGrid() {
      this.gridLayer.selectAll('*').remove();
      if (!this.showGrid) return;

      const xTicks = this.xScale.ticks(10);
      const yTicks = this.yScale.ticks(10);

      this.gridLayer.selectAll('line.x')
        .data(xTicks)
        .enter()
        .append('line')
        .attr('class', 'x')
        .attr('x1', d => this.xScale(d))
        .attr('x2', d => this.xScale(d))
        .attr('y1', 0)
        .attr('y2', this.plotH)
        .attr('stroke', '#ccc');

      this.gridLayer.selectAll('line.y')
        .data(yTicks)
        .enter()
        .append('line')
        .attr('class', 'y')
        .attr('x1', 0)
        .attr('x2', this.plotW)
        .attr('y1', d => this.yScale(d))
        .attr('y2', d => this.yScale(d))
        .attr('stroke', '#ccc');
    },
    updateScales() {
      this.xScale.domain([this.xMin, this.xMax]);
      this.yScale.domain([this.yMin, this.yMax]);
      this.xAxisG.call(d3.axisBottom(this.xScale));
      this.yAxisG.call(d3.axisLeft(this.yScale));
      this.drawGrid();
      this.updatePoints();
    },
    updatePoints() {
      if (!this.xScale || !this.yScale) return;

      this.posCircle
        .attr('cx', this.xScale(this.posX))
        .attr('cy', this.yScale(this.posY))
        .style('display', this.showPos ? 'block' : 'none');

      this.calcCircle
        .attr('cx', this.xScale(this.calcX))
        .attr('cy', this.yScale(this.calcY))
        .style('display', this.showCalc ? 'block' : 'none');
    },
    restartLoop() {
      clearInterval(this.intervalId);
      this.intervalId = setInterval(this.updatePoints, 1000 / this.frequency);
    }
  }
};
</script>

<style scoped>
h2 {
  margin-bottom: 10px;
}
input[type="number"] {
  width: 70px;
}
</style>
