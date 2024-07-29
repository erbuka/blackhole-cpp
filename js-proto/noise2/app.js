const SIZE = 512
const VALUES_SIZE = 256

let canvas

/** @type {CanvasRenderingContext2D} */
let ctx

let prevTime = 0

const VALUES = Array.from({ length: VALUES_SIZE }, () => Math.random());

function valueAt(x, y) {
  const v = ((x * 137077) + y * 26317) ^ (x * y);
  return VALUES[(v) % VALUES.length]

}

function lerp(a, b, t) {
  return (b - a) * t + a
}

function basicNoise(x, y) {

  const x0 = Math.floor(x)
  const x1 = Math.ceil(x) % SIZE
  const y0 = Math.floor(y)
  const y1 = Math.ceil(y) % SIZE

  const tx = x - x0
  const ty = y - y0

  const v0x = lerp(valueAt(x0, y0), valueAt(x1, y0), tx)
  const v1x = lerp(valueAt(x0, y1), valueAt(x1, y1), tx)

  return lerp(v0x, v1x, ty);

}

function perlinNoise(x, y, octaves, persistance) {
  persistance = persistance || 0.5
  octaves = octaves || 8

  let max = 0.0
  let mag = 1.0
  let value = 0.0
  let divider = SIZE

  for (let i = octaves; i > 0; --i) {
    value += mag * basicNoise(x / divider, y / divider);
    divider /= 2
    max += mag
    mag *= persistance
  }

  return value / max;

}


function loop(ts) {
  const dt = (ts - prevTime) / 1000
  prevTime = ts

  ctx.fillStyle = "black"
  ctx.fillRect(0, 0, SIZE, SIZE)

  let data = ctx.createImageData(SIZE, SIZE)

  for (let y = 0; y < SIZE; y++) {
    for (let x = 0; x < SIZE; x++) {
      //const n = perlinNoise(x + ts*0.1, y + ts*0.1) * 255
      const n = basicNoise(x + ts*0.1, y + ts*0.1) * 255

      const i = (y * SIZE + x) * 4

      data.data[i] = n
      data.data[i + 1] = n
      data.data[i + 2] = n
      data.data[i + 3] = 255
    }
  }

  ctx.putImageData(data, 0, 0)

  requestAnimationFrame(loop)
}

function init() {
  canvas = document.createElement("canvas")

  ctx = canvas.getContext("2d")

  canvas.width = SIZE
  canvas.height = SIZE

  document.body.appendChild(canvas)

  requestAnimationFrame(loop)
}


window.addEventListener("DOMContentLoaded", function () {
  init()
});