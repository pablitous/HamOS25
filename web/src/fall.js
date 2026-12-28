// Cascada de la web. Mientras se copia o se escribe, cada línea son los datos que están pasando por el cable.
const W = 300, H = 37;
const PALETTE = [[4, 9, 13], [7, 40, 72], [22, 104, 160], [47, 159, 221], [143, 211, 247], [255, 255, 255]];

export class Fall {
  constructor(canvas) {
    this.g = canvas.getContext("2d"); this.row = this.g.createImageData(W, 1); this.queue = []; this.mode = "idle"; this.t = 0; this.last = 0;
    this.g.fillStyle = "rgb(4,9,13)"; this.g.fillRect(0, 0, W, H);
    this.still = matchMedia("(prefers-reduced-motion:reduce)");
    const loop = (now) => { requestAnimationFrame(loop); this.step(now); };
    requestAnimationFrame(loop);
  }

  feed(bytes) {
    if (!bytes?.length) return;
    for (let k = 0; k < 4; k++) {
      const n = bytes.length >> 2, line = new Float32Array(W);
      for (let x = 0; x < W; x++) { const b = bytes[k * n + ((x * n / W) | 0)]; line[x] = b === 255 ? 0.03 : 0.12 + b / 290; }   // 255 es memoria vacía
      this.queue.push(line);
    }
    if (this.queue.length > 24) this.queue.splice(0, this.queue.length - 24);
  }

  step(now) {
    const every = this.queue.length ? 33 : this.mode === "check" ? 45 : 140;
    if (now - this.last < every) return;
    this.last = now;
    let line = this.queue.shift();
    if (!line) {
      if (this.still.matches || (this.mode !== "idle" && this.mode !== "check")) return;
      this.t++;
      line = new Float32Array(W);
      const at = W / 2 + Math.sin(this.t / 14) * W * 0.45;
      for (let x = 0; x < W; x++) line[x] = Math.random() * 0.16 + (this.mode === "check" ? Math.max(0, 1 - Math.abs(x - at) / 16) : 0);
    }
    this.g.drawImage(this.g.canvas, 0, 0, W, H - 1, 0, 1, W, H - 1);
    const d = this.row.data;
    for (let x = 0; x < W; x++) {
      const v = Math.min(0.999, line[x]) * 5, i = v | 0, f = v - i;
      for (let c = 0; c < 3; c++) d[x * 4 + c] = PALETTE[i][c] + (PALETTE[i + 1][c] - PALETTE[i][c]) * f;
      d[x * 4 + 3] = 255;
    }
    this.g.putImageData(this.row, 0, 0);
  }
}
