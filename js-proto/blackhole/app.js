import { vec2, ray2, Vector2 } from './vec.js'

//const SPEED = 1.0
const WIDTH = 1200
const HEIGHT = 800

/** @type {{ o: Vector2, dir: Vector2 }[]} */
let rays = []
let canvas

/** @type {CanvasRenderingContext2D} */
let ctx
let prevTime = 0


const blackhole = {
  position: vec2(WIDTH / 4, HEIGHT / 2),
  radius: 50,
  photoSphere: 75,
}






function loop(ts) {

  let dt = (ts - prevTime) / 1000
  prevTime = ts

  dt = 10;

  initRays()
  updateRays(dt)

  ctx.fillStyle = "rgba(0,0,0,.01)"
  ctx.fillRect(0, 0, WIDTH, HEIGHT)

  ctx.lineWidth = 4



  ctx.fillStyle = "white"
  rays.forEach(ray => {
    ctx.beginPath()
    ctx.ellipse(ray.o.x, ray.o.y, 2, 2, 0, 0, Math.PI * 2)
    ctx.fill()
  })


  ctx.strokeStyle = "red"
  ctx.beginPath()
  ctx.ellipse(blackhole.position.x, blackhole.position.y, blackhole.radius, blackhole.radius, 0, 0, Math.PI * 2)
  ctx.stroke()


  ctx.strokeStyle = "green"
  ctx.beginPath()
  ctx.ellipse(blackhole.position.x, blackhole.position.y, blackhole.photoSphere, blackhole.photoSphere, 0, 0, Math.PI * 2)
  ctx.stroke()

  ctx.strokeStyle = "yellow"
  ctx.beginPath()
  ctx.ellipse(blackhole.position.x, blackhole.position.y, blackhole.radius * 2.6, blackhole.radius * 2.6, 0, 0, Math.PI * 2)
  ctx.stroke()




  window.requestAnimationFrame(loop)
}


function updateRays(dt) {
  //rays.forEach(ray => ray.o = ray.o.add(ray.dir.scale(dt * SPEED)))
  rays.forEach(ray => {
    let c = blackhole.position.sub(ray.o)
    let r2 = c.sqLength()
    let r = Math.sqrt(r2)
    let n = c.normalize()

    //if (r <= blackhole.radius * 2.6) {
      let bending = (blackhole.radius * dt) / r2
      ray.dir = ray.dir.add(n.scale(bending)).normalize()
    //}
    ray.o = ray.o.add(ray.dir.scale(dt))
    ray.life -= dt;
  })

  rays = rays.filter(r => r.life >= 0 && r.o.sub(blackhole.position).length() > blackhole.radius)

}

function initRays() {

  while (rays.length < 10000) {
    //let y = blackhole.position.y + Math.random() * blackhole.radius * 2.6
    let y = Math.random() * HEIGHT
    const ray = ray2(vec2(WIDTH, y), vec2(-1, 0));
    ray.life = Math.random() * 10000
    rays.push(ray)
  }


}


function init() {
  canvas = document.createElement('canvas')
  ctx = canvas.getContext('2d')
  canvas.width = WIDTH;
  canvas.height = HEIGHT;
  document.body.appendChild(canvas);


  window.requestAnimationFrame(loop)


}


document.addEventListener('DOMContentLoaded', init) 